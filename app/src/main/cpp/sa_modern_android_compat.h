#pragma once
#include <math.h> // Declare Bionic gamma() before renaming the upstream CGamma variable.
#include <strings.h>
#include <ctype.h>
#include <string.h>

/* MSVC/POSIX string compatibility for the Android NDK. */
/* Upstream later aliases POSIX names, so keep compatibility names as real functions. */
#ifdef __cplusplus
static inline int strnicmp(const char *left, const char *right, size_t count) {
    return strncasecmp(left, right, count);
}
#else
int strnicmp(const char *left, const char *right, size_t count);
#endif

#ifndef __cplusplus
int stricmp(const char *left, const char *right);
#else
static inline int stricmp(const char *left, const char *right) {
    return strcasecmp(left, right);
}
#endif
#ifndef _stricmp
#define _stricmp strcasecmp
#endif
static inline char *gtasan_strlwr(char *value) {
    if (value == 0) return value;
    for (char *p = value; *p != '\0'; ++p)
        *p = (char)tolower((unsigned char)*p);
    return value;
}
#ifndef strlwr
#define strlwr gtasan_strlwr
#endif

static inline char *gtasan_strupr(char *value) {
    if (value == 0) return value;
    for (char *p = value; *p != '\0'; ++p)
        *p = (char)toupper((unsigned char)*p);
    return value;
}
#ifndef strupr
#define strupr gtasan_strupr
#endif

/* Upstream's Windows-only global conflicts with Bionic's gamma() declaration. */
#define gamma gtasan_gamma
