/*------------------------------------------------------------*/
/* filename -       tdirlist.c                                */
/*                                                            */
/* function(s)                                                */
/*            TDirListBox member functions                    */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/collections.h>
#include <tvision/views.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

/* Text constants for directory tree display */
static const char *pathDir   = "\xC0\xC4\xC2";
static const char *firstDir  = "\xC0\xC2\xC4";
static const char *middleDir = " \xC3\xC4";
static const char *lastDir   = " \xC0\xC4";
static const char *drivesText = "Drives";

/* TDirListBox structure */
typedef struct TDirListBox {
    TListBox listbox;
    short cur;
    char dir[260]; /* MAXPATH */
} TDirListBox;

void tdirlistbox_init(TDirListBox *self, TRect bounds, TScrollBar *aScrollBar)
{
    tlistbox_init(&self->listbox, bounds, 1, aScrollBar);
    self->cur = 0;
    self->dir[0] = '\0';
}

void tdirlistbox_destroy(TDirListBox *self)
{
    if (self->listbox.items != NULL) {
        tcollection_destroy(self->listbox.items);
        free(self->listbox.items);
        self->listbox.items = NULL;
    }
    tlistbox_destroy(&self->listbox);
}

void tdirlistbox_get_text(TDirListBox *self, char *text, short item, short maxChars)
{
    if (self->listbox.items == NULL ||
        item >= self->listbox.items->count) {
        *text = '\0';
        return;
    }
    TDirEntry *e = (TDirEntry *)tcollection_at(self->listbox.items, item);
    strncpy(text, e->text_str ? e->text_str : "", (size_t)maxChars);
    text[maxChars] = '\0';
}

void tdirlistbox_select_item(TDirListBox *self, short item)
{
    if (self->listbox.items == NULL ||
        item >= self->listbox.items->count)
        return;
    TDirEntry *e = (TDirEntry *)tcollection_at(self->listbox.items, item);
    tv_message((TView *)self->listbox.listviewer.view.owner,
               evCommand, cmChangeDir, e);
}

Boolean tdirlistbox_is_selected(TDirListBox *self, short item)
{
    return (Boolean)(item == self->cur);
}

void tdirlistbox_new_directory(TDirListBox *self, TStringView str)
{
    if (str.str != NULL && str.len > 0) {
        size_t len = str.len;
        if (len >= sizeof(self->dir))
            len = sizeof(self->dir) - 1;
        memcpy(self->dir, str.str, len);
        self->dir[len] = '\0';
    }

    TDirCollection *dirs = (TDirCollection *)malloc(sizeof(TDirCollection));
    if (dirs == NULL) return;
    tdircollection_init(dirs, 5, 5);

    /* Add current dir and subdirs */
    DIR *d = opendir(self->dir);
    if (d != NULL) {
        struct dirent *entry;
        int idx = 0;
        while ((entry = readdir(d)) != NULL) {
            if (entry->d_name[0] == '.' && entry->d_name[1] == '\0')
                continue;

            char fullPath[520];
            snprintf(fullPath, sizeof(fullPath), "%s/%s", self->dir, entry->d_name);
            struct stat st;
            if (stat(fullPath, &st) == 0 && S_ISDIR(st.st_mode)) {
                TDirEntry *e = tdirentry_create(entry->d_name, fullPath);
                if (e != NULL)
                    tsortedcollection_insert(&dirs->sorted, e);
                idx++;
            }
        }
        closedir(d);
    }

    self->cur = 0;
    tlistbox_new_list(&self->listbox, (TCollection *)dirs);
    tlistviewer_focus_item(&self->listbox.listviewer, self->cur);

    (void)pathDir;
    (void)firstDir;
    (void)middleDir;
    (void)lastDir;
    (void)drivesText;
}

void tdirlistbox_handle_event(TDirListBox *self, TEvent *event)
{
    tlistviewer_handle_event(&self->listbox.listviewer, event);
}
