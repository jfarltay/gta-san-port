#pragma once

namespace gtasan::android_gles_caps {

struct Capabilities {
    int es_major = 0;
    int es_minor = 0;
    int max_texture_size = 0;
    int max_renderbuffer_size = 0;
    int max_samples = 1;
    bool framebuffer_blit = false;
    bool multisample_renderbuffer = false;
    bool etc2 = false;
    bool dxt1 = false;
    bool s3tc = false;
    bool astc_ldr = false;
    bool anisotropic_filtering = false;
};

// Must be called on the thread with the Android EGL context current.
Capabilities query_current_context();

}  // namespace gtasan::android_gles_caps
