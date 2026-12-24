cmake_minimum_required(VERSION 3.22.1)
project(gtasan_native LANGUAGES C CXX)

add_library(
    gtasan_native
    SHARED
    native_bridge.cpp
    android_platform_services.cpp
    android_upstream_bridge.cpp
    android_upstream_input.cpp
    android_upstream_platform.cpp
    android_host.cpp
    android_egl.cpp
    android_render_worker.cpp
    android_upstream_game.cpp
    engine_runtime.cpp
    game_data_mount.cpp
    engine_input.cpp
    engine_clock.cpp
    engine_graphics_config.cpp
)

target_compile_features(gtasan_native PRIVATE cxx_std_17)

# Android platform host APIs used by the native surface bridge.
find_library(android-lib android REQUIRED)
find_library(log-lib log REQUIRED)
find_library(egl-lib EGL REQUIRED)
find_library(gles-lib GLESv2 REQUIRED)
find_library(gles3-lib GLESv3 REQUIRED)
find_library(dl-lib dl REQUIRED)
find_library(aaudio-lib aaudio REQUIRED)
target_link_libraries(gtasan_native PRIVATE ${android-lib} ${log-lib} ${egl-lib} ${gles-lib} ${gles3-lib} ${dl-lib} ${aaudio-lib})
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
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2ATCConversion.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2Buffer.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2Debug.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2Misc.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2Shader.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2State.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq/es2/RQES2Texture.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_gl.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_os.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_pipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_custompipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomBuildingDNPipeline.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomBuildingPipeline.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomCarEnvMapPipeline.cpp"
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
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/opengllights.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/src/pipe/p2/mbr/nodeOpenGLSubmitNoLight.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/matfx/mbr/effectPipesMBR.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/skinmbr.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp")
    foreach(GTASAN_ES2_SOURCE IN LISTS GTASAN_ES2_SOURCES)
        if(NOT EXISTS "${GTASAN_ES2_SOURCE}")
            message(FATAL_ERROR
                "Upstream GLES2 slice requested, but a pinned renderer source is missing: "
                "${GTASAN_ES2_SOURCE}")
        endif()
    endforeach()

    # Define this before compile options expand the forced-include path.
    set(GTASAN_RQ_DIR "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq")

    add_library(gtasan_upstream_es2_renderer OBJECT ${GTASAN_ES2_SOURCES})
    target_compile_features(gtasan_upstream_es2_renderer PRIVATE cxx_std_17)
    target_include_directories(gtasan_upstream_es2_renderer PRIVATE
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
        "${GTASAN_SA_MODERN_ROOT}/src/Game"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/glad/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/rq"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/RWMBR/SDK/gl2toes2"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/OSWrapper/OS_BASE/OS")
    # Keep the GLES2 backend symbols distinct from the unprefixed render-queue
    # dispatcher. Every GLES2 implementation and glue translation unit must use
    # the same prefix as its RQBackendTable.cpp entry.
    target_compile_definitions(gtasan_upstream_es2_renderer PRIVATE
        RQ_BACKEND_PREFIX=gles2_)
    target_compile_options(gtasan_upstream_es2_renderer PRIVATE
        -include "${GTASAN_RQ_DIR}/RQBackendNames.h")

    # RenderQueue.cpp is shared dispatcher code, not a prefixed GLES2 backend unit.
    # Keep its common RQBuffer member names unprefixed while backend units use gles2_.
    set_source_files_properties(
        "${GTASAN_RQ_DIR}/RenderQueue.cpp"
        PROPERTIES COMPILE_OPTIONS "-URQ_BACKEND_PREFIX")
    # Match the upstream renderer's C++11 translation-unit mode for gl2toes2.
    # Match upstream's C++11 mode only for GL2-to-GLES2 compatibility units.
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
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_pipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/glue/rwmbr_custompipes.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomBuildingDNPipeline.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomBuildingPipeline.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer/pipes/CustomCarEnvMapPipeline.cpp"
        PROPERTIES COMPILE_OPTIONS "-std=gnu++11;-w")
    # Compile the upstream render-queue backend selector and GLES2 backend table separately.
    # The generated list mirrors the single GLES2 backend selected by this Android port.
    set(GTASAN_RQ_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/gtasan_rq")
    file(MAKE_DIRECTORY "${GTASAN_RQ_GENERATED_DIR}")
    file(WRITE "${GTASAN_RQ_GENERATED_DIR}/rq_backends.h" [=[
 // Generated for the Android compile-only GLES2 backend gate.
 #define GTASA_RQ_BACKENDS RQ_BACKEND("gles2", gles2_)
 ]=])

    add_library(gtasan_upstream_rq_dispatch OBJECT "${GTASAN_RQ_DIR}/RQBackend.cpp")
    target_compile_features(gtasan_upstream_rq_dispatch PRIVATE cxx_std_11)
    target_include_directories(gtasan_upstream_rq_dispatch PRIVATE
        "${GTASAN_RQ_DIR}"
        "${GTASAN_RQ_GENERATED_DIR}"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include")
    target_compile_options(gtasan_upstream_rq_dispatch PRIVATE -w)

    add_library(gtasan_upstream_rq_gles2_table OBJECT "${GTASAN_RQ_DIR}/RQBackendTable.cpp")
    target_compile_features(gtasan_upstream_rq_gles2_table PRIVATE cxx_std_11)
    target_include_directories(gtasan_upstream_rq_gles2_table PRIVATE
        "${GTASAN_RQ_DIR}"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include")
    target_compile_definitions(gtasan_upstream_rq_gles2_table PRIVATE
        RQ_BACKEND_PREFIX=gles2_
        RQ_BACKEND_VULKAN_WINDOW=0)
    target_compile_options(gtasan_upstream_rq_gles2_table PRIVATE
        -w
        -include "${GTASAN_RQ_DIR}/RQBackendNames.h")

    message(STATUS "GTA SAN: enabled pinned upstream GLES2 backend, glue, shared queue, and GL2 compatibility compile slice")
endif()

# Full portable Game + RenderWare source integration. The Linux platform-unit
# inventory is reused only as an exclusion list; no Linux executable/platform
# sources are added to the Android shared library.
option(GTASAN_ENABLE_UPSTREAM_GAME_CORE
       "Compile and link sa_modern Game and RenderWare core into gtasan_native" OFF)
if(GTASAN_ENABLE_UPSTREAM_GAME_CORE)
    if(NOT EXISTS "${GTASAN_SA_MODERN_ROOT}/port/linux/platform-units.cmake")
        message(FATAL_ERROR "Missing pinned sa_modern platform-units.cmake")
    endif()
    include("${GTASAN_SA_MODERN_ROOT}/port/linux/platform-units.cmake")
    file(GLOB_RECURSE GTASAN_GAME_CORE_SOURCES CONFIGURE_DEPENDS
        "${GTASAN_SA_MODERN_ROOT}/src/Game/*.cpp"
        "${GTASAN_SA_MODERN_ROOT}/src/Game/*.c")
    file(GLOB_RECURSE GTASAN_RENDERWARE_CORE_SOURCES CONFIGURE_DEPENDS
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/*.c")

    # Remove every source that upstream marks as platform-specific. These
    # require Android replacements and must not be compiled from the Linux port.
    foreach(GTASAN_PLATFORM_UNIT IN LISTS GTASA_PLATFORM_UNITS)
        list(REMOVE_ITEM GTASAN_GAME_CORE_SOURCES
            "${GTASAN_SA_MODERN_ROOT}/${GTASAN_PLATFORM_UNIT}")
        list(REMOVE_ITEM GTASAN_RENDERWARE_CORE_SOURCES
            "${GTASAN_SA_MODERN_ROOT}/${GTASAN_PLATFORM_UNIT}")
    endforeach()

    # The generic RenderWare tree also contains the legacy D3D9 native MBR
    # codec. It pulls D3D9-only device/raster types into Android GLES2 builds;
    # the GLES2 renderer supplies its own native pipeline implementation.
    list(REMOVE_ITEM GTASAN_RENDERWARE_CORE_SOURCES
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/world/pipe/p2/mbr/native.c")

    # The GL ES renderer's three game-side custom pipelines are supplied by
    # the upstream GLES2 slice above, not by their D3D9 source counterparts.
    foreach(GTASAN_D3D_PIPE IN ITEMS
        "src/Game/Pipes/MBR/CustomBuildingDNPipeline.cpp"
        "src/Game/Pipes/MBR/CustomBuildingPipeline.cpp"
        "src/Game/Pipes/MBR/CustomCarEnvMapPipeline.cpp")
        list(REMOVE_ITEM GTASAN_GAME_CORE_SOURCES
            "${GTASAN_SA_MODERN_ROOT}/${GTASAN_D3D_PIPE}")
    endforeach()

    if(NOT GTASAN_GAME_CORE_SOURCES OR NOT GTASAN_RENDERWARE_CORE_SOURCES)
        message(FATAL_ERROR "Upstream Game or RenderWare source inventory is empty")
    endif()

    add_library(gtasan_upstream_game_core OBJECT ${GTASAN_GAME_CORE_SOURCES})
    set_target_properties(gtasan_upstream_game_core PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS YES)
    add_library(gtasan_upstream_renderware_core OBJECT ${GTASAN_RENDERWARE_CORE_SOURCES})

    # RenderWare's PNG toolkit calls libpng 1.0.12. Build the pinned, patched
    # upstream libpng and zlib sources for Android instead of leaving their
    # symbols unresolved at the final shared-library link.
    set(GTASAN_PREPARED_DIR "${GTASAN_SA_MODERN_ROOT}/thirdparty/prepared")
    # Some source-staging snapshots omit this unmodified IJG utility file.
    # Restore it from the same pinned upstream revision before globbing JPEG C sources.
    if(NOT EXISTS "${GTASAN_PREPARED_DIR}/jpeg-6b/jutils.c")
        if(NOT EXISTS "${GTASAN_SA_MODERN_ROOT}/thirdparty/jpeg-6b/jutils.c")
            message(FATAL_ERROR "Pinned upstream JPEG jutils.c is missing from both prepared and source trees")
        endif()
        configure_file(
            "${GTASAN_SA_MODERN_ROOT}/thirdparty/jpeg-6b/jutils.c"
            "${GTASAN_PREPARED_DIR}/jpeg-6b/jutils.c"
            COPYONLY)
    endif()
    # Force a portable ARM64 implementation using a CMake bracket literal.
    # This avoids escape-sequence ambiguity and overwrites upstream MSVC asm.
    file(WRITE "${GTASAN_PREPARED_DIR}/libpng-1.0.12/pngrwreal.h" [=[
#ifndef PNGRWREAL_H
#define PNGRWREAL_H
static inline int int32fromfloat(float x) { return (int)x; }
#define int32fromreal(x) int32fromfloat((float)(x))
#endif
]=])
    file(GLOB GTASAN_LIBPNG_SOURCES
        "${GTASAN_PREPARED_DIR}/libpng-1.0.12/png*.c")
    file(GLOB GTASAN_ZLIB_SOURCES
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/zlib-1.1.3/*.c")
    file(GLOB GTASAN_LIBJPEG_SOURCES
        "${GTASAN_PREPARED_DIR}/jpeg-6b/*.c")
    file(GLOB GTASAN_LIBOGG_SOURCES
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libogg-1.3.6/src/*.c")
    file(GLOB GTASAN_LIBVORBIS_SOURCES
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libvorbis-1.3.7/lib/*.c")
    set(GTASAN_VORBISFILE_SOURCE
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libvorbis-1.3.7/lib/vorbisfile.c")
    if(NOT EXISTS "${GTASAN_VORBISFILE_SOURCE}")
        message(FATAL_ERROR "Pinned libvorbisfile.c is missing: ${GTASAN_VORBISFILE_SOURCE}")
    endif()
    list(APPEND GTASAN_LIBVORBIS_SOURCES "${GTASAN_VORBISFILE_SOURCE}")
    list(REMOVE_DUPLICATES GTASAN_LIBVORBIS_SOURCES)
    if(NOT GTASAN_LIBPNG_SOURCES OR NOT GTASAN_ZLIB_SOURCES OR NOT GTASAN_LIBJPEG_SOURCES OR NOT GTASAN_LIBOGG_SOURCES OR NOT GTASAN_LIBVORBIS_SOURCES)
        message(FATAL_ERROR "Pinned libpng, zlib, or libjpeg source inventory is empty")
    endif()
    # Explicitly retain the upstream Vorbis file API used by AEVorbisDecoder.
    # The full libvorbis implementation is included once in this object target.
    add_library(gtasan_upstream_image_code OBJECT
        ${GTASAN_LIBPNG_SOURCES}
        ${GTASAN_ZLIB_SOURCES}
        ${GTASAN_LIBJPEG_SOURCES}
        ${GTASAN_LIBOGG_SOURCES}
        ${GTASAN_LIBVORBIS_SOURCES})
    # Keep the JPEG no-backing-store memory shim as C; use the C runtime allocator.
    set_target_properties(gtasan_upstream_image_code PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS YES)
    target_include_directories(gtasan_upstream_image_code PRIVATE
        "${GTASAN_PREPARED_DIR}/libpng-1.0.12"
        "${GTASAN_PREPARED_DIR}/jpeg-6b"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/zlib-1.1.3"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libogg-1.3.6/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libvorbis-1.3.7/include")
    target_compile_definitions(gtasan_upstream_image_code PRIVATE
        PNG_USER_MEM_SUPPORTED PNG_NO_STDIO PNG_NO_PROGRESSIVE_READ PNG_NO_WRITE_tIME)
    target_compile_options(gtasan_upstream_image_code PRIVATE -w)

    # RenderWare's rpdbgerr.h includes a plugin-local rpplugin.h. Those
    # headers intentionally share a filename, so do NOT add every plugin
    # directory globally: give each translation unit only its own directory.
    foreach(GTASAN_RW_SOURCE IN LISTS GTASAN_RENDERWARE_CORE_SOURCES)
        get_filename_component(GTASAN_RW_SOURCE_DIR "${GTASAN_RW_SOURCE}" DIRECTORY)
        if(EXISTS "${GTASAN_RW_SOURCE_DIR}/rpplugin.h")
            set_property(SOURCE "${GTASAN_RW_SOURCE}" APPEND PROPERTY
                INCLUDE_DIRECTORIES "${GTASAN_RW_SOURCE_DIR}")
        endif()
    endforeach()
    set_target_properties(gtasan_upstream_renderware_core PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS YES)

    foreach(GTASAN_CORE_TARGET IN ITEMS
        gtasan_upstream_game_core gtasan_upstream_renderware_core)
        target_include_directories(${GTASAN_CORE_TARGET} PRIVATE
            "${GTASAN_SA_MODERN_ROOT}/src"
            "${GTASAN_SA_MODERN_ROOT}/src/Game"
            "${GTASAN_SA_MODERN_ROOT}/src/RenderWare"
            "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
            "${GTASAN_SA_MODERN_ROOT}/port/linux/include"
            "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
            "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
            "${GTASAN_SA_MODERN_ROOT}/thirdparty/gtasamf/include"
            "${GTASAN_SA_MODERN_ROOT}/thirdparty/libvorbis-1.3.7/include"
            "${GTASAN_SA_MODERN_ROOT}/thirdparty/libogg-1.3.6/include")
        target_compile_definitions(${GTASAN_CORE_TARGET} PRIVATE PLATFORM_LINUX NOASM)
        target_compile_options(${GTASAN_CORE_TARGET} PRIVATE
            -fno-strict-aliasing -fsigned-char -fno-exceptions -fno-rtti -fms-extensions)
    endforeach()

    # Match upstream Clang behavior: TaskSeekEntity.h template bodies refer to task
    # and ped-group types declared later through the original include graph.
    target_compile_options(gtasan_upstream_game_core PRIVATE
        -fdelayed-template-parsing
        -funsigned-char
        "SHELL:-include ${GTASAN_SA_MODERN_ROOT}/src/Game/precompiled.h"
        "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/sa_modern_android_compat.h")
    target_compile_options(gtasan_upstream_renderware_core PRIVATE
        -std=gnu99)

    if(NOT TARGET gtasan_upstream_es2_renderer)
        message(FATAL_ERROR "Game core integration requires GTASAN_ENABLE_UPSTREAM_RENDERER_SLICE=ON")
    endif()
    # Link pinned upstream Game + RenderWare + GLES2 objects into Android.
    # The upstream Linux executable and Linux platform units remain excluded.
    # Android implementations for the upstream Linux-port hooks referenced by
    # the game and GLES2 renderer. The audio null device is temporary until
    # the AAudio mixer adapter is connected to CAEAudioHardware.
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/android_upstream_input.cpp")
        message(FATAL_ERROR "Android upstream input bridge is missing")
    endif()
    # GLAD is generated as a standalone C translation unit in the pinned
    # upstream checkout. gl_loader.cpp only wraps its API; without gl.c the
    # final Android shared-library link has undefined gladLoad* symbols.
    set(GTASAN_GLAD_SOURCE "${GTASAN_SA_MODERN_ROOT}/thirdparty/glad/src/gl.c")
    if(NOT EXISTS "${GTASAN_GLAD_SOURCE}")
        message(FATAL_ERROR "Pinned upstream GLAD implementation is missing: ${GTASAN_GLAD_SOURCE}")
    endif()
    target_sources(gtasan_native PRIVATE
        "${GTASAN_GLAD_SOURCE}"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/stubs/audio_null.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/stubs/render_null.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/win32.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/paths.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/settings.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/gl_loader.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/cdstream_linux.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform/discord_presence.cpp"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/stubs/usertracks_null.cpp"
        $<TARGET_OBJECTS:gtasan_upstream_game_core>
        $<TARGET_OBJECTS:gtasan_upstream_renderware_core>
        $<TARGET_OBJECTS:gtasan_upstream_image_code>
        $<TARGET_OBJECTS:gtasan_upstream_es2_renderer>
        $<TARGET_OBJECTS:gtasan_upstream_rq_dispatch>
        $<TARGET_OBJECTS:gtasan_upstream_rq_gles2_table>)
    target_include_directories(gtasan_native PRIVATE
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/Game"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
        "${GTASAN_SA_MODERN_ROOT}/src"
        "${GTASAN_SA_MODERN_ROOT}/src/Game"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare"
        "${GTASAN_SA_MODERN_ROOT}/src/RenderWare/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/include"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/platform"
        "${GTASAN_SA_MODERN_ROOT}/port/linux/renderer"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/gtasamf/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libvorbis-1.3.7/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/libogg-1.3.6/include"
        "${GTASAN_SA_MODERN_ROOT}/thirdparty/glad/include")
    target_compile_definitions(gtasan_native PRIVATE PLATFORM_LINUX NOASM GTASA_PORT_GLES2)
    target_compile_options(gtasan_native PRIVATE -fms-extensions)
    target_link_libraries(gtasan_native PRIVATE m)
    message(STATUS "GTA SAN: upstream Game, RenderWare, image code and GLES2 renderer linked into gtasan_native")
endif()
