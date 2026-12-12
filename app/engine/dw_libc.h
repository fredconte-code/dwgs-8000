/* Copyright (c) 2026 Conte Audio Lab */
/* The libc the firmware may use: on the FM-1, felucca-bsp's chip/libc.c is freestanding and has only memset, memcpy
 * and memcmp (no headers either), so the few string routines the screens need are here. */
#ifndef DW_LIBC_H
#define DW_LIBC_H

#if defined(__has_include)
#if __has_include(<string.h>)
#include <string.h>
#define DW_HAVE_STRING_H 1
#endif
#endif

#ifndef DW_HAVE_STRING_H
void *memset(void *d, int c, __SIZE_TYPE__ n);
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ n);
#endif

static inline int dw_streq(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* copies s into d (cap bytes), always terminated, truncating */
static inline void dw_strcpy(char *d, const char *s, unsigned cap)
{
    unsigned i = 0;
    while (s[i] && i + 1 < cap) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}

#endif
