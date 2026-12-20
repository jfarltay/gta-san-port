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

# First pinned upstream GLES2 renderer compile gate.
# Kept opt-in so the working Android host/bootstrap remains independent of the
# separately checked-out GPL-3.0 sa_modern source tree.
option(GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE
       "Compile the first audited sa_modern GLES2 renderer translation unit" OFF)
set(GTASAN_SA_MODERN_ROOT "" CACHE PATH
    "Path to the pinned Almamu/sa_modern checkout (see config/sa_modern.lock)")

if(GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE)
    set(GTASAN_ES2_SHADER_BUILDER
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp")
    if(NOT EXISTS "${GTASAN_ES2_SHADER_BUILDER}")
        message(FATAL_ERROR
            "Upstream GLES2 slice requested, but RQES2ShaderBuilder.cpp was not found. "
            "Set GTASAN_SA_MODERN_ROOT to the pinned sa_modern checkout.")
    endif()

    add_library(gtasan_upstream_es2_shader_builder OBJECT
        "${GTASAN_ES2_SHADER_BUILDER}"
    )
    target_compile_features(gtasan_upstream_es2_shader_builder PRIVATE cxx_std_17)
    target_include_directories(gtasan_upstream_es2_shader_builder PRIVATE
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/glad/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/OSWrapper/OS_BASE/OS"
    )
    message(STATUS "GTA SAN: enabled first pinned upstream GLES2 shader-builder compile slice")
endif()
