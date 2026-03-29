/*------------------------------------------------------------*/
/* filename - ansiwrit.c                                      */
/*                                                            */
/* ANSI terminal writer - screen output via escape sequences  */
/*------------------------------------------------------------*/

#include <tvision/internal/ansiwrit.h>
#include <tvision/internal/conctl.h>
#include <tvision/internal/strings.h>
#include <stdlib.h>
#include <string.h>

#define CSI "\x1B["

/* ---- AnsiWriterBuffer ---- */

void tv_ansi_buf_init(AnsiWriterBuffer *buf)
{
    buf->head = NULL;
    buf->tail = NULL;
    buf->capacity = 0;
}

void tv_ansi_buf_destroy(AnsiWriterBuffer *buf)
{
    free(buf->head);
    buf->head = NULL;
    buf->tail = NULL;
    buf->capacity = 0;
}

void tv_ansi_buf_clear(AnsiWriterBuffer *buf)
{
    buf->tail = buf->head;
}

char *tv_ansi_buf_data(AnsiWriterBuffer *buf)
{
    return buf->head;
}

size_t tv_ansi_buf_size(AnsiWriterBuffer *buf)
{
    return (size_t)(buf->tail - buf->head);
}

void tv_ansi_buf_reserve(AnsiWriterBuffer *buf, size_t extra)
{
    size_t oldSize = tv_ansi_buf_size(buf);
    if (oldSize + extra > buf->capacity)
    {
        size_t newCap = buf->capacity * 2;
        if (newCap < 4096) newCap = 4096;
        if (newCap < buf->capacity + extra) newCap = buf->capacity + extra;
        buf->head = (char *)realloc(buf->head, newCap);
        if (!buf->head)
            abort();
        buf->tail = buf->head + oldSize;
        buf->capacity = newCap;
    }
}

void tv_ansi_buf_push_sv(AnsiWriterBuffer *buf, TStringView s)
{
    if (s.len > 0)
    {
        memcpy(buf->tail, s.str, s.len);
        buf->tail += s.len;
    }
}

void tv_ansi_buf_push_ch(AnsiWriterBuffer *buf, char c)
{
    *buf->tail++ = c;
}

/* ---- Helper: push literal string ---- */

static void buf_push_str(AnsiWriterBuffer *buf, const char *s)
{
    size_t len = strlen(s);
    memcpy(buf->tail, s, len);
    buf->tail += len;
}

/* ---- Helper: write CSI sequences ---- */

static void buf_write_csi1(AnsiWriterBuffer *buf, int a, char F)
{
    tv_ansi_buf_reserve(buf, 32);
    buf_push_str(buf, CSI);
    buf->tail = tv_fast_utoa((uint32_t)a, buf->tail);
    tv_ansi_buf_push_ch(buf, F);
}

static void buf_write_csi2(AnsiWriterBuffer *buf, int a, int b, char F)
{
    tv_ansi_buf_reserve(buf, 32);
    buf_push_str(buf, CSI);
    buf->tail = tv_fast_utoa((uint32_t)a, buf->tail);
    tv_ansi_buf_push_ch(buf, ';');
    buf->tail = tv_fast_utoa((uint32_t)b, buf->tail);
    tv_ansi_buf_push_ch(buf, F);
}

/* ---- Color conversion helpers ---- */

typedef struct {
    TermColor color;
    ushort extraStyle;
} ColorConvResult;

static ColorConvResult convert_no_color(TColorDesired color, const TermCap *termcap, Boolean isFg);
static ColorConvResult convert_indexed8(TColorDesired color, const TermCap *termcap, Boolean isFg);
static ColorConvResult convert_indexed16(TColorDesired color, const TermCap *termcap, Boolean isFg);
static ColorConvResult convert_indexed256(TColorDesired color, const TermCap *termcap, Boolean isFg);
static ColorConvResult convert_direct(TColorDesired color, const TermCap *termcap, Boolean isFg);

typedef ColorConvResult (*ColorConvertFn)(TColorDesired, const TermCap *, Boolean);

