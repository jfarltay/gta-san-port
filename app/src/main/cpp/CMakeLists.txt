cmake_minimum_required(VERSION 3.22.1)
project(gtasan_native LANGUAGES CXX)

add_library(
    gtasan_native
    SHARED
    native_bridge.cpp
)

target_compile_features(gtasan_native PRIVATE cxx_std_17)
target_compile_options(
    gtasan_native
    PRIVATE
    -O2
    -fvisibility=hidden
    -ffunction-sections
    -fdata-sections
)
target_link_options(gtasan_native PRIVATE -Wl,--gc-sections)
