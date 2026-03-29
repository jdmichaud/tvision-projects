/*------------------------------------------------------------*/
/* filename -       tfillist.c                                */
/*                                                            */
/* function(s)                                                */
/*            TFileList member functions                      */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/collections.h>
#include <tvision/views.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>

/* Text constants */
static const char *tooManyFiles = "Too many files.";

/* TFileList - a sorted list box of files */
typedef struct TFileList {
    TListBox listbox;   /* extends TListBox (which extends TListViewer) */
    ushort shiftState;
    short searchPos;
} TFileList;

void tfilelist_init(TFileList *self, TRect bounds, TScrollBar *aScrollBar)
{
    tlistbox_init(&self->listbox, bounds, 2, aScrollBar);
    self->shiftState = 0;
    self->searchPos = -1;
    tview_show_cursor(&self->listbox.listviewer.view);
    tview_set_cursor(&self->listbox.listviewer.view, 1, 0);
}

void tfilelist_destroy(TFileList *self)
{
    if (self->listbox.items != NULL) {
        tcollection_destroy(self->listbox.items);
        free(self->listbox.items);
        self->listbox.items = NULL;
    }
    tlistbox_destroy(&self->listbox);
}

void tfilelist_get_text(TFileList *self, char *dest, short item, short maxChars)
{
    if (self->listbox.items == NULL || item >= self->listbox.items->count) {
        *dest = '\0';
        return;
    }
    TSearchRec *f = (TSearchRec *)tcollection_at(self->listbox.items, item);
    strncpy(dest, f->name, (size_t)maxChars);
    dest[maxChars] = '\0';
    if (f->attr & FA_DIREC) {
        size_t len = strlen(dest);
        if (len + 1 < (size_t)maxChars) {
            dest[len] = '/';
            dest[len + 1] = '\0';
        }
    }
}

void tfilelist_focus_item(TFileList *self, short item)
{
    tlistviewer_focus_item(&self->listbox.listviewer, item);
    if (self->listbox.items != NULL && item < self->listbox.items->count) {
        void *data = tcollection_at(self->listbox.items, item);
        tv_message((TView *)self->listbox.listviewer.view.owner,
                   evBroadcast, cmFileFocused, data);
    }
}

void tfilelist_select_item(TFileList *self, short item)
{
    if (self->listbox.items != NULL && item < self->listbox.items->count) {
        void *data = tcollection_at(self->listbox.items, item);
        tv_message((TView *)self->listbox.listviewer.view.owner,
                   evBroadcast, cmFileDoubleClicked, data);
    }
}

void tfilelist_read_directory(TFileList *self, TStringView dir, TStringView wildCard)
{
    char path[260];
    size_t n = 0;
    if (dir.str != NULL && dir.len > 0) {
        n = dir.len;
        if (n >= sizeof(path)) n = sizeof(path) - 1;
        memcpy(path, dir.str, n);
    }
    if (wildCard.str != NULL && wildCard.len > 0) {
        size_t wLen = wildCard.len;
        if (n + wLen >= sizeof(path)) wLen = sizeof(path) - 1 - n;
        memcpy(path + n, wildCard.str, wLen);
        n += wLen;
    }
    path[n] = '\0';

    /* Simple directory reading using POSIX */
    TFileCollection *fileList = (TFileCollection *)malloc(sizeof(TFileCollection));
    if (fileList == NULL) return;
    tfilecollection_init(fileList, 5, 5);

    /* For simplicity, just list the directory */
    char dirPath[260];
    strncpy(dirPath, path, sizeof(dirPath) - 1);
    dirPath[sizeof(dirPath) - 1] = '\0';

    /* Strip wildcard from path to get directory */
    char *lastSep = strrchr(dirPath, '/');
    if (lastSep == NULL) lastSep = strrchr(dirPath, '\\');
    if (lastSep != NULL)
        *(lastSep + 1) = '\0';
    else
        strcpy(dirPath, ".");

    DIR *d = opendir(dirPath);
    if (d != NULL) {
        struct dirent *entry;
        while ((entry = readdir(d)) != NULL) {
            if (entry->d_name[0] == '.' && entry->d_name[1] == '\0')
                continue;

            TSearchRec *rec = (TSearchRec *)malloc(sizeof(TSearchRec));
            if (rec == NULL) break;
            memset(rec, 0, sizeof(TSearchRec));
            strncpy(rec->name, entry->d_name, sizeof(rec->name) - 1);

            /* Check if directory */
            char fullPath[520];
            snprintf(fullPath, sizeof(fullPath), "%s/%s", dirPath, entry->d_name);
            struct stat st;
            if (stat(fullPath, &st) == 0) {
                rec->size = (long)st.st_size;
                rec->time = (long)st.st_mtime;
                if (S_ISDIR(st.st_mode))
                    rec->attr = FA_DIREC;
            }

            tsortedcollection_insert(&fileList->sorted, rec);
        }
        closedir(d);
    }

    tlistbox_new_list(&self->listbox, (TCollection *)fileList);

    (void)tooManyFiles;
}

void tfilelist_handle_event(TFileList *self, TEvent *event)
{
    tlistviewer_handle_event(&self->listbox.listviewer, event);
}
