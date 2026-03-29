/*---------------------------------------------------------*/
/*   tvdir.c: Directory viewer example (C99)                */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>

#include <tvision/tv.h>

enum {
    cmDirTree       = 100,
    cmAbout_tvdir   = 101,
    cmNewDirFocused = 102
};

#define DIR_SEP "/"

/* ------------------------------------------------------------------ */
/*  TDirOutline - extends TOutlineViewer for directory browsing        */
/* ------------------------------------------------------------------ */

typedef struct TDirOutline {
    TOutlineViewer ov;
} TDirOutline;

/* Forward declarations */
static void tdiroutline_get_current_path(TDirOutline *self, char *buffer, short bufferSize);

/* isParent visitor: checks if 'arg' (a TNode*) is a child of 'cur' */
static Boolean is_parent_visitor(TOutlineViewer *ov, TNode *cur, int level,
                                 int position, long lines, ushort flags, void *arg)
{
    (void)ov; (void)level; (void)position; (void)lines; (void)flags;
    TNode *parentSearch = (TNode *)arg;
    TNode *temp = cur->childList;
    while (temp != NULL) {
        if (temp == parentSearch)
            return True;
        temp = temp->next;
    }
    return False;
}

static TNode *tdiroutline_get_parent(TDirOutline *self, TNode *child)
{
    return toutlineviewer_first_that(&self->ov, is_parent_visitor, child);
}

static void tdiroutline_get_current_path(TDirOutline *self, char *buffer, short bufferSize)
{
    char temp1[256], temp2[256];
    TNode *current = toutlineviewer_get_node(&self->ov, self->ov.foc);
    TNode *root = self->ov.root;

    temp1[0] = '\0';
    temp1[sizeof(temp1) - 1] = '\0';
    temp2[sizeof(temp2) - 1] = '\0';
    buffer[bufferSize - 1] = '\0';

    while (current != NULL && current != root) {
        strncpy(temp2, temp1, sizeof(temp2) - 1);
        strncpy(temp1, current->text, sizeof(temp1) - 1);
        strncat(temp1, DIR_SEP, sizeof(temp1) - 1 - strlen(temp1));
        strncat(temp1, temp2, sizeof(temp1) - 1 - strlen(temp1));
        current = tdiroutline_get_parent(self, current);
    }

    strncpy(buffer, root ? root->text : ".", (size_t)(bufferSize - 1));
    if (buffer[0] != '\0') {
        char last = buffer[strlen(buffer) - 1];
        if (last != '/' && last != '\\')
            strncat(buffer, DIR_SEP, (size_t)(bufferSize - 1) - strlen(buffer));
    }
    strncat(buffer, temp1, (size_t)(bufferSize - 1) - strlen(buffer));
}

/* Custom handleEvent wrapper that detects focus changes and sends
 * cmNewDirFocused to the owner (TDirWindow). */
static void tdiroutline_handle_event_wrapper(TView *self, TEvent *e)
{
    TDirOutline *dol = (TDirOutline *)self;
    int old_foc = dol->ov.foc;
    toutlineviewer_handle_event(&dol->ov, e);
    if (dol->ov.foc != old_foc) {
        /* Focus changed - notify owner */
        tv_message(self->owner, evCommand, cmNewDirFocused, NULL);
    }
}

static TDirOutline *tdiroutline_init(TDirOutline *self, TRect bounds,
                                      TScrollBar *hsb, TScrollBar *vsb,
                                      TNode *root)
{
    if (!self) return NULL;
    toutlineviewer_init(&self->ov, bounds, hsb, vsb, root);
    /* Install custom vtable that sends cmNewDirFocused on focus change.
     * Copy the existing outline vtable, then override handleEvent. */
    {
        static TViewVTable custom_vt;
        const TViewVTable *orig = (const TViewVTable *)self->ov.scroller.view.base.vtable;
        memcpy(&custom_vt, orig, sizeof(TViewVTable));
        custom_vt.handleEvent = tdiroutline_handle_event_wrapper;
        self->ov.scroller.view.base.vtable = (const TObjectVTable *)&custom_vt;
    }
    return self;
}

/* ------------------------------------------------------------------ */
/*  QuickMessage: "Please Wait" popup shown during directory scanning   */
/* ------------------------------------------------------------------ */

typedef struct QuickMessage {
    TWindow base;
    TStaticText *currentDirText;
} QuickMessage;

