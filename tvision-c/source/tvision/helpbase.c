/*------------------------------------------------------------*/
/* filename -       helpbase.c                                */
/*                                                            */
/* function(s)                                                */
/*            THelpTopic member functions                     */
/*            THelpIndex member functions                     */
/*            THelpFile member functions                      */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/*
 * The help base system in the C++ version uses streaming and
 * complex data structures (paragraphs, cross-references, etc.)
 * This C99 version provides stub implementations for the core
 * help data structures.
 */

/* THelpTopic paragraph */
typedef struct TParagraph {
    struct TParagraph *next;
    Boolean wrap;
    ushort size;
    char *text;
} TParagraph;

/* Cross reference record */
typedef struct TCrossRef {
    short ref;
    short offset;
    uchar length;
} TCrossRef;

/* THelpTopic - a help topic with paragraphs and cross-references */
typedef struct THelpTopicBase {
    TParagraph *paragraphs;
    int numRefs;
    TCrossRef *crossRefs;
    int width;
    int lastOffset;
    int lastLine;
    TParagraph *lastParagraph;
} THelpTopicBase;

void thelptopicbase_init(THelpTopicBase *self)
{
    self->paragraphs = NULL;
    self->numRefs = 0;
    self->crossRefs = NULL;
    self->width = 0;
    self->lastOffset = 0;
    self->lastLine = INT_MAX;
    self->lastParagraph = NULL;
}

void thelptopicbase_destroy(THelpTopicBase *self)
{
    TParagraph *p = self->paragraphs;
    while (p != NULL) {
        TParagraph *next = p->next;
        free(p->text);
        free(p);
        p = next;
    }
    free(self->crossRefs);
    self->paragraphs = NULL;
    self->crossRefs = NULL;
    self->numRefs = 0;
}

void thelptopicbase_add_paragraph(THelpTopicBase *self, const char *text,
                                   ushort size, Boolean wrap)
{
    TParagraph *para = (TParagraph *)malloc(sizeof(TParagraph));
    if (para == NULL) return;

    para->next = NULL;
    para->wrap = wrap;
    para->size = size;
    para->text = (char *)malloc(size + 1);
    if (para->text) {
        memcpy(para->text, text, size);
        para->text[size] = '\0';
    }

    /* Append to end of list */
    if (self->paragraphs == NULL) {
        self->paragraphs = para;
    } else {
        TParagraph *last = self->paragraphs;
        while (last->next != NULL)
            last = last->next;
        last->next = para;
    }
}

void thelptopicbase_set_width(THelpTopicBase *self, int aWidth)
{
    self->width = aWidth;
    self->lastLine = INT_MAX;
}

int thelptopicbase_num_lines(THelpTopicBase *self)
{
    int count = 0;
    TParagraph *p = self->paragraphs;
    while (p != NULL) {
        if (p->wrap && self->width > 0) {
            int lineLen = 0;
            for (ushort i = 0; i < p->size; i++) {
                if (p->text[i] == '\n') {
                    count++;
                    lineLen = 0;
                } else {
                    lineLen++;
                    if (lineLen >= self->width) {
                        count++;
                        lineLen = 0;
                    }
                }
            }
            count++; /* Last line of paragraph */
        } else {
            count++;
        }
        p = p->next;
    }
    return count > 0 ? count : 1;
}

int thelptopicbase_longest_line_width(THelpTopicBase *self)
{
    int maxWidth = 0;
    TParagraph *p = self->paragraphs;
    while (p != NULL) {
        int lineLen = 0;
        for (ushort i = 0; i < p->size; i++) {
            if (p->text[i] == '\n') {
                if (lineLen > maxWidth)
                    maxWidth = lineLen;
                lineLen = 0;
            } else {
                lineLen++;
            }
        }
        if (lineLen > maxWidth)
            maxWidth = lineLen;
        p = p->next;
    }
    return maxWidth;
}

/* THelpIndex - stub */
typedef struct THelpIndex {
    long *positions;
    int count;
} THelpIndex;

void thelpindex_init(THelpIndex *self)
{
    self->positions = NULL;
    self->count = 0;
}

void thelpindex_destroy(THelpIndex *self)
{
    free(self->positions);
    self->positions = NULL;
    self->count = 0;
}
