#include <jni.h>
#include <android/native_window_jni.h>

#include "android_host.h"
#include "android_render_worker.h"
#include "game_data_mount.h"
#include "engine_graphics_config.h"
#include "engine_input.h"
#include "engine_runtime.h"
#include <string>
#include <vector>
#include <cstdio>

extern "C" bool gtasan_upstream_engine_symbols_resolved();

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_matrix_gtasan_NativeEngine_getGameInputSnapshot(JNIEnv* env, jobject) {
    const auto input = gtasan::engine_runtime::latest_game_input();
    const jfloat values[] = {
        input.move_x, input.move_y, input.look_x, input.look_y,
        static_cast<jfloat>(input.raw_buttons),
        input.jump ? 1.0f : 0.0f, input.action ? 1.0f : 0.0f,
        input.run ? 1.0f : 0.0f, input.sprint ? 1.0f : 0.0f,
        input.fire ? 1.0f : 0.0f, input.aim ? 1.0f : 0.0f
    };
    jfloatArray snapshot = env->NewFloatArray(11);
    if (snapshot != nullptr) env->SetFloatArrayRegion(snapshot, 0, 11, values);
    return snapshot;
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject) {
    char host_status[320];
    char status[384];
    gtasan::android_host::get_status(host_status, sizeof(host_status));
    const bool upstream_linked = gtasan_upstream_engine_symbols_resolved();
    std::snprintf(status, sizeof(status), "%s | upstream-frame-symbols=%s",
        host_status, upstream_linked ? "resolved" : "missing");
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
Java_com_matrix_gtasan_NativeEngine_setGamepadMove(JNIEnv*, jobject, jfloat x, jfloat y) {
    gtasan::engine_input::update_gamepad_move(x, y);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setMotionInput(JNIEnv*, jobject, jfloat yawRate, jfloat pitchRate) {
    gtasan::engine_input::update_motion(yawRate, pitchRate);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setKeyState(JNIEnv*, jobject, jint keyCode, jboolean pressed) {
    gtasan::engine_input::set_key_state(keyCode, pressed == JNI_TRUE);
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
        jfloat render_scale, jboolean shadows, jboolean reflections,
        jint texture_quality, jint view_distance, jint anti_aliasing,
        jint memory_budget_mb, jboolean post_processing,
        jboolean texture_streaming, jboolean adaptive_memory) {
    gtasan::engine_graphics_config::set({
        width, height, fps_cap, render_scale,
        shadows == JNI_TRUE, reflections == JNI_TRUE,
        texture_quality, view_distance, anti_aliasing, memory_budget_mb,
        post_processing == JNI_TRUE, texture_streaming == JNI_TRUE,
        adaptive_memory == JNI_TRUE
    });
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getGameDataStatus(JNIEnv* env, jobject) {
    std::vector<std::string> missing;
    const bool valid = gtasan::game_data_mount::validate_required_layout(&missing);
    std::string status = gtasan::game_data_mount::is_mounted() ? (valid ? "valid" : "mounted-invalid") : "not-mounted";
    if (!missing.empty()) {
        status += " | missing: ";
        for (std::size_t i = 0; i < missing.size(); ++i) {
            if (i) status += ", ";
            status += missing[i];
        }
    }
    return env->NewStringUTF(status.c_str());
}