static QuickMessage *quickmessage_create(const char *drive)
{
    QuickMessage *qm = (QuickMessage *)calloc(1, sizeof(QuickMessage));
    if (!qm) return NULL;

    twindow_init(&qm->base, tv_rect(15, 8, 65, 19), "Please Wait...", 0);
    qm->base.flags = 0; /* no move, close, grow, zoom */
    qm->base.group.view.options |= ofCenterX | ofCenterY;
    twindow_set_palette(&qm->base, wpGrayWindow);

    char temp[64];
    snprintf(temp, sizeof(temp), "Scanning '%s'", drive);
    TStaticText *label = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(label, tv_rect(2, 2, 48, 3), temp);
    tgroup_insert(&qm->base.group, (TView *)label);

    qm->currentDirText = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(qm->currentDirText, tv_rect(2, 4, 48, 9), "");
    tgroup_insert(&qm->base.group, (TView *)qm->currentDirText);

    return qm;
}

static void quickmessage_set_current_dir(QuickMessage *qm, const char *newDir)
{
    if (!qm || !qm->currentDirText) return;
    /* Free old text, allocate new copy — tstatictext_destroy frees text */
    free((void *)qm->currentDirText->text);
    qm->currentDirText->text = tv_new_str(newDir);
    tview_draw_view((TView *)qm->currentDirText);
    tscreen_flush_screen();
}

/* ------------------------------------------------------------------ */
/*  Directory scanning using POSIX opendir/readdir/stat                */
/* ------------------------------------------------------------------ */

static TNode *get_dir_list(const char *path, QuickMessage *qm)
{
    DIR *d;
    struct dirent *entry;
    TNode *dirList = NULL;
    TNode *current = NULL;

    d = opendir(path);
    if (!d) return NULL;

    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') continue; /* skip . and .. and hidden */

        /* Build full path */
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);

        struct stat st;
        if (lstat(fullpath, &st) != 0) continue;
        if (S_ISLNK(st.st_mode)) continue; /* don't follow symlinks */

        if (S_ISDIR(st.st_mode)) {
            if (qm) quickmessage_set_current_dir(qm, fullpath);
            TNode *children = get_dir_list(fullpath, qm);
            TNode *temp = tnode_create(entry->d_name, children, NULL, False);
            if (current) {
                current->next = temp;
                current = current->next;
            } else {
                current = dirList = temp;
            }
        }
    }
    closedir(d);
    return dirList;
}

/* ------------------------------------------------------------------ */
/*  TFilePane - scrollable file list                                   */
/* ------------------------------------------------------------------ */

typedef struct TFilePane {
    TScroller base;
    char **files;
    short fileCount;
} TFilePane;

/* Forward declarations */
static void tfilepane_draw(TFilePane *self);
static void tfilepane_new_dir(TFilePane *self, const char *path);
static void tfilepane_delete_files(TFilePane *self);

static void tfilepane_draw_impl(TView *self) { tfilepane_draw((TFilePane *)self); }

static void tfilepane_destroy_impl(TObject *self) {
    tfilepane_delete_files((TFilePane *)self);
    tscroller_destroy(&((TFilePane *)self)->base);
}

static TFilePane *tfilepane_init(TFilePane *self, TRect bounds,
                                  TScrollBar *hsb, TScrollBar *vsb)
{
    if (!self) return NULL;
    tscroller_init(&self->base, bounds, hsb, vsb);
    self->files = NULL;
    self->fileCount = 0;

    /* Copy the existing scroller vtable, override what we need */
    {
        const TViewVTable *orig = (const TViewVTable *)self->base.view.base.vtable;
        static TViewVTable fp_vt;
        memcpy(&fp_vt, orig, sizeof(TViewVTable));
        fp_vt.base.destroy = tfilepane_destroy_impl;
        fp_vt.draw = tfilepane_draw_impl;
        self->base.view.base.vtable = (const TObjectVTable *)&fp_vt;
    }
    return self;
}

static void tfilepane_draw(TFilePane *self)
{
    TDrawBuffer dBuf;
    tdrawbuffer_init(&dBuf);
    short i;
    TColorAttr color = tview_map_color(&self->base.view, 1);

    for (i = 0; i < self->base.view.size.y; i++) {
        tdrawbuffer_move_char(&dBuf, 0, ' ', color, (ushort)self->base.view.size.x);
        if (self->fileCount == 0 && i == 0)
            tdrawbuffer_move_str(&dBuf, 2, tv_sv("<no files>"), color, (ushort)0xFFFF, 0);
        if ((i + self->base.delta.y) < self->fileCount)
            tdrawbuffer_move_str(&dBuf, 2,
                                 tv_sv(self->files[i + self->base.delta.y]),
                                 color, (ushort)self->base.view.size.x,
                                 (ushort)self->base.delta.x);
        tview_write_line(&self->base.view, 0, i, (short)self->base.view.size.x, 1, dBuf.data);
    }
    tdrawbuffer_destroy(&dBuf);
}

