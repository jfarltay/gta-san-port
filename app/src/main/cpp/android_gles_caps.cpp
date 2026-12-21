#include "android_gles_caps.h"

#include <GLES2/gl2.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>

#include <cstdio>
#include <cstring>

namespace gtasan::android_gles_caps {
namespace {

bool has_extension(const char* list, const char* wanted) {
    if (!list || !wanted || !*wanted) return false;
    const std::size_t n = std::strlen(wanted);
    const char* at = list;
    while ((at = std::strstr(at, wanted)) != nullptr) {
        const bool left = at == list || at[-1] == ' ';
        const char after = at[n];
        const bool right = after == '\0' || after == ' ';
        if (left && right) return true;
        at += n;
    }
    return false;
}

void parse_version(const char* version, int* major, int* minor) {
    *major = *minor = 0;
    if (!version) return;
    const char* es = std::strstr(version, "OpenGL ES");
    const char* digits = es ? es + std::strlen("OpenGL ES") : version;
    while (*digits && (*digits < '0' || *digits > '9')) ++digits;
    if (*digits) std::sscanf(digits, "%d.%d", major, minor);
}

bool extension_present(const char* name, const char* legacy_list, int major) {
    if (has_extension(legacy_list, name)) return true;
    if (major < 3) return false;
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; ++i) {
        const auto* item = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
        if (item && std::strcmp(item, name) == 0) return true;
    }
    return false;
}
}  // namespace

Capabilities query_current_context() {
    Capabilities out;
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    parse_version(version, &out.es_major, &out.es_minor);
    // ES 3.x requires indexed extension enumeration; GL_EXTENSIONS on glGetString
    // is invalid there and would leave a GL error pending.
    const auto* extensions = out.es_major >= 3 ? nullptr :
        reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));

    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &out.max_texture_size);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &out.max_renderbuffer_size);
    out.framebuffer_blit = out.es_major >= 3;
    out.multisample_renderbuffer = out.es_major >= 3;
    if (out.es_major >= 3) glGetIntegerv(GL_MAX_SAMPLES, &out.max_samples);

    out.etc2 = out.es_major >= 3 ||
        extension_present("GL_OES_compressed_ETC2_RGB8_texture", extensions, out.es_major) ||
        extension_present("GL_OES_compressed_ETC2_RGBA8_texture", extensions, out.es_major);
    out.dxt1 = extension_present("GL_EXT_texture_compression_dxt1", extensions, out.es_major);
    out.s3tc = extension_present("GL_EXT_texture_compression_s3tc", extensions, out.es_major);
    out.astc_ldr = extension_present("GL_KHR_texture_compression_astc_ldr", extensions, out.es_major);
    out.anisotropic_filtering =
        extension_present("GL_EXT_texture_filter_anisotropic", extensions, out.es_major);
    if (out.max_samples < 1) out.max_samples = 1;
    return out;
}

}  // namespace gtasan::android_gles_caps
