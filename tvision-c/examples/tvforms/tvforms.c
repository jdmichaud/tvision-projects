/*---------------------------------------------------------------------*/
/*   tvforms.c: Turbo Vision Forms Demo main source file (C99)         */
/*---------------------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <tvision/tv.h>
#include "formcmds.h"
#include "listdlg.h"

#define FORM_WILDCARD "*.f32"

typedef struct TFormApp {
    TApplication base;
} TFormApp;

static void tformapp_init(TFormApp *self)
{
    memset(self, 0, sizeof(*self));
    /* TODO:
       TEvent event;
       event.what = evCommand;
       event.message.command = cmAboutBox_f;
       tapplication_put_event(&self->base, &event);
    */
}

static void tformapp_change_dir(TFormApp *self)
{
    /* TODO:
       TView *d = tapplication_valid_view(&self->base,
           (TView *)tchdirdialog_init(malloc(sizeof(TChDirDialog)), 0, hlChangeDir_fm));
       if (d) {
           tgroup_exec_view(self->base.deskTop, d);
           tobject_destroy((TObject *)d);
       }
    */
    (void)self;
}

static void tformapp_open_list_dialog(TFormApp *self)
{
    /* TODO:
       TFileDialog *d = tfiledialog_init(malloc(sizeof(TFileDialog)),
           FORM_WILDCARD, "Open File", "~N~ame", fdOpenButton, hlOpenListDlg_fm);
       if (tapplication_valid_view(&self->base, (TView *)d)) {
           if (tgroup_exec_view(self->base.deskTop, (TView *)d) != cmCancel) {
               char fileName[MAXPATH];
               tfiledialog_get_file_name(d, fileName);
               -- Check if file exists, check if already editing, open TListDialog --
           }
           tobject_destroy((TObject *)d);
       }
    */
    (void)self;
}

static void tformapp_handle_event(TFormApp *self, TEvent *event)
{
    tapplication_handle_event(&self->base, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmListOpen:
            tformapp_open_list_dialog(self);
            break;
        case cmChgDir_f:
            tformapp_change_dir(self);
            break;
        case cmAboutBox_f:
            tv_message_box(
                "\x3Turbo Vision C 2.0\n\n"
                "\x3Turbo Vision Forms Demo",
                mfInformation | mfOKButton);
            break;
        case cmVideoMode_f:
            /* Toggle screen mode - not implemented on non-DOS */
            break;
        default:
            return;
        }
        event->what = evNothing;
    }
}

static TMenuBar *tformapp_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    /* System menu */
    TMenuItem *sys_items = tmenuitem_chain(
        tmenuitem_create("~V~ideo mode", cmVideoMode_f, kbNoKey, 0, ""),
        tmenuitem_chain(
            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
            tmenuitem_create("~A~bout...", cmAboutBox_f, kbNoKey, 0, NULL)
        )
    );

    /* File menu */
    TMenuItem *file_items = tmenuitem_chain(
        tmenuitem_create("~O~pen...", cmListOpen, kbF3, 0, "F3"),
        tmenuitem_chain(
            tmenuitem_create("~S~ave", cmListSave, kbF2, 0, "F2"),
            tmenuitem_chain(
                tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
                tmenuitem_chain(
                    tmenuitem_create("~C~hange directory...", cmChgDir_f, kbNoKey, 0, NULL),
                    tmenuitem_chain(
                        tmenuitem_create("~D~OS shell", cmDosShell, kbNoKey, 0, NULL),
                        tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt-X")
                    )
                )
            )
        )
    );

    /* Window menu */
    TMenuItem *win_items = tmenuitem_chain(
        tmenuitem_create("~M~ove", cmResize, kbCtrlF5, 0, "Cntl-F5"),
        tmenuitem_chain(
            tmenuitem_create("~N~ext", cmNext, kbF6, 0, "F6"),
            tmenuitem_chain(
                tmenuitem_create("~P~rev", cmPrev, kbShiftF6, 0, "Shift-F6"),
                tmenuitem_create("~C~lose", cmClose, kbAltF3, 0, "Alt-F3")
            )
        )
    );

    TMenu *menu = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create_submenu("~\xF0~", kbAltSpace, 0,
                tmenu_create(sys_items)),
            tmenuitem_chain(
                tmenuitem_create_submenu("~F~ile", kbAltF, 0,
                    tmenu_create(file_items)),
                tmenuitem_create_submenu("~W~indow", kbAltW, 0,
                    tmenu_create(win_items))
            )
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu);
    return mb;
}

static TStatusLine *tformapp_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    TStatusItem *i1 = tstatusitem_create("~F2~ Save", kbF2, cmListSave);
    TStatusItem *i2 = tstatusitem_create("~F3~ Open", kbF3, cmListOpen);
    TStatusItem *i3 = tstatusitem_create("~F10~ Menu", kbF10, cmMenu);
    TStatusItem *i4 = tstatusitem_create(NULL, kbShiftDel, cmCut);
    TStatusItem *i5 = tstatusitem_create(NULL, kbCtrlIns, cmCopy);
    TStatusItem *i6 = tstatusitem_create(NULL, kbShiftIns, cmPaste);
    TStatusItem *i7 = tstatusitem_create("", kbCtrlF5, cmResize);
    i1->next = i2; i2->next = i3; i3->next = i4;
    i4->next = i5; i5->next = i6; i6->next = i7;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, i1);

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}

/* Vtable-compatible handleEvent wrapper */
static void tformapp_handle_event_impl(TView *self, TEvent *event)
{
    tformapp_handle_event((TFormApp *)self, event);
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable tformapp_vtable;

static void tformapp_install_vtable(TApplication *app)
{
    memcpy(&tformapp_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    tformapp_vtable.base.handleEvent = tformapp_handle_event_impl;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&tformapp_vtable;
}

int main(void)
{
    (void)tformapp_init;
    TApplication app;
    tapplication_init_ex(&app,
        tformapp_init_status_line,
        tformapp_init_menu_bar,
        NULL);
    tformapp_install_vtable(&app);
    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}
