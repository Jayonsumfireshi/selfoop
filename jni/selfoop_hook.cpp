here#include <dlfcn.h>
#include <jni.h>
#include <atomic>
#include <android/log.h>
#include "dobby.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SelfOop", __VA_ARGS__)

struct AI_PLAYER;

using RunAlleyOopPass_t = int (*)(AI_PLAYER*, AI_PLAYER*);
using ExecBHAction_t    = void (*)(int, AI_PLAYER*, AI_PLAYER*);
using UpdateMoves_t     = void (*)();

static RunAlleyOopPass_t g_runOop;
static ExecBHAction_t    g_origExec;
static UpdateMoves_t     g_origUpdate;
static std::atomic<AI_PLAYER*> g_handler{nullptr};
static std::atomic<bool>       g_pending{false};

static void hk_exec(int action, AI_PLAYER* bh, AI_PLAYER* tgt) {
    if (bh) g_handler.store(bh);
    g_origExec(action, bh, tgt);
}

static void hk_update() {
    g_origUpdate();
    if (!g_pending.exchange(false)) return;
    AI_PLAYER* p = g_handler.load();
    if (!p) { LOGI("no ball handler yet"); return; }
    int ok = g_runOop(p, p);
    LOGI("BHV_RunAlleyOopPass -> %d", ok);
}

static bool init() {
    void* h = dlopen("libnba2k20_clean_opt.so", RTLD_NOW | RTLD_NOLOAD);
    if (!h) { LOGI("game lib not loaded"); return false; }
    g_runOop   = (RunAlleyOopPass_t)dlsym(h, "_Z19BHV_RunAlleyOopPassP9AI_PLAYERS0_");
    void* exec = dlsym(h, "_Z28BHV_ExecuteBallhandlerAction18BALLHANDLER_ACTIONP9AI_PLAYERS1_");
    void* upd  = dlsym(h, "_Z15MVS_UpdateMovesv");
    if (!g_runOop || !exec || !upd) { LOGI("symbol lookup failed"); return false; }
    DobbyHook(exec, (void*)hk_exec,   (void**)&g_origExec);
    DobbyHook(upd,  (void*)hk_update, (void**)&g_origUpdate);
    LOGI("hooks installed");
    return true;
}

extern "C" {
JNIEXPORT jboolean JNICALL Java_com_selfoop_Hook_nativeInit(JNIEnv*, jclass) { return init(); }
JNIEXPORT void JNICALL Java_com_selfoop_Hook_nativeTrigger(JNIEnv*, jclass) { g_pending.store(true); }
}
