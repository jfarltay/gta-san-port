#pragma once
#include <strings.h>
#include <ctype.h>
#include <string.h>

/* MSVC/POSIX string compatibility for the Android NDK. */
/* Upstream later aliases strcasecmp to stricmp, so keep stricmp as a real function. */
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

/* Upstream's Windows-only global conflicts with Bionic's gamma() declaration. */
#define gamma gtasan_gamma
