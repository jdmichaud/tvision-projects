/*------------------------------------------------------------*/
/* filename - dispbuff.c                                     */
/*                                                           */
/* Display buffer - screen buffering and flush logic         */
/*------------------------------------------------------------*/

#include <tvision/internal/dispbuff.h>
#include <tvision/internal/codepage.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifndef _WIN32
#include <time.h>
#endif

/* Default FPS limit */
enum { defaultFPS = 60 };

static int64_t get_time_us(void)
{
#ifndef _WIN32
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#else
    return 0;
#endif
}

void tv_dispbuf_init(DisplayBuffer *db)
{
    int fps;
    const char *env;

    memset(db, 0, sizeof(*db));
#ifdef _WIN32
    db->wideOverlapping = False;
#else
    db->wideOverlapping = True;
#endif
    db->caretSize = -1;
    db->caretPosition.x = -1;
    db->caretPosition.y = -1;

    /* Check FPS limit */
    env = getenv("TVISION_MAX_FPS");
    fps = env ? atoi(env) : defaultFPS;
    db->limitFPS = (fps > 0) ? True : False;
    if (db->limitFPS)
        db->flushDelayUs = 1000000 / fps;
}

void tv_dispbuf_destroy(DisplayBuffer *db)
{
    free(db->buffer);
    free(db->flushBuffer);
    free(db->rowDamage);
    db->buffer = NULL;
    db->flushBuffer = NULL;
    db->rowDamage = NULL;
    db->bufCapacity = 0;
    db->rowDamageCapacity = 0;
}

void tv_dispbuf_reset(DisplayBuffer *db)
{
    tv_dispbuf_destroy(db);
    db->caretSize = -1;
}

static void dispbuf_resize(DisplayBuffer *db)
{
    size_t cells = (size_t)db->size.x * db->size.y;
    size_t rows = (size_t)db->size.y;
    size_t i;

    /* Resize cell buffers */
    if (cells > db->bufCapacity)
    {
        free(db->buffer);
        free(db->flushBuffer);
        db->buffer = (TScreenCell *)calloc(cells, sizeof(TScreenCell));
        db->flushBuffer = (TScreenCell *)calloc(cells, sizeof(TScreenCell));
        db->bufCapacity = cells;
    }
    else
    {
        memset(db->buffer, 0, cells * sizeof(TScreenCell));
        memset(db->flushBuffer, 0, cells * sizeof(TScreenCell));
    }

    /* Resize row damage */
    if (rows > db->rowDamageCapacity)
    {
        free(db->rowDamage);
        db->rowDamage = (DispRange *)malloc(rows * sizeof(DispRange));
        db->rowDamageCapacity = rows;
    }
    for (i = 0; i < rows; ++i)
    {
        db->rowDamage[i].begin = INT_MAX;
        db->rowDamage[i].end = INT_MIN;
    }
}

TScreenCell *tv_dispbuf_reload_screen_info(DisplayBuffer *db, DisplayAdapter *display)
{
    /* In the C99 version, the display adapter is not directly used here.
     * The caller should set db->size before calling, or we detect from console. */
    (void)display;
    db->caretSize = -1;
    dispbuf_resize(db);
    return db->buffer;
}

void tv_dispbuf_clear_screen(DisplayBuffer *db, DisplayAdapter *display)
{
    (void)display;
    dispbuf_resize(db);
}

void tv_dispbuf_redraw_screen(DisplayBuffer *db, DisplayAdapter *display)
{
    size_t i;
    (void)display;
    db->screenTouched = True;
    db->lastFlushUs = 0;
    if (db->flushBuffer)
        memset(db->flushBuffer, 0, (size_t)db->size.x * db->size.y * sizeof(TScreenCell));
    if (db->rowDamage)
    {
        for (i = 0; i < (size_t)db->size.y; ++i)
        {
            db->rowDamage[i].begin = 0;
            db->rowDamage[i].end = db->size.x - 1;
        }
    }
    tv_dispbuf_flush_screen(db, display);
}

void tv_dispbuf_set_caret_size(DisplayBuffer *db, int size)
{
    db->newCaretSize = size;
}

void tv_dispbuf_set_caret_position(DisplayBuffer *db, int x, int y)
{
    db->caretPosition.x = x;
    db->caretPosition.y = y;
    db->caretOrCursorChanged = True;
}

