cmake_minimum_required(VERSION 3.18)
project(selfoop)
add_subdirectory(dobby)   # git clone https://github.com/jmpews/Dobby dobby
add_library(selfoop SHARED jni/selfoop_hook.cpp)
target_include_directories(selfoop PRIVATE dobby/include)
target_link_libraries(selfoop dobby log dl)