static const ColorConvertFn color_converters[TermCapColorCount] = {
    convert_no_color,
    convert_indexed8,
    convert_indexed16,
    convert_indexed256,
    convert_direct
};

static void convert_color(TColorDesired c, TermColor *resultColor,
                          ushort *resultStyle, const TermCap *termcap, Boolean isFg)
{
    ColorConvResult cnv = color_converters[termcap->colors](c, termcap, isFg);
    *resultColor = cnv.color;
    *resultStyle |= cnv.extraStyle;
}

/* ---- Attribute writing ---- */

static const char *boldOnOff[2]      = { "1", "22" };
static const char *italicOnOff[2]    = { "3", "23" };
static const char *underlineOnOff[2] = { "4", "24" };
static const char *blinkOnOff[2]     = { "5", "25" };
static const char *reverseOnOff[2]   = { "7", "27" };
static const char *strikeOnOff[2]    = { "9", "29" };

static void push_str(char **p, const char *s)
{
    size_t len = strlen(s);
    memcpy(*p, s, len);
    *p += len;
}

static void write_flag(char **p, TermAttr attr, TermAttr lastAttr,
                       ushort mask, const char * const OnOff[2])
{
    if ((attr.style & mask) != (lastAttr.style & mask))
    {
        push_str(p, (attr.style & mask) ? OnOff[0] : OnOff[1]);
        push_str(p, ";");
    }
}

static void split_sgr(char **p)
{
    if ((*p)[-1] == ';')
    {
        (*p)[-1] = 'm';
        push_str(p, CSI);
    }
}

static char *write_color(TermColor color, Boolean isFg, char *p)
{
    switch (color.type)
    {
        case TermColor_NoColor:
            break;
        case TermColor_Indexed:
        {
            uint8_t idx = color.bgr[0];
            if (idx >= 16)
            {
                split_sgr(&p);
                push_str(&p, isFg ? "38;5;" : "48;5;");
                p = tv_fast_btoa(idx, p);
                push_str(&p, ";");
                split_sgr(&p);
            }
            else
            {
                if (idx >= 8)
                    p = tv_fast_btoa(idx - 8 + (isFg ? 90 : 100), p);
                else
                    p = tv_fast_btoa(idx + (isFg ? 30 : 40), p);
                push_str(&p, ";");
            }
            break;
        }
        case TermColor_RGB:
        {
            int i;
            split_sgr(&p);
            push_str(&p, isFg ? "38;2;" : "48;2;");
            for (i = 2; i >= 0; --i)
            {
                p = tv_fast_btoa(color.bgr[i], p);
                push_str(&p, ";");
            }
            split_sgr(&p);
            break;
        }
        default:
            /* Default / no color */
            push_str(&p, isFg ? "39;" : "49;");
            break;
    }
    return p;
}

static Boolean termcolor_eq(TermColor a, TermColor b)
{
    return (a.bgr[0] == b.bgr[0] &&
            a.bgr[1] == b.bgr[1] &&
            a.bgr[2] == b.bgr[2] &&
            a.type == b.type) ? True : False;
}

static char *write_attributes(const TermAttr *attr, const TermAttr *lastAttr, char *p)
{
    push_str(&p, CSI);

    write_flag(&p, *attr, *lastAttr, slBold, boldOnOff);
    write_flag(&p, *attr, *lastAttr, slItalic, italicOnOff);
    write_flag(&p, *attr, *lastAttr, slUnderline, underlineOnOff);
    write_flag(&p, *attr, *lastAttr, slBlink, blinkOnOff);
    write_flag(&p, *attr, *lastAttr, slReverse, reverseOnOff);
    write_flag(&p, *attr, *lastAttr, slStrike, strikeOnOff);

    if (!termcolor_eq(attr->fg, lastAttr->fg))
        p = write_color(attr->fg, True, p);
    if (!termcolor_eq(attr->bg, lastAttr->bg))
        p = write_color(attr->bg, False, p);

    if (p[-1] == ';')
        p[-1] = 'm';
    else
        p -= strlen(CSI);
    return p;
}