static void tfilepane_delete_files(TFilePane *self)
{
    short i;
    for (i = 0; i < self->fileCount; i++)
        free(self->files[i]);
    free(self->files);
    self->files = NULL;
    self->fileCount = 0;
}

static char *format_file_row(const char *name, const struct stat *st)
{
    /* Match C++ formatFileRow layout:
     * <name truncated/padded to 18 columns>  <8-char size> <MM-DD-YY>  <HH:MM>  <rwx>
     */
    char suffix[80];
    struct tm *tm = localtime(&st->st_mtime);
    int mon = 0, day = 0, yr = 0, hr = 0, mn = 0;
    if (tm) {
        mon = tm->tm_mon + 1;
        day = tm->tm_mday;
        yr = (tm->tm_year + 1900) % 100;
        hr = tm->tm_hour;
        mn = tm->tm_min;
    }

    snprintf(suffix, sizeof(suffix), "  %8ld %2d-%02d-%02d  %2d:%02d  %c%c%c",
             (long)st->st_size,
             mon, day, yr, hr, mn,
             (st->st_mode & S_IRUSR) ? 'r' : '\xFA',
             (st->st_mode & S_IWUSR) ? 'w' : '\xFA',
             (st->st_mode & S_IXUSR) ? 'x' : '\xFA');

    /* Truncate name to 18 columns using TText::scroll, pad to 18 */
    TStringView sv = tv_sv(name);
    size_t nameLen = 0, nameWidth = 0;
    ttext_scroll_ex(sv, 18, False, &nameLen, &nameWidth);
    size_t namePad = 18 - nameWidth;
    size_t suffixLen = strlen(suffix) + 1;

    char *row = (char *)malloc(nameLen + namePad + suffixLen);
    if (row) {
        memcpy(row, name, nameLen);
        memset(row + nameLen, ' ', namePad);
        memcpy(row + nameLen + namePad, suffix, suffixLen);
    }
    return row;
}

static void tfilepane_new_dir(TFilePane *self, const char *path)
{
    DIR *d;
    struct dirent *entry;
    struct stat st;
    char fullpath[1024];
    short i;

    tfilepane_delete_files(self);

    d = opendir(path);
    if (!d) {
        tscroller_set_limit(&self->base, 1, 1);
        tview_draw_view(&self->base.view);
        return;
    }

    /* First pass: count files */
    while ((entry = readdir(d)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);
        if (lstat(fullpath, &st) != 0) continue;
        if (S_ISLNK(st.st_mode) || !S_ISDIR(st.st_mode))
            self->fileCount++;
    }
    closedir(d);

    if (self->fileCount == 0) {
        tscroller_set_limit(&self->base, 1, 1);
        tview_draw_view(&self->base.view);
        return;
    }

    self->files = (char **)calloc((size_t)self->fileCount, sizeof(char *));
    if (!self->files) {
        self->fileCount = 0;
        tscroller_set_limit(&self->base, 1, 1);
        tview_draw_view(&self->base.view);
        return;
    }

    /* Second pass: collect files */
    d = opendir(path);
    if (!d) {
        self->fileCount = 0;
        tscroller_set_limit(&self->base, 1, 1);
        tview_draw_view(&self->base.view);
        return;
    }

    i = 0;
    while ((entry = readdir(d)) != NULL && i < self->fileCount) {
        if (entry->d_name[0] == '.') continue;
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);
        if (lstat(fullpath, &st) != 0) continue;
        if (S_ISLNK(st.st_mode) || !S_ISDIR(st.st_mode))
            self->files[i++] = format_file_row(entry->d_name, &st);
    }
    closedir(d);
    self->fileCount = i; /* adjust in case of race */

    if (self->fileCount == 0)
        tscroller_set_limit(&self->base, 1, 1);
    else
        tscroller_set_limit(&self->base,
                            tv_strwidth(tv_sv(self->files[0])) + 2,
                            self->fileCount);
    tview_draw_view(&self->base.view);
}

/* ------------------------------------------------------------------ */
/*  TDirWindow                                                         */
/* ------------------------------------------------------------------ */

