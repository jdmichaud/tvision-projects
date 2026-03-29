/*------------------------------------------------------------*/
/* filename -       tdircoll.c                                */
/*                                                            */
/* function(s)                                                */
/*            TDirCollection member functions                 */
/*            Directory utility functions                     */
/*------------------------------------------------------------*/

#include <tvision/collections.h>
#include <tvision/dialogs.h>
#include <tvision/ttypes.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>

/* driveValid - check if a drive letter is valid */
Boolean tv_drive_valid(char drive)
{
    /* On Unix, there are no drive letters; always return True for simplicity */
    (void)drive;
    return True;
}

/* isDir - check if path is a directory */
Boolean tv_is_dir(const char *str)
{
    struct stat st;
    if (stat(str, &st) == 0 && S_ISDIR(st.st_mode))
        return True;
    return False;
}

/* pathValid - check if a path is valid */
Boolean tv_path_valid(const char *path)
{
    if (path == NULL || *path == '\0')
        return False;
    return tv_is_dir(path);
}

/* validFileName - check if a filename is valid */
Boolean tv_valid_file_name(const char *fileName)
{
    static const char *illegalChars = "<>|\"\\" ;
    if (fileName == NULL || *fileName == '\0')
        return False;
    if (strpbrk(fileName, illegalChars) != NULL)
        return False;
    return True;
}

/* getCurDir - get current directory with drive letter prefix */
void tv_get_cur_dir(char *dir)
{
    if (getcwd(dir, 260) == NULL) {
        dir[0] = '/';
        dir[1] = '\0';
    }
    /* Ensure trailing separator */
    size_t len = strlen(dir);
    if (len > 0 && dir[len - 1] != '/') {
        dir[len] = '/';
        dir[len + 1] = '\0';
    }
}

/* isWild - check if filename contains wildcards */
Boolean tv_is_wild(const char *f)
{
    return (Boolean)(strpbrk(f, "?*") != NULL);
}

/* TDirCollection vtable functions */
static void tdircol_free_item(TCollection *self, void *item)
{
    (void)self;
    TDirEntry *e = (TDirEntry *)item;
    tdirentry_destroy(e);
    free(e);
}

static int tdircol_compare(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;
    const char *s1 = ((TDirEntry *)key1)->text_str;
    const char *s2 = ((TDirEntry *)key2)->text_str;
    return strcmp(s1, s2);
}

const TCollectionVTable tdircollection_vtable = {
    tdircol_free_item,
    NULL, /* keyOf */
    tdircol_compare
};

void tdircollection_init(TDirCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    tsortedcollection_init(&self->sorted, aLimit, aDelta);
    self->sorted.base.vtable = &tdircollection_vtable;
}

void tdircollection_destroy(TDirCollection *self)
{
    tsortedcollection_destroy(&self->sorted);
}

/* TDirEntry helpers */
TDirEntry *tdirentry_create(const char *text, const char *dir)
{
    TDirEntry *e = (TDirEntry *)malloc(sizeof(TDirEntry));
    if (e == NULL) return NULL;
    e->text_str = text ? strdup(text) : NULL;
    e->dir_str = dir ? strdup(dir) : NULL;
    return e;
}

void tdirentry_destroy(TDirEntry *e)
{
    if (e == NULL) return;
    free(e->text_str);
    free(e->dir_str);
    e->text_str = NULL;
    e->dir_str = NULL;
}