static char *convert_attributes(TColorAttr c, TermAttr *lastAttr,
                                const TermCap *termcap, char *buf)
{
    TermAttr attr;
    memset(&attr, 0, sizeof(attr));
    attr.style = tv_get_style(c);

    convert_color(tv_get_fore(c), &attr.fg, &attr.style, termcap, True);
    convert_color(tv_get_back(c), &attr.bg, &attr.style, termcap, False);

    if (termcap->quirks & qfNoItalic)
        attr.style &= ~slItalic;
    if (termcap->quirks & qfNoUnderline)
        attr.style &= ~slUnderline;

    char *p = write_attributes(&attr, lastAttr, buf);
    *lastAttr = attr;
    return p;
}

/* ---- AnsiScreenWriter ---- */

void tv_ansi_writer_init(AnsiScreenWriter *w, ConsoleCtl *con, TermCap termcap)
{
    w->con = con;
    w->termcap = termcap;
    tv_ansi_buf_init(&w->buf);
    w->caretPos.x = -1;
    w->caretPos.y = -1;
    memset(&w->lastAttr, 0, sizeof(w->lastAttr));
}

void tv_ansi_writer_destroy(AnsiScreenWriter *w)
{
    tv_ansi_writer_reset(w);
    tv_ansi_writer_flush(w);
    tv_ansi_buf_destroy(&w->buf);
}

void tv_ansi_writer_reset(AnsiScreenWriter *w)
{
    tv_ansi_buf_reserve(&w->buf, 4);
    buf_push_str(&w->buf, CSI "0m");
    w->caretPos.x = -1;
    w->caretPos.y = -1;
    memset(&w->lastAttr, 0, sizeof(w->lastAttr));
}

void tv_ansi_writer_clear_screen(AnsiScreenWriter *w)
{
    tv_ansi_buf_reserve(&w->buf, 8);
    buf_push_str(&w->buf, CSI "0m" CSI "2J");
    memset(&w->lastAttr, 0, sizeof(w->lastAttr));
}

void tv_ansi_writer_write_cell(AnsiScreenWriter *w, TPoint pos, TStringView text,
                                TColorAttr attr, Boolean doubleWidth)
{
    tv_ansi_buf_reserve(&w->buf, 256);

    if (pos.y != w->caretPos.y)
        buf_write_csi2(&w->buf, pos.y + 1, pos.x + 1, 'H');
    else if (pos.x != w->caretPos.x)
        buf_write_csi1(&w->buf, pos.x + 1, 'G');

    w->buf.tail = convert_attributes(attr, &w->lastAttr, &w->termcap, w->buf.tail);
    tv_ansi_buf_push_sv(&w->buf, text);

    w->caretPos.x = pos.x + 1 + (doubleWidth ? 1 : 0);
    w->caretPos.y = pos.y;
}

void tv_ansi_writer_set_caret_position(AnsiScreenWriter *w, TPoint pos)
{
    tv_ansi_buf_reserve(&w->buf, 32);
    buf_write_csi2(&w->buf, pos.y + 1, pos.x + 1, 'H');
    w->caretPos = pos;
}

void tv_ansi_writer_flush(AnsiScreenWriter *w)
{
    tv_conctl_write(w->con, tv_ansi_buf_data(&w->buf), tv_ansi_buf_size(&w->buf));
    tv_ansi_buf_clear(&w->buf);
}

/* ---- TermCap capabilities detection ---- */

