#ifndef TVISION_TERMIO_H
#define TVISION_TERMIO_H

#include <tvision/ttypes.h>
#include <tvision/events.h>
#include <limits.h>

/* Parse result for terminal input */
typedef enum {
    ParseResult_Rejected = 0,
    ParseResult_Ignored  = 1,
    ParseResult_Accepted = 2
} ParseResult;

/* InputGetter interface */
typedef struct InputGetter {
    int (*get)(struct InputGetter *self);
    void (*unget)(struct InputGetter *self, int ch);
} InputGetter;

/* GetChBuf - buffered character reader for terminal input */
enum { GETCHBUF_MAX_SIZE = 31 };

typedef struct GetChBuf {
    InputGetter *in;
    uint size;
    int keys[GETCHBUF_MAX_SIZE];
} GetChBuf;

void getchbuf_init(GetChBuf *self, InputGetter *in);
int  getchbuf_get_unbuffered(GetChBuf *self);
int  getchbuf_get(GetChBuf *self, Boolean keepErr);
int  getchbuf_last(GetChBuf *self, uint i);
void getchbuf_unget(GetChBuf *self);
void getchbuf_reject(GetChBuf *self);
Boolean getchbuf_getNum(GetChBuf *self, uint *result);
Boolean getchbuf_getInt(GetChBuf *self, int *result);
Boolean getchbuf_readStr(GetChBuf *self, const char *str);

/* CSIData - parsed CSI escape sequence data */
enum { CSI_MAX_LENGTH = 6 };

typedef struct CSIData {
    uint length;
    uint values[CSI_MAX_LENGTH];
    char separators[CSI_MAX_LENGTH - 1];
    char terminator;
} CSIData;

Boolean csidata_read_from(CSIData *self, GetChBuf *buf);
uint    csidata_get_value(const CSIData *self, uint i, uint defaultVal);
char    csidata_get_separator(const CSIData *self, uint i);

/* Far2l state */
typedef struct Far2lState {
    Boolean enabled;
} Far2lState;

/* InputState - persistent state across parse calls */
typedef struct InputState {
    uchar buttons;
    Far2lState far2l;
    Boolean hasFullOsc52;
    Boolean bracketedPaste;
    Boolean gotDsrResponse;
    void (*putPaste)(TStringView);
} InputState;

/* Terminal I/O functions */
void termio_normalize_key(KeyDownEvent *keyDown);
ParseResult termio_parse_event(GetChBuf *buf, TEvent *ev, InputState *state);
ParseResult termio_parse_escape_seq(GetChBuf *buf, TEvent *ev, InputState *state);
char *termio_read_until_bel_or_st(GetChBuf *buf);

#endif /* TVISION_TERMIO_H */
