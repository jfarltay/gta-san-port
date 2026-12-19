#include <jni.h>
#include <android/native_window_jni.h>

#include "android_host.h"
#include "android_render_worker.h"

extern "C" JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject) {
    char status[256];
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
    gtasan::android_host::set_virtual_input(x, y, buttons);
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppResume(JNIEnv*, jobject) {
    gtasan::android_host::on_resume();
    gtasan::android_render_worker::start();
}

extern "C" JNIEXPORT void JNICALL
Java_com_matrix_gtasan_NativeEngine_onAppPause(JNIEnv*, jobject) {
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