static void dispbuf_set_dirty(DisplayBuffer *db, int x, int y, int len)
{
    DispRange *dam = &db->rowDamage[y];
    if (x < dam->begin)
        dam->begin = x;
    if (x + len - 1 > dam->end)
        dam->end = x + len - 1;
}

void tv_dispbuf_screen_write(DisplayBuffer *db, int x, int y, TScreenCell *buf, int len)
{
    if (tv_dispbuf_in_bounds(db, x, y) && len > 0)
    {
        int maxLen = db->size.x - x;
        TScreenCell *dst;
        if (len > maxLen) len = maxLen;
        dst = &db->buffer[y * db->size.x + x];

        if (buf != dst)
        {
            /* Check for overlap */
            TScreenCell *srcEnd = buf + len;
            TScreenCell *dstEnd = dst + len;
            if ((buf < dstEnd && srcEnd > dst))
                memmove(dst, buf, (size_t)len * sizeof(TScreenCell));
            else
                memcpy(dst, buf, (size_t)len * sizeof(TScreenCell));
        }

        dispbuf_set_dirty(db, x, y, len);
        db->screenTouched = True;
    }
}

void tv_dispbuf_set_cursor_position(DisplayBuffer *db, int x, int y)
{
    TPoint pos;
    pos.x = x;
    pos.y = y;
    if (db->cursorVisible &&
        (db->cursorPosition.x != pos.x || db->cursorPosition.y != pos.y))
        db->caretOrCursorChanged = True;
    db->cursorPosition = pos;
}

void tv_dispbuf_set_cursor_visibility(DisplayBuffer *db, Boolean visible)
{
    if (db->cursorVisible != visible)
        db->caretOrCursorChanged = True;
    db->cursorVisible = visible;
}

static Boolean dispbuf_time_to_flush(DisplayBuffer *db)
{
    if (db->limitFPS)
    {
        int64_t now = get_time_us();
        int64_t flushTime = db->lastFlushUs + db->flushDelayUs;
        if (flushTime <= now)
        {
            db->lastFlushUs = now;
            db->pendingFlushUs = 0;
        }
        else
        {
            db->pendingFlushUs = flushTime;
            return False;
        }
    }
    return True;
}

int tv_dispbuf_time_until_pending_flush_ms(DisplayBuffer *db)
{
    int64_t now;
    if (db->pendingFlushUs == 0)
        return -1;
    now = get_time_us();
    if (db->pendingFlushUs < now)
        return 0;
    return (int)((db->pendingFlushUs - now + 999) / 1000);
}

static void dispbuf_validate_cell(DisplayBuffer *db, TScreenCell *cell)
{
    TCellChar *ch = &cell->_ch;
    (void)db;

    if (ch->_text[1] == '\0') /* size 1 */
    {
        unsigned char c = (unsigned char)ch->_text[0];
        if (c == '\0')
            ch->_text[0] = ' ';
        else if (c < ' ' || c >= 0x7F)
        {
            /* Translate from codepage as fallback */
            uint32_t packed = tv_cp_to_packed_utf8(c);
            tcellchar_move_multibyte_u32(ch, packed, False);
        }
    }
}

void tv_dispbuf_flush_screen(DisplayBuffer *db, DisplayAdapter *display)
{
    int y, x;
    (void)display;

    if (!(db->screenTouched || db->caretOrCursorChanged || db->caretSize != db->newCaretSize))
        return;
    if (!dispbuf_time_to_flush(db))
        return;

    /* Simple flush: mark everything as flushed */
    if (db->buffer && db->flushBuffer)
    {
        for (y = 0; y < db->size.y; ++y)
        {
            if (db->rowDamage[y].begin <= db->rowDamage[y].end)
            {
                for (x = db->rowDamage[y].begin; x <= db->rowDamage[y].end && x < db->size.x; ++x)
                {
                    TScreenCell *cell = &db->buffer[y * db->size.x + x];
                    dispbuf_validate_cell(db, cell);
                    db->flushBuffer[y * db->size.x + x] = *cell;
                }
            }
            db->rowDamage[y].begin = INT_MAX;
            db->rowDamage[y].end = INT_MIN;
        }
    }

    db->screenTouched = False;
    db->caretOrCursorChanged = False;
    db->caretSize = db->newCaretSize;
}
