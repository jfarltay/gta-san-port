#pragma once
#include <strings.h>
#include <ctype.h>
#include <string.h>

/* MSVC/POSIX string compatibility for the Android NDK. */
#ifndef stricmp
#define stricmp strcasecmp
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
