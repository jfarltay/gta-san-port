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

# Pinned upstream GLES2 renderer compile gate. This remains opt-in and
# compile-only until Android platform glue and engine dependencies are audited.
option(GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE
       "Compile the audited sa_modern GLES2 backend, glue, and shared render-queue slice" OFF)
set(GTASAN_SA_MODERN_ROOT "" CACHE PATH
    "Path to the pinned Almamu/sa_modern checkout (see config/sa_modern.lock)")

if(GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE)
    set(GTASAN_ES2_SOURCE_DIR
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2")
    set(GTASAN_ES2_SOURCES
        "${GTASAN_ES2_SOURCE_DIR}/RQES2ATCConversion.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2Buffer.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2Debug.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2Misc.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2Shader.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2ShaderBuilder.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2State.cpp"
        "${GTASAN_ES2_SOURCE_DIR}/RQES2Texture.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_gl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_os.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/RQBuffer.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/RQDraw.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/RQMath.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/RQTexture.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/RenderQueue.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuMisc.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuTextureUsage.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuMatrices.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuRenderState.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuBufferReading.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuImmRendering.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuLighting.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplState.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuCustomShader.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuDebug.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplInternal.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplSkinning.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplArrays.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplEnvMap.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplPCPipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplDebugging.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplShader.cpp"
                "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baconvgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baim2dgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baintogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bantexgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/barstate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/basprigl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bastdogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bautilgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bawines2.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/d3d8tex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/drvequat.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/xboxtex.cpp"
"${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplShaderCache.cpp")
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baconvgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baim2dgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baintogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bantexgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/barstate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/basprigl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bastdogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bautilgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bawines2.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/d3d8tex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/drvequat.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/xboxtex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/opengllights.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/matfx/mbr/effectPipesMBR.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp"
    foreach(GTASAN_ES2_SOURCE IN LISTS GTASAN_ES2_SOURCES)
        if(NOT EXISTS "${GTASAN_ES2_SOURCE}")
            message(FATAL_ERROR
                "Upstream GLES2 slice requested, but a pinned renderer source is missing: "
                "${GTASAN_ES2_SOURCE}")
        endif()
    endforeach()

    add_library(gtasan_upstream_es2_renderer OBJECT ${GTASAN_ES2_SOURCES})
    target_compile_features(gtasan_upstream_es2_renderer PRIVATE cxx_std_17)
    target_include_directories(gtasan_upstream_es2_renderer PRIVATE
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/glad/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/OSWrapper/OS_BASE/OS")
    # Match the upstream renderer's C++11 translation-unit mode for gl2toes2.
    set_source_files_properties(
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuMisc.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuTextureUsage.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuMatrices.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuRenderState.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuBufferReading.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuImmRendering.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuLighting.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplState.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuCustomShader.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuDebug.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplInternal.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplSkinning.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplArrays.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplEnvMap.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplPCPipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/EmuRenderTarget.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplDebugging.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplShader.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2/ImplShaderCache.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baconvgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baim2dgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baintogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bantexgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/barstate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/basprigl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bastdogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bautilgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bawines2.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/d3d8tex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/drvequat.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/xboxtex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baconvgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baim2dgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/baintogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bantexgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/barstate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/basprigl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bastdogl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bautilgl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/bawines2.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/d3d8tex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/drvequat.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/texcreate.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/driver/mbr/xboxtex.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/opengllights.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/matfx/mbr/effectPipesMBR.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp"
        PROPERTIES COMPILE_OPTIONS "-std=gnu++11;-w")
    message(STATUS "GTA SAN: enabled pinned upstream GLES2 backend, glue, shared queue, and GL2 compatibility compile slice")
endif()
