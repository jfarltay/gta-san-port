#include <jni.h>
#include <android/native_window_jni.h>

#include "android_host.h"
#include "android_render_worker.h"
#include "game_data_mount.h"
#include "engine_graphics_config.h"
#include "engine_input.h"
#include "android_platform_services.h"

extern "C" JNIEXPORT jboolean JNICALL
Java_com_matrix_gtasan_NativeEngine_initializePlatformServices(
        JNIEnv* env, jobject, jstring files_dir, jstring cache_dir) {
    if (files_dir == nullptr || cache_dir == nullptr) return JNI_FALSE;
    const char* files = env->GetStringUTFChars(files_dir, nullptr);
    const char* cache = env->GetStringUTFChars(cache_dir, nullptr);
    if (files == nullptr || cache == nullptr) {
        if (files) env->ReleaseStringUTFChars(files_dir, files);
        if (cache) env->ReleaseStringUTFChars(cache_dir, cache);
        return JNI_FALSE;
    }
    const bool ok = gtasan::android_platform::initialize(files, cache);
    env->ReleaseStringUTFChars(files_dir, files);
    env->ReleaseStringUTFChars(cache_dir, cache);
    return ok ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_shutdownPlatformServices(JNIEnv*, jobject) {
    gtasan::android_platform::shutdown();
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject) {
    char status[1400];
    gtasan::android_host::get_status(status, sizeof(status));
    return env->NewStringUTF(status);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onSurfaceChanged(JNIEnv*, jobject, jint width, jint height) {
    gtasan::android_host::on_surface_changed(width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onTouch(JNIEnv*, jobject, jint, jfloat, jfloat) {
    gtasan::android_host::on_touch();
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setVirtualInput(JNIEnv*, jobject, jfloat x, jfloat y, jint buttons) {
    gtasan::engine_input::update(x, y, buttons);
    gtasan::android_host::set_virtual_input(x, y, buttons);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setMotionInput(JNIEnv*, jobject, jfloat yawRate, jfloat pitchRate) {
    gtasan::engine_input::update_motion(yawRate, pitchRate);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppResume(JNIEnv*, jobject) {
    gtasan::android_host::on_resume();
    gtasan::android_render_worker::start();
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppPause(JNIEnv*, jobject) {
    gtasan::engine_input::reset();
    gtasan::android_host::on_pause();
    gtasan::android_render_worker::stop();
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onGlContextChanged(JNIEnv*, jobject, jboolean ready) {
    gtasan::android_host::set_gl_context_ready(ready == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setSurface(JNIEnv* env, jobject, jobject surface) {
    ANativeWindow* next = surface ? ANativeWindow_fromSurface(env, surface) : nullptr;
    gtasan::android_host::replace_surface(next);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_matrix_gtasan_NativeEngine_mountGameData(JNIEnv* env, jobject, jstring path) {
    if (path == nullptr) return JNI_FALSE;
    const char* chars = env->GetStringUTFChars(path, nullptr);
    if (chars == nullptr) return JNI_FALSE;
    const bool mounted = gtasan::game_data_mount::mount(chars);
    env->ReleaseStringUTFChars(path, chars);
    return mounted ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_unmountGameData(JNIEnv*, jobject) {
    gtasan::game_data_mount::unmount();
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_configureGraphics(
        JNIEnv*, jobject, jint width, jint height, jint fps_cap,
        jfloat render_scale, jboolean shadows, jboolean reflections) {
    gtasan::engine_graphics_config::set({
        width, height, fps_cap, render_scale,
        shadows == JNI_TRUE, reflections == JNI_TRUE
    });
}
