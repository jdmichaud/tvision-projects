/*-----------------------------------------------------------------------*/
/*   tvhc.c: Turbo Vision Help Compiler (C99)                           */
/*                                                                       */
/*   This is a structural translation of the C++ help compiler.          */
/*   Full functionality requires helpbase/fpstream support in the        */
/*   C99 library, which is not yet available.                            */
/*-----------------------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>

#include "tvhc.h"

/* Global variables */
static int           ofs_g;
static int           bufferSize_g = 0;
static char          textName_g[260];
static unsigned char *buffer_g = NULL;
static TCrossRefNode *xRefs_g;
static TRefTable     *refTable_g = NULL;
static char          line_g[MAXSTRSIZE] = "";
static int           lineInBuffer_g = 0;
static int           lineCount_g = 0;

#define HELPFILE_EXT ".h32"
#define TARGET "(32 bit)"

/* File Management */

TProtectedStream *tprotectedstream_init(TProtectedStream *self,
                                        const char *aFileName, const char *aMode)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    strncpy(self->fileName, aFileName, sizeof(self->fileName) - 1);
    strncpy(self->mode, aMode, sizeof(self->mode) - 1);
    self->fp = fopen(aFileName, aMode);
    return self;
}

void tprotectedstream_close(TProtectedStream *self)
{
    if (self->fp) {
        fclose(self->fp);
        self->fp = NULL;
    }
}

static void hc_error(const char *text)
{
    if (lineCount_g > 0)
        fprintf(stderr, "Error: %s(%d): %s\n", textName_g, lineCount_g, text);
    else
        fprintf(stderr, "Error: %s %s\n", textName_g, text);
    exit(1);
}

static void hc_warning(const char *text)
{
    if (lineCount_g > 0)
        fprintf(stderr, "Warning: %s(%d): %s\n", textName_g, lineCount_g, text);
    else
        fprintf(stderr, "Warning: %s %s\n", textName_g, text);
}

static int is_comment(const char *line)
{
    return line[0] == ';';
}

static char *hc_get_line(FILE *fp)
{
    if (feof(fp)) {
        strcpy(line_g, "\x1A");
        return line_g;
    }
    do {
        ++lineCount_g;
        if (!lineInBuffer_g) {
            if (!fgets(line_g, sizeof(line_g), fp)) {
                strcpy(line_g, "\x1A");
                return line_g;
            }
            /* Remove trailing newline/CR */
            size_t len = strlen(line_g);
            while (len > 0 && (line_g[len-1] == '\n' || line_g[len-1] == '\r'))
                line_g[--len] = '\0';
        }
        lineInBuffer_g = 0;
    } while (is_comment(line_g));
    return line_g;
}

static void hc_unget_line(const char *s)
{
    strncpy(line_g, s, sizeof(line_g) - 1);
    line_g[sizeof(line_g) - 1] = '\0';
    lineInBuffer_g = 1;
    --lineCount_g;
}

/* Reference table */

TRefTable *treftable_init(TRefTable *self, int aLimit, int aDelta)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tsortedcollection_init(&self->base, aLimit, aDelta); */
    (void)aLimit;
    (void)aDelta;
    return self;
}

TReference *treftable_get_reference(TRefTable *self, const char *topic)
{
    /* TODO: Search sorted collection for topic, create if not found */
    (void)self;
    (void)topic;
    return NULL;
}

/* Topic definitions */

TTopicDefinition *ttopicdefinition_init(const char *aTopic, unsigned int aValue)
{
    TTopicDefinition *td = (TTopicDefinition *)malloc(sizeof(TTopicDefinition));
    if (!td) return NULL;
    td->topic = (char *)malloc(strlen(aTopic) + 1);
    if (td->topic) strcpy(td->topic, aTopic);
    td->value = aValue;
    td->next = NULL;
    return td;
}

void ttopicdefinition_destroy(TTopicDefinition *self)
{
    if (!self) return;
    if (self->next) ttopicdefinition_destroy(self->next);
    free(self->topic);
    free(self);
}

/* Word extraction */

static void skip_white(const char *line, int *i)
{
    int len = (int)strlen(line);
    while (*i < len && (line[*i] == ' ' || line[*i] == '\t'))
        ++(*i);
}

static const char *get_word(const char *line, int *i)
{
    static char word[MAXSTRSIZE];
    int j;

    skip_white(line, i);
    j = *i;
    if (j >= (int)strlen(line)) {
        word[0] = '\0';
    } else {
        ++(*i);
        if (isalnum((unsigned char)line[j]) || line[j] == '_') {
            while (*i < (int)strlen(line) &&
                   (isalnum((unsigned char)line[*i]) || line[*i] == '_'))
                ++(*i);
        }
        int len = *i - j;
        if (len >= MAXSTRSIZE) len = MAXSTRSIZE - 1;
        strncpy(word, line + j, (size_t)len);
        word[len] = '\0';
    }
    return word;
}

int main(int argc, char **argv)
{
    char helpName[260];
    char symbName[260];

    printf("Help Compiler " TARGET "  Version 2.0  Copyright (c) 1994"
           " Borland International.\n");

    if (argc < 2) {
        printf("\n  Syntax  TVHC <Help text>[.txt] [<Help file>[" HELPFILE_EXT
               "] [<Symbol file>[.h]]\n\n"
               "     Help text   = Help file source\n"
               "     Help file   = Compiled help file\n"
               "     Symbol file = An include file containing all the screen names\n");
        return 1;
    }

    /* TODO: Full help compiler implementation requires THelpFile, fpstream,
       TParagraph, THelpTopic, TCrossRef etc. from the library.
       This is a structural stub showing the intended flow.
    */

    strncpy(textName_g, argv[1], sizeof(textName_g) - 1);
    printf("Processing: %s\n", textName_g);
    printf("tvhc: Help compilation not yet fully supported in C99 library.\n");

    /* Suppress unused warnings */
    (void)helpName;
    (void)symbName;
    (void)hc_error;
    (void)hc_warning;
    (void)hc_get_line;
    (void)hc_unget_line;
    (void)get_word;
    (void)ofs_g;
    (void)bufferSize_g;
    (void)buffer_g;
    (void)xRefs_g;
    (void)refTable_g;
    (void)commandChar;

    return 0;
}
