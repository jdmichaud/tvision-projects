/*------------------------------------------------------------------------*/
/* filename - drivers2.c                                                  */
/*                                                                        */
/* function(s)                                                            */
/*      ctrlToArrow -- map control keys to arrow keys                     */
/*      cstrlen     -- calculate length of a control string               */
/*      getAltChar  -- get the char for an Alt+letter key code            */
/*      getAltCode  -- get the key code for Alt+letter                    */
/*------------------------------------------------------------------------*/

#include <tvision/tv.h>
#include <ctype.h>
#include <string.h>

/*------------------------------------------------------------------------*/
/*  tv_ctrl_to_arrow                                                      */
/*------------------------------------------------------------------------*/

ushort tv_ctrl_to_arrow(ushort keyCode)
{
    static const uchar ctrlCodes[] = {
        kbCtrlS, kbCtrlD, kbCtrlE, kbCtrlX, kbCtrlA,
        kbCtrlF, kbCtrlG, kbCtrlV, kbCtrlR, kbCtrlC, kbCtrlH
    };

    static const ushort arrowCodes[] = {
        kbLeft, kbRight, kbUp, kbDown, kbHome,
        kbEnd,  kbDel,   kbIns,kbPgUp, kbPgDn, kbBack
    };

    size_t i;
    for (i = 0; i < sizeof(ctrlCodes); i++)
        if ((keyCode & 0x00ff) == ctrlCodes[i])
            return arrowCodes[i];
    return keyCode;
}

/*------------------------------------------------------------------------*/
/*  tv_cstrlen                                                            */
/*------------------------------------------------------------------------*/

int tv_cstrlen(TStringView text)
{
    size_t i = 0;
    int width = 0;
    while (i < text.len) {
        if (text.str[i] != '~')
            width++;
        i++;
    }
    return width;
}

/*------------------------------------------------------------------------*/
/*  tv_strwidth                                                           */
/*------------------------------------------------------------------------*/

int tv_strwidth(TStringView text)
{
    /* Simple single-byte: width = length */
    return (int)text.len;
}

/*------------------------------------------------------------------------*/
/*  tv_get_alt_char / tv_get_alt_code                                     */
/*------------------------------------------------------------------------*/

/* Map of Alt+letter scan codes to characters */
static const struct { ushort code; char ch; } altMap[] = {
    { kbAltQ, 'Q' }, { kbAltW, 'W' }, { kbAltE, 'E' }, { kbAltR, 'R' },
    { kbAltT, 'T' }, { kbAltY, 'Y' }, { kbAltU, 'U' }, { kbAltI, 'I' },
    { kbAltO, 'O' }, { kbAltP, 'P' }, { kbAltA, 'A' }, { kbAltS, 'S' },
    { kbAltD, 'D' }, { kbAltF, 'F' }, { kbAltG, 'G' }, { kbAltH, 'H' },
    { kbAltJ, 'J' }, { kbAltK, 'K' }, { kbAltL, 'L' }, { kbAltZ, 'Z' },
    { kbAltX, 'X' }, { kbAltC, 'C' }, { kbAltV, 'V' }, { kbAltB, 'B' },
    { kbAltN, 'N' }, { kbAltM, 'M' },
    { kbAlt1, '1' }, { kbAlt2, '2' }, { kbAlt3, '3' }, { kbAlt4, '4' },
    { kbAlt5, '5' }, { kbAlt6, '6' }, { kbAlt7, '7' }, { kbAlt8, '8' },
    { kbAlt9, '9' }, { kbAlt0, '0' },
    { 0, 0 }
};

char tv_get_alt_char(ushort keyCode)
{
    int i;
    for (i = 0; altMap[i].code != 0; i++)
        if (altMap[i].code == keyCode)
            return altMap[i].ch;
    return '\0';
}

ushort tv_get_alt_code(char c)
{
    int i;
    char uc = (char)toupper((unsigned char)c);
    for (i = 0; altMap[i].code != 0; i++)
        if (altMap[i].ch == uc)
            return altMap[i].code;
    return 0;
}

/*------------------------------------------------------------------------*/
/*  tv_hot_key - extract hot key character from ~X~ text                  */
/*------------------------------------------------------------------------*/

char tv_hot_key(TStringView s)
{
    const char *p = (const char *)memchr(s.str, '~', s.len);
    if (p != NULL) {
        p++; /* skip '~' */
        if (p < s.str + s.len)
            return (char)toupper((unsigned char)*p);
    }
    return '\0';
}

/*------------------------------------------------------------------------*/
/*  tv_low_memory                                                         */
/*------------------------------------------------------------------------*/

Boolean tv_low_memory(void)
{
    return False;
}

/*------------------------------------------------------------------------*/
/*  tv_strnzcpy / tv_strnzcat                                            */
/*------------------------------------------------------------------------*/

size_t tv_strnzcpy(char *dst, TStringView src, size_t dstSize)
{
    if (dstSize == 0)
        return 0;
    size_t n = src.len < dstSize - 1 ? src.len : dstSize - 1;
    memcpy(dst, src.str, n);
    dst[n] = '\0';
    return n;
}

size_t tv_strnzcat(char *dst, TStringView src, size_t dstSize)
{
    size_t dstLen = strlen(dst);
    if (dstLen >= dstSize)
        return 0;
    size_t remaining = dstSize - dstLen - 1;
    size_t n = src.len < remaining ? src.len : remaining;
    memcpy(dst + dstLen, src.str, n);
    dst[dstLen + n] = '\0';
    return n;
}
