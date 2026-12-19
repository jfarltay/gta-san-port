#include <jni.h>

extern "C"
JNIEXPORT jstring JNICALL
Java_com_matrix_gtasan_NativeEngine_getStatus(JNIEnv* env, jobject /* thiz */) {
    constexpr const char* status =
        "ARM64 native bridge loaded. GTA SA game engine is not integrated yet.";
    return env->NewStringUTF(status);
}
