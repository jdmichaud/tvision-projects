#ifndef TVISION_TEXTVIEW_H
#define TVISION_TEXTVIEW_H

#include <tvision/views.h>

/* TTerminal */
typedef struct TTerminal {
    TView view;
    void *hScrollBar;
    void *vScrollBar;
    char *buffer;
    uint bufSize;
    ushort queBack;
    ushort queFront;
    TPoint delta;
    TPoint limit;
} TTerminal;

void tterminal_init(TTerminal *self, TRect bounds, void *hScrollBar, void *vScrollBar, uint aBufSize);
void tterminal_destroy(TTerminal *self);
void tterminal_draw(TTerminal *self);
int tterminal_do_sputn(TTerminal *self, const char *str, int count);
void tterminal_write_str(TTerminal *self, const char *str);
ushort tterminal_prev_lines(TTerminal *self, ushort pos, ushort lines);

#endif /* TVISION_TEXTVIEW_H */
