#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <mutex>
#include <atomic>
#include <cstdio>

namespace {
std::atomic<int> g_width{0};
std::atomic<int> g_height{0};
std::atomic<int> g_touch_count{0};
std::atomic<float> g_move_x{0.0f};
std::atomic<float> g_move_y{0.0f};
std::atomic<int> g_buttons{0};
std::atomic<bool> g_app_resumed{false};
std::atomic<bool> g_gl_ready{false};
std::atomic<int> g_lifecycle_events{0};
std::mutex g_window_mutex;
ANativeWindow* g_window = nullptr;

void releaseWindowLocked() {
    if (g_window) {
        ANativeWindow_release(g_window);
        g_window = nullptr;
    }
    g_width.store(0);
    g_height.store(0);
}
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject) {
    char status[192];
    std::snprintf(status, sizeof(status),
        "ARM64 bridge ready | surface=%dx%d | touches=%d | input=%.2f,%.2f/%d | app=%s | GL=%s | lifecycle=%d | engine not integrated",
        g_width.load(), g_height.load(), g_touch_count.load(),
        g_move_x.load(), g_move_y.load(), g_buttons.load(),
        g_app_resumed.load() ? "resumed" : "paused",
        g_gl_ready.load() ? "ready" : "waiting", g_lifecycle_events.load());
    return env->NewStringUTF(status);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onSurfaceChanged(JNIEnv*, jobject, jint width, jint height) {
    g_width.store(width);
    g_height.store(height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onTouch(JNIEnv*, jobject, jint, jfloat, jfloat) {
    g_touch_count.fetch_add(1);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setVirtualInput(JNIEnv*, jobject, jfloat x, jfloat y, jint buttons) {
    g_move_x.store(x);
    g_move_y.store(y);
    g_buttons.store(buttons);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppResume(JNIEnv*, jobject) {
    g_app_resumed.store(true);
    g_lifecycle_events.fetch_add(1);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppPause(JNIEnv*, jobject) {
    g_app_resumed.store(false);
    g_gl_ready.store(false);
    g_move_x.store(0.0f);
    g_move_y.store(0.0f);
    g_buttons.store(0);
    {
        std::lock_guard<std::mutex> lock(g_window_mutex);
        releaseWindowLocked();
    }
    g_lifecycle_events.fetch_add(1);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onGlContextChanged(JNIEnv*, jobject, jboolean ready) {
    g_gl_ready.store(ready == JNI_TRUE);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_setSurface(JNIEnv* env, jobject, jobject surface) {
    ANativeWindow* next = surface ? ANativeWindow_fromSurface(env, surface) : nullptr;
    std::lock_guard<std::mutex> lock(g_window_mutex);
    releaseWindowLocked();
    g_window = next;
    if (g_window) {
        g_width.store(ANativeWindow_getWidth(g_window));
        g_height.store(ANativeWindow_getHeight(g_window));
    } else {
        g_gl_ready.store(false);
    }
}
