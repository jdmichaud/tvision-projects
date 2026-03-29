#ifndef TVISION_TTYPES_H
#define TVISION_TTYPES_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef unsigned short ushort;
typedef unsigned char uchar;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef int Boolean;

enum { False = 0, True = 1 };

typedef void *TTimerId;
typedef int ccIndex;

enum { ccNotFound = -1 };

/* maxCharSize: max bytes per character in UTF-8 */
enum { maxCharSize = 4 };

/* TStringView - non-owning string slice */
typedef struct TStringView {
    const char *str;
    size_t len;
} TStringView;

static inline TStringView tv_sv(const char *s) {
    TStringView v;
    v.str = s;
    v.len = s ? strlen(s) : 0;
    return v;
}

static inline TStringView tv_svn(const char *s, size_t n) {
    TStringView v;
    v.str = s;
    v.len = n;
    return v;
}

static inline Boolean tv_sv_eq(TStringView a, TStringView b) {
    if (a.len != b.len) return False;
    if (a.len == 0) return True;
    return memcmp(a.str, b.str, a.len) == 0 ? True : False;
}

/* TPoint */
typedef struct TPoint {
    int x, y;
} TPoint;

static inline TPoint tv_point(int x, int y) {
    TPoint p;
    p.x = x;
    p.y = y;
    return p;
}

/* TRect */
typedef struct TRect {
    TPoint a, b;
} TRect;

static inline TRect tv_rect(int ax, int ay, int bx, int by) {
    TRect r;
    r.a.x = ax; r.a.y = ay;
    r.b.x = bx; r.b.y = by;
    return r;
}

static inline TRect tv_rect_from_point(TPoint origin, TPoint size) {
    TRect r;
    r.a = origin;
    r.b.x = origin.x + size.x;
    r.b.y = origin.y + size.y;
    return r;
}

static inline int tv_max(int a, int b) { return a > b ? a : b; }
static inline int tv_min(int a, int b) { return a < b ? a : b; }
static inline size_t tv_max_sz(size_t a, size_t b) { return a > b ? a : b; }
static inline size_t tv_min_sz(size_t a, size_t b) { return a < b ? a : b; }

static inline void tv_rect_grow(TRect *r, int dx, int dy) {
    r->a.x -= dx; r->a.y -= dy;
    r->b.x += dx; r->b.y += dy;
}

static inline void tv_rect_move(TRect *r, int dx, int dy) {
    r->a.x += dx; r->a.y += dy;
    r->b.x += dx; r->b.y += dy;
}

#endif /* TVISION_TTYPES_H */
