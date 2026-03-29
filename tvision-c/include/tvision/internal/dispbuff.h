#ifndef TVISION_DISPBUFF_H
#define TVISION_DISPBUFF_H

#include <tvision/ttypes.h>
#include <tvision/scrncell.h>
#include <limits.h>

typedef struct DisplayAdapter DisplayAdapter;

typedef struct DispRange {
    int begin, end;
} DispRange;

typedef struct DisplayBuffer {
    TScreenCell *buffer;
    TScreenCell *flushBuffer;
    DispRange *rowDamage;
    size_t bufCapacity;
    size_t rowDamageCapacity;

    TPoint size;
    int caretSize;

    Boolean wideOverlapping;
    Boolean screenTouched;
    Boolean caretOrCursorChanged;

    TPoint caretPosition;
    int newCaretSize;

    TPoint cursorPosition;
    Boolean cursorVisible;
    TColorAttr attrUnderCursor;

    Boolean limitFPS;
    int64_t flushDelayUs;   /* microseconds */
    int64_t lastFlushUs;    /* microseconds since epoch */
    int64_t pendingFlushUs; /* 0 = none */
} DisplayBuffer;

void tv_dispbuf_init(DisplayBuffer *db);
void tv_dispbuf_destroy(DisplayBuffer *db);
void tv_dispbuf_reset(DisplayBuffer *db);
TScreenCell *tv_dispbuf_reload_screen_info(DisplayBuffer *db, DisplayAdapter *display);
void tv_dispbuf_clear_screen(DisplayBuffer *db, DisplayAdapter *display);
void tv_dispbuf_redraw_screen(DisplayBuffer *db, DisplayAdapter *display);
void tv_dispbuf_flush_screen(DisplayBuffer *db, DisplayAdapter *display);
void tv_dispbuf_set_caret_size(DisplayBuffer *db, int size);
void tv_dispbuf_set_caret_position(DisplayBuffer *db, int x, int y);
void tv_dispbuf_screen_write(DisplayBuffer *db, int x, int y, TScreenCell *buf, int len);
void tv_dispbuf_set_cursor_position(DisplayBuffer *db, int x, int y);
void tv_dispbuf_set_cursor_visibility(DisplayBuffer *db, Boolean visible);
int tv_dispbuf_time_until_pending_flush_ms(DisplayBuffer *db);

static inline Boolean tv_dispbuf_in_bounds(const DisplayBuffer *db, int x, int y)
{
    return 0 <= x && x < db->size.x && 0 <= y && y < db->size.y;
}

#endif /* TVISION_DISPBUFF_H */
