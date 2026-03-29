#ifndef TVISION_ANSIWRIT_H
#define TVISION_ANSIWRIT_H

#include <tvision/ttypes.h>
#include <tvision/colors.h>

/* Forward declarations */
typedef struct ConsoleCtl ConsoleCtl;
typedef struct DisplayAdapter DisplayAdapter;

/* Terminal quirk flags */
enum {
    qfBoldIsBright  = 0x0001,
    qfBlinkIsBright = 0x0002,
    qfNoItalic      = 0x0004,
    qfNoUnderline   = 0x0008
};

/* Terminal capability color levels */
typedef enum {
    TermCap_NoColor = 0,
    TermCap_Indexed8,
    TermCap_Indexed16,
    TermCap_Indexed256,
    TermCap_Direct,
    TermCapColorCount
} TermCapColors;

/* TermCap - terminal capabilities */
typedef struct TermCap {
    TermCapColors colors;
    ushort quirks;
} TermCap;

TermCap tv_termcap_get_display_capabilities(ConsoleCtl *con, DisplayAdapter *display);

/* TermAttr - terminal attribute with fg/bg colors and style */
typedef struct TermAttr {
    TermColor fg;
    TermColor bg;
    ushort style; /* TColorAttr::Style equivalent */
} TermAttr;

/* AnsiScreenWriter buffer */
typedef struct AnsiWriterBuffer {
    char *head;
    char *tail;
    size_t capacity;
} AnsiWriterBuffer;

void tv_ansi_buf_init(AnsiWriterBuffer *buf);
void tv_ansi_buf_destroy(AnsiWriterBuffer *buf);
void tv_ansi_buf_clear(AnsiWriterBuffer *buf);
void tv_ansi_buf_reserve(AnsiWriterBuffer *buf, size_t extra);
void tv_ansi_buf_push_sv(AnsiWriterBuffer *buf, TStringView s);
void tv_ansi_buf_push_ch(AnsiWriterBuffer *buf, char c);
char *tv_ansi_buf_data(AnsiWriterBuffer *buf);
size_t tv_ansi_buf_size(AnsiWriterBuffer *buf);

/* AnsiScreenWriter */
typedef struct AnsiScreenWriter {
    ConsoleCtl *con;
    TermCap termcap;
    AnsiWriterBuffer buf;
    TPoint caretPos;
    TermAttr lastAttr;
} AnsiScreenWriter;

void tv_ansi_writer_init(AnsiScreenWriter *w, ConsoleCtl *con, TermCap termcap);
void tv_ansi_writer_destroy(AnsiScreenWriter *w);
void tv_ansi_writer_reset(AnsiScreenWriter *w);
void tv_ansi_writer_clear_screen(AnsiScreenWriter *w);
void tv_ansi_writer_write_cell(AnsiScreenWriter *w, TPoint pos, TStringView text, TColorAttr attr, Boolean doubleWidth);
void tv_ansi_writer_set_caret_position(AnsiScreenWriter *w, TPoint pos);
void tv_ansi_writer_flush(AnsiScreenWriter *w);

/* Color conversion utilities */
uint8_t tv_bios_to_xterm16(uint8_t bios);
uint8_t tv_xterm256_to_xterm16(uint8_t idx);
uint8_t tv_rgb_to_xterm16(TColorRGB c);
uint8_t tv_rgb_to_xterm256(TColorRGB c);

/* Style flags (matching TColorAttr::Style) */
enum {
    slBold      = 0x001,
    slItalic    = 0x002,
    slUnderline = 0x004,
    slBlink     = 0x008,
    slReverse   = 0x010,
    slStrike    = 0x020
};

/* Color attribute helpers */
TColorDesired tv_get_fore(TColorAttr attr);
TColorDesired tv_get_back(TColorAttr attr);
ushort tv_get_style(TColorAttr attr);
uint8_t tv_colorattr_to_bios(TColorAttr attr);
Boolean tv_color_desired_is_bios(TColorDesired c);
Boolean tv_color_desired_is_xterm(TColorDesired c);
Boolean tv_color_desired_is_rgb(TColorDesired c);
uint8_t tv_color_desired_as_bios(TColorDesired c);
uint8_t tv_color_desired_as_xterm(TColorDesired c);
TColorRGB tv_color_desired_as_rgb(TColorDesired c);

#endif /* TVISION_ANSIWRIT_H */
