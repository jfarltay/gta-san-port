#include <jni.h>
#include <atomic>
#include <cstdio>

namespace {
std::atomic<int> g_width{0};
std::atomic<int> g_height{0};
std::atomic<int> g_touch_count{0};
std::atomic<float> g_move_x{0.0f};
std::atomic<float> g_move_y{0.0f};
std::atomic<int> g_buttons{0};
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject) {
    char status[160];
    std::snprintf(status, sizeof(status),
        "ARM64 bridge ready | surface=%dx%d | touch events=%d | GTA engine not integrated",
        g_width.load(), g_height.load(), g_touch_count.load());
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
