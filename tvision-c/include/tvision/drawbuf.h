#ifndef TVISION_DRAWBUF_H
#define TVISION_DRAWBUF_H

#include <tvision/ttypes.h>
#include <tvision/scrncell.h>
#include <tvision/colors.h>

/*
 * TDrawBuffer - buffer for rendering view contents before writing to screen.
 * In C99, we manage this as a simple struct with init/destroy functions.
 */
typedef struct TDrawBuffer {
    TScreenCell *data;
    ushort capacity;
} TDrawBuffer;

void tdrawbuffer_init(TDrawBuffer *self);
void tdrawbuffer_destroy(TDrawBuffer *self);

void tdrawbuffer_move_char(TDrawBuffer *self, ushort indent, char c,
                           TColorAttr attr, ushort count);
void tdrawbuffer_move_buf(TDrawBuffer *self, ushort indent, const void *source,
                          TColorAttr attr, ushort count);
ushort tdrawbuffer_move_str(TDrawBuffer *self, ushort indent, TStringView str,
                            TColorAttr attr, ushort maxStrWidth, ushort strIndent);
ushort tdrawbuffer_move_cstr(TDrawBuffer *self, ushort indent, TStringView str,
                             TAttrPair attrs, ushort maxStrWidth, ushort strIndent);

/* TPalette - color palette management */
typedef struct TPalette {
    TColorAttr *data; /* data[0].value = length, data[1..n] = palette entries */
} TPalette;

void tpalette_init(TPalette *self, const char *d, ushort len);
void tpalette_init_copy(TPalette *self, const TPalette *other);
void tpalette_destroy(TPalette *self);
void tpalette_assign(TPalette *self, const TPalette *other);

/* TCommandSet - set of enabled/disabled commands (256 bits) */
typedef struct TCommandSet {
    uchar cmds[32];
} TCommandSet;

void tcmdset_init(TCommandSet *self);
void tcmdset_copy(TCommandSet *self, const TCommandSet *other);
Boolean tcmdset_has(const TCommandSet *self, int cmd);
void tcmdset_enable_cmd(TCommandSet *self, int cmd);
void tcmdset_disable_cmd(TCommandSet *self, int cmd);
void tcmdset_enable_set(TCommandSet *self, const TCommandSet *other);
void tcmdset_disable_set(TCommandSet *self, const TCommandSet *other);
Boolean tcmdset_is_empty(const TCommandSet *self);

#endif /* TVISION_DRAWBUF_H */
