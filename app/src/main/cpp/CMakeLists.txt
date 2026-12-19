cmake_minimum_required(VERSION 3.22.1)
project(gtasan_native LANGUAGES CXX)

add_library(
    gtasan_native
    SHARED
    native_bridge.cpp
    android_host.cpp
    android_egl.cpp
    android_render_worker.cpp
)

target_compile_features(gtasan_native PRIVATE cxx_std_17)

# Android platform host APIs used by the native surface bridge.
find_library(android-lib android REQUIRED)
find_library(log-lib log REQUIRED)
find_library(egl-lib EGL REQUIRED)
find_library(gles-lib GLESv2 REQUIRED)
target_link_libraries(gtasan_native PRIVATE ${android-lib} ${log-lib} ${egl-lib} ${gles-lib})
target_compile_options(
    gtasan_native
    PRIVATE
    -O2
    -fvisibility=hidden
    -ffunction-sections
    -fdata-sections
)
target_link_options(gtasan_native PRIVATE -Wl,--gc-sections)