TermCap tv_termcap_get_display_capabilities(ConsoleCtl *con, DisplayAdapter *display)
{
    TermCap termcap;
    memset(&termcap, 0, sizeof(termcap));

    /* Check COLORTERM environment variable */
    const char *colorterm = getenv("COLORTERM");
    if (colorterm)
    {
        if (strcmp(colorterm, "truecolor") == 0 || strcmp(colorterm, "24bit") == 0)
        {
            termcap.colors = TermCap_Direct;
            return termcap;
        }
    }

    /* Fallback: guess from TERM */
    /* In the C99 version, we don't have a display adapter with getColorCount().
       We use environment heuristics instead. */
    const char *term = getenv("TERM");
    if (term)
    {
        if (strstr(term, "256color"))
            termcap.colors = TermCap_Indexed256;
        else if (strstr(term, "xterm") || strstr(term, "screen") || strstr(term, "tmux") || strstr(term, "rxvt"))
            termcap.colors = TermCap_Indexed16;
        else
        {
            termcap.colors = TermCap_Indexed8;
            termcap.quirks |= qfBoldIsBright;
        }
    }
    else
    {
        termcap.colors = TermCap_Indexed8;
        termcap.quirks |= qfBoldIsBright;
    }

#ifdef __linux__
    if (con && tv_conctl_is_linux_console(con))
        termcap.quirks |= qfBlinkIsBright | qfNoItalic | qfNoUnderline;
#else
    (void)con;
#endif
    (void)display;
    return termcap;
}

/* ---- Color conversion functions ---- */

static ColorConvResult convert_no_color(TColorDesired color, const TermCap *termcap, Boolean isFg)
{
    ColorConvResult cnv;
    memset(&cnv, 0, sizeof(cnv));
    cnv.color.type = TermColor_NoColor;
    (void)termcap;

    if (tv_color_desired_is_bios(color))
    {
        uint8_t bios = tv_color_desired_as_bios(color);
        if (isFg)
        {
            if (bios & 0x8)
                cnv.extraStyle |= slBold;
            else if (bios == 0x1)
                cnv.extraStyle |= slUnderline;
        }
        else if ((bios & 0x7) == 0x7)
            cnv.extraStyle |= slReverse;
    }
    return cnv;
}

static ColorConvResult convert_indexed16(TColorDesired color, const TermCap *termcap, Boolean isFg)
{
    (void)termcap;
    (void)isFg;

    if (tv_color_desired_is_bios(color))
    {
        uint8_t idx = tv_bios_to_xterm16(tv_color_desired_as_bios(color));
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_indexed(idx);
        return cnv;
    }
    else if (tv_color_desired_is_xterm(color))
    {
        uint8_t idx = tv_color_desired_as_xterm(color);
        if (idx >= 16)
            idx = tv_xterm256_to_xterm16(idx);
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_indexed(idx);
        return cnv;
    }
    else if (tv_color_desired_is_rgb(color))
    {
        uint8_t idx = tv_rgb_to_xterm16(tv_color_desired_as_rgb(color));
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_indexed(idx);
        return cnv;
    }
    {
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        /* default */
        return cnv;
    }
}

static ColorConvResult convert_indexed8(TColorDesired color, const TermCap *termcap, Boolean isFg)
{
    ColorConvResult cnv = convert_indexed16(color, termcap, isFg);
    if (cnv.color.type == TermColor_Indexed && cnv.color.bgr[0] >= 8)
    {
        cnv.color.bgr[0] -= 8;
        if (isFg)
        {
            if (termcap->quirks & qfBoldIsBright)
                cnv.extraStyle |= slBold;
        }
        else
        {
            if (termcap->quirks & qfBlinkIsBright)
                cnv.extraStyle |= slBlink;
        }
    }
    return cnv;
}

static ColorConvResult convert_indexed256(TColorDesired color, const TermCap *termcap, Boolean isFg)
{
    if (tv_color_desired_is_xterm(color))
    {
        uint8_t idx = tv_color_desired_as_xterm(color);
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_indexed(idx);
        return cnv;
    }
    else if (tv_color_desired_is_rgb(color))
    {
        uint8_t idx = tv_rgb_to_xterm256(tv_color_desired_as_rgb(color));
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_indexed(idx);
        return cnv;
    }
    return convert_indexed16(color, termcap, isFg);
}

static ColorConvResult convert_direct(TColorDesired color, const TermCap *termcap, Boolean isFg)
{
    if (tv_color_desired_is_rgb(color))
    {
        TColorRGB rgb = tv_color_desired_as_rgb(color);
        ColorConvResult cnv;
        memset(&cnv, 0, sizeof(cnv));
        cnv.color = tv_termcolor_rgb(rgb);
        return cnv;
    }
    return convert_indexed256(color, termcap, isFg);
}
