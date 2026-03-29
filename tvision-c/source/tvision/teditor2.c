/*------------------------------------------------------------*/
/* filename -       teditor2.c                                */
/*                                                            */
/* function(s)                                                */
/*            More TEditor functions (from teditor2.cpp)      */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/ttext.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Search failed sentinel */
enum { sfSearchFailed = 0xFFFFFFFFU };

/* Editor flags */
enum {
    efCaseSensitive   = 0x0001,
    efWholeWordsOnly  = 0x0002,
    efPromptOnReplace = 0x0004,
    efReplaceAll      = 0x0008,
    efDoReplace       = 0x0010,
    efBackupFiles     = 0x0100
};

/* Extern references from teditor1.c */
extern ushort teditor_editor_flags;
extern char teditor_find_str[];
extern char teditor_replace_str[];
extern ushort (*teditor_editor_dialog)(int, ...);

/* Word boundary helpers */
static int __attribute__((unused)) get_char_type(char ch)
{
    if (ch == '\t' || ch == ' ' || ch == '\0')
        return 0;
    if (ch == '\n' || ch == '\r')
        return 1;
    if (strchr("!\"#$%&'()*+,-./:;<=>?@[\\]^`{|}~", ch) != NULL)
        return 2;
    return 3;
}

static int is_word_char(int ch)
{
    return strchr(" !\"#$%&'()*+,-./:;<=>?@[\\]^`{|}~\0", ch) == NULL;
}

/* scan - case sensitive search */
uint teditor_scan(const char *block, uint size, const char *str)
{
    uint len = (uint)strlen(str);
    if (len == 0)
        return sfSearchFailed;
    for (uint i = 0; i + len <= size; i++) {
        uint k = 0;
        uint j = i;
        while (j < size && block[j] == str[k]) {
            j++;
            if (++k == len)
                return i;
        }
    }
    return sfSearchFailed;
}

/* iScan - case insensitive search */
uint teditor_iscan(const char *block, uint size, const char *str)
{
    uint len = (uint)strlen(str);
    if (len == 0)
        return sfSearchFailed;
    for (uint i = 0; i + len <= size; i++) {
        uint k = 0;
        uint j = i;
        while (j < size && toupper((unsigned char)block[j]) == toupper((unsigned char)str[k])) {
            j++;
            if (++k == len)
                return i;
        }
    }
    return sfSearchFailed;
}

/* Search for a string in the buffer */
Boolean teditor_search(TEditor *self, const char *findStr, ushort opts)
{
    uint pos = self->curPtr;
    uint i;
    do {
        uint bp = pos < self->curPtr ? pos : pos + self->gapLen;
        uint remaining = self->bufLen - pos;
        if ((opts & efCaseSensitive) != 0)
            i = teditor_scan(&self->buffer[bp], remaining, findStr);
        else
            i = teditor_iscan(&self->buffer[bp], remaining, findStr);

        if (i != sfSearchFailed) {
            i += pos;
            uint findLen = (uint)strlen(findStr);
            if ((opts & efWholeWordsOnly) == 0 ||
                !((i != 0 && is_word_char(self->buffer[i < self->curPtr ? i - 1 : i - 1 + self->gapLen])) ||
                  (i + findLen != self->bufLen &&
                   is_word_char(self->buffer[(i + findLen) < self->curPtr ? (i + findLen) : (i + findLen) + self->gapLen])))) {
                teditor_set_cur_ptr(self, i, 0);
                teditor_set_cur_ptr(self, i + findLen, 0x01); /* smExtend */
                teditor_scroll_to(self, self->curPos.x - self->view.size.x + 1,
                                  self->curPos.y - self->view.size.y / 2);
                return True;
            } else {
                pos = i + 1;
            }
        }
    } while (i != sfSearchFailed);
    return False;
}

/* doSearchReplace - perform find/replace operation */
void teditor_do_search_replace(TEditor *self)
{
    if (teditor_search(self, teditor_find_str, teditor_editor_flags) == False) {
        /* Search failed - no dialog in minimal C version */
    }
    /* Replace functionality is simplified in C version */
}

/* find - find text */
void teditor_find(TEditor *self)
{
    /* In full version, would show dialog. Simplified stub. */
    teditor_do_search_replace(self);
}

/* replace - find and replace text */
void teditor_replace(TEditor *self)
{
    /* In full version, would show dialog. Simplified stub. */
    teditor_do_search_replace(self);
}