typedef struct TDirWindow {
    TWindow base;
    char *drive;
    TNode *dirTree;
    TDirOutline *ol;
    TFilePane *fp;
} TDirWindow;

/* Forward declarations */
static void tdirwindow_handle_event(TDirWindow *self, TEvent *event);

static void tdirwindow_handle_event_impl(TView *self, TEvent *e)
{
    tdirwindow_handle_event((TDirWindow *)self, e);
}

static void tdirwindow_destroy_impl(TObject *self)
{
    TDirWindow *dw = (TDirWindow *)self;
    free(dw->drive);
    dw->drive = NULL;
    /* ol owns the dirTree via its TOutlineViewer, which destroys it */
    twindow_destroy(&dw->base);
}

static void tdirwindow_size_limits_impl(TView *self, TPoint *minP, TPoint *maxP)
{
    twindow_size_limits((TWindow *)self, minP, maxP);
    minP->x = 40;
    minP->y = 10;
}

static TGroupVTable tdirwindow_vtable;
static Boolean tdirwindow_vtable_inited = False;

static void tdirwindow_init_vtable(TWindow *win)
{
    if (!tdirwindow_vtable_inited) {
        const TGroupVTable *orig = (const TGroupVTable *)win->group.view.base.vtable;
        memcpy(&tdirwindow_vtable, orig, sizeof(TGroupVTable));
        tdirwindow_vtable.base.base.destroy = tdirwindow_destroy_impl;
        tdirwindow_vtable.base.handleEvent = tdirwindow_handle_event_impl;
        tdirwindow_vtable.base.sizeLimits = tdirwindow_size_limits_impl;
        tdirwindow_vtable_inited = True;
    }
    win->group.view.base.vtable = (const TObjectVTable *)&tdirwindow_vtable;
}

static TDirWindow *tdirwindow_init(TDirWindow *self, const char *driveInit)
{
    if (!self) return NULL;

    TRect wr = tv_rect(1, 1, 76, 21);
    twindow_init(&self->base, wr, driveInit, 0);
    tdirwindow_init_vtable(&self->base);

    self->drive = tv_new_str(driveInit);

    /* ---- Right pane: file list with scrollbars ---- */
    TScrollBar *fp_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(fp_vsb, tv_rect(74, 1, 75, 15));

    TScrollBar *fp_hsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(fp_hsb, tv_rect(22, 15, 73, 16));

    self->fp = (TFilePane *)calloc(1, sizeof(TFilePane));
    tfilepane_init(self->fp, tv_rect(21, 1, 74, 15), fp_hsb, fp_vsb);
    self->fp->base.view.options |= ofFramed;
    self->fp->base.view.growMode = gfGrowHiY | gfGrowHiX | gfFixed;

    tgroup_insert(&self->base.group, (TView *)fp_hsb);
    tgroup_insert(&self->base.group, (TView *)fp_vsb);
    tgroup_insert(&self->base.group, (TView *)self->fp);

    /* ---- Left pane: directory outline with scrollbars ---- */
    TScrollBar *ol_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(ol_vsb, tv_rect(20, 1, 21, 19));

    TScrollBar *ol_hsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(ol_hsb, tv_rect(2, 19, 19, 20));

    /* Show "Please Wait" popup during scan, matching C++ QuickMessage */
    QuickMessage *qm = NULL;
    if (tprogram_desktop != NULL) {
        qm = quickmessage_create(driveInit);
        if (qm)
            tgroup_insert(&tprogram_desktop->group, (TView *)qm);
    }

    /* Scan directory tree */
    self->dirTree = tnode_create(driveInit, get_dir_list(driveInit, qm), NULL, True);

    /* Remove and destroy the popup */
    if (qm) {
        if (tprogram_desktop != NULL)
            tgroup_remove(&tprogram_desktop->group, (TView *)qm);
        twindow_destroy(&qm->base);
        free(qm);
    }

    self->ol = (TDirOutline *)calloc(1, sizeof(TDirOutline));
    tdiroutline_init(self->ol, tv_rect(1, 1, 20, 19), ol_hsb, ol_vsb, self->dirTree);
    self->ol->ov.scroller.view.options |= ofFramed;
    self->ol->ov.scroller.view.growMode = gfGrowHiY | gfFixed;
    ol_vsb->view.growMode = gfGrowHiY;
    ol_hsb->view.growMode = gfGrowHiY | gfGrowLoY;

    tgroup_insert(&self->base.group, (TView *)ol_hsb);
    tgroup_insert(&self->base.group, (TView *)ol_vsb);
    tgroup_insert(&self->base.group, (TView *)self->ol);

    /* Populate file pane with root directory contents */
    char path[256];
    tdiroutline_get_current_path(self->ol, path, (short)sizeof(path));
    tfilepane_new_dir(self->fp, path);

    return self;
}

