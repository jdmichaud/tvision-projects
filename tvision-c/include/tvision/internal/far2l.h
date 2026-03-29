#ifndef TVISION_FAR2L_H
#define TVISION_FAR2L_H

#include <tvision/ttypes.h>
#include <tvision/internal/termio.h>

ParseResult tv_parse_far2l_input(GetChBuf *buf, TEvent *ev, InputState *state);
ParseResult tv_parse_far2l_answer(GetChBuf *buf, TEvent *ev, InputState *state);

#endif /* TVISION_FAR2L_H */