static void tdirwindow_handle_event(TDirWindow *self, TEvent *event)
{
    if (event->what == evCommand &&
        event->message.command == cmNewDirFocused) {
        char buffer[256];
        tdiroutline_get_current_path(self->ol, buffer, (short)sizeof(buffer));
        tfilepane_new_dir(self->fp, buffer);
        /* Update window title */
        free((void *)self->base.title);
        self->base.title = tv_new_str(buffer);
        event->what = evNothing;
        if (self->base.frame)
            tview_draw_view((TView *)self->base.frame);
        return;
    }
    twindow_handle_event(&self->base, event);
}

/* ------------------------------------------------------------------ */
/*  TDirApp: the directory viewer application                          */
/* ------------------------------------------------------------------ */

typedef struct TDirApp {
    TApplication base;
    char *drive;
} TDirApp;

static void tdirapp_about_box(void)
{
    TDialog *aboutBox = (TDialog *)calloc(1, sizeof(TDialog));
    if (!aboutBox) return;
    tdialog_init(aboutBox, tv_rect(0, 0, 39, 11), "About");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(9, 2, 30, 7),
        "\003Outline Viewer Demo\n\n"
        "\003C99 Port\n\n"
        "\003Turbo Vision");
    tgroup_insert(&aboutBox->window.group, (TView *)st);

    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(14, 8, 25, 10), " OK", cmOK, bfDefault);
    tgroup_insert(&aboutBox->window.group, (TView *)ok);

    aboutBox->window.group.view.options |= (ofCenterX | ofCenterY);

    tgroup_exec_view(&tprogram_desktop->group, (TView *)aboutBox);
    tdialog_destroy(aboutBox);
    free(aboutBox);
}

/* Store drive globally for new window creation */
static char *global_drive = NULL;

static void tdirapp_handle_event(TView *self, TEvent *event)
{
    tapplication_handle_event((TApplication *)self, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmAbout_tvdir:
            tdirapp_about_box();
            break;
        case cmDirTree: {
            TDirWindow *dw = (TDirWindow *)calloc(1, sizeof(TDirWindow));
            if (dw && tdirwindow_init(dw, global_drive)) {
                tgroup_insert(&tprogram_desktop->group, (TView *)dw);
            }
            break;
        }
        default:
            return;
        }
        event->what = evNothing;
    }
}

static TMenuBar *tdirapp_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    /* System menu */
    TMenuItem *sys_items = tmenuitem_create("~A~bout...", cmAbout_tvdir, kbAltA, 0, NULL);

    /* File menu */
    TMenuItem *file_items = tmenuitem_chain(
        tmenuitem_create("~N~ew Window...", cmDirTree, kbAltN, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
            tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt-X")
        )
    );

    TMenu *menu = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create_submenu("~\xF0~", kbAltSpace, 0,
                tmenu_create(sys_items)),
            tmenuitem_create_submenu("~F~ile", kbAltF, 0,
                tmenu_create(file_items))
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu);
    return mb;
}

static TStatusLine *tdirapp_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    TStatusItem *i1 = tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit);
    TStatusItem *i2 = tstatusitem_create(NULL, kbF10, cmMenu);
    i1->next = i2;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, i1);

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable tdirapp_vtable;

static void tdirapp_install_vtable(TApplication *app)
{
    memcpy(&tdirapp_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    tdirapp_vtable.base.handleEvent = tdirapp_handle_event;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&tdirapp_vtable;
}

int main(int argc, char *argv[])
{
    const char *drive = (argc >= 2) ? argv[1] : ".";

    global_drive = tv_new_str(drive);

    TApplication app;
    tapplication_init_ex(&app,
        tdirapp_init_status_line,
        tdirapp_init_menu_bar,
        NULL);
    tdirapp_install_vtable(&app);

    /* Create initial directory window */
    TDirWindow *dw = (TDirWindow *)calloc(1, sizeof(TDirWindow));
    if (dw && tdirwindow_init(dw, drive)) {
        tgroup_insert(&tprogram_desktop->group, (TView *)dw);
    }

    tapplication_run(&app);
    tapplication_destroy(&app);
    free(global_drive);
    return 0;
}
