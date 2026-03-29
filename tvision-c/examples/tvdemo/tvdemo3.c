/*----------------------------------------------------------*/
/*   Turbo Vision TVDEMO source file (C99)                  */
/*   tvdemo3.c: mouse, openFile, outOfMemory, idle,         */
/*              loadDesktop, initMenuBar                     */
/*----------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "tvdemo.h"
#include "tvcmds.h"
#include "gadgets.h"
#include "mousedlg.h"
#include "demohelp.h"
#include "fileview.h"

/*
 * Mouse Control Dialog Box
 */
void tvdemo_mouse(TVDemo *self)
{
    (void)self;
    TMouseDialog *mouseCage = tmousedialog_init(
        (TMouseDialog *)calloc(1, sizeof(TMouseDialog)));
    TView *v = tprogram_valid_view(tprogram_application, (TView *)mouseCage);
    if (v) {
        v->helpCtx = hcOMMouseDBox;
        tgroup_exec_view(&tprogram_desktop->group, v);
        tobject_destroy((TObject *)v);
        free(v);
    }
}

/*
 * File Viewer
 */
void tvdemo_open_file(TVDemo *self, const char *fileSpec)
{
    (void)self;
    (void)fileSpec;
    /* TFileDialog not yet available - try to open a known file.
     * Search several likely paths since the binary may run from build/. */
    static const char *candidates[] = {
        "README.md",
        "../README.md",
        "CMakeLists.txt",
        "../CMakeLists.txt",
        NULL
    };
    const char *fileName = NULL;
    int i;
    for (i = 0; candidates[i] != NULL; i++) {
        FILE *f = fopen(candidates[i], "r");
        if (f) {
            fclose(f);
            fileName = candidates[i];
            break;
        }
    }
    if (fileName == NULL) {
        tv_message_box("No file found to open.", mfError | mfOKButton);
        return;
    }
    TFileWindow *fw = tfilewindow_init(
        (TFileWindow *)calloc(1, sizeof(TFileWindow)), fileName);
    TView *v = tprogram_valid_view(tprogram_application, (TView *)fw);
    if (v)
        tgroup_insert(&tprogram_desktop->group, v);
}

/*
 * "Out of Memory" function
 */
void tvdemo_out_of_memory(TVDemo *self)
{
    /* TODO: messageBox("Not enough memory available to complete operation.",
             mfError | mfOKButton); */
    (void)self;
}

/*
 * idle() - updates heap and clock views
 */
void tvdemo_idle(TVDemo *self)
{
    /* TODO: tprogram_idle(&self->base.base); */
    if (self->clock) tclockview_update(self->clock);
    if (self->heap) theapview_update(self->heap);
    /* TODO: check isTileable and enable/disable cmTile, cmCascade */
}

/*
 * Menubar initialization.
 */
TMenuBar *tvdemo_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    /* System menu "\xF0" */
    TMenuItem *sys_items = tmenuitem_chain(
        tmenuitem_create("~A~bout...", cmAboutCmd, kbNoKey, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
            tmenuitem_chain(
                tmenuitem_create("~P~uzzle", cmPuzzleCmd, kbNoKey, 0, NULL),
                tmenuitem_chain(
                    tmenuitem_create("Ca~l~endar", cmCalendarCmd, kbNoKey, 0, NULL),
                    tmenuitem_chain(
                        tmenuitem_create("Ascii ~T~able", cmAsciiCmd, kbNoKey, 0, NULL),
                        tmenuitem_chain(
                            tmenuitem_create("~C~alculator", cmCalcCmd, kbNoKey, 0, NULL),
                            tmenuitem_create("~E~vent Viewer", cmEventViewCmd, kbAlt0, 0, "Alt-0")
                        )
                    )
                )
            )
        )
    );

    /* File menu */
    TMenuItem *file_items = tmenuitem_chain(
        tmenuitem_create("~O~pen...", cmOpenCmd, kbF3, 0, "F3"),
        tmenuitem_chain(
            tmenuitem_create("~C~hange Dir...", cmChDirCmd, kbNoKey, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
                tmenuitem_chain(
                    tmenuitem_create("~D~OS Shell", cmDosShell, kbNoKey, 0, NULL),
                    tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt-X")
                )
            )
        )
    );

    /* Windows menu */
    TMenuItem *win_items = tmenuitem_chain(
        tmenuitem_create("~R~esize/move", cmResize, kbCtrlF5, 0, "Ctrl-F5"),
        tmenuitem_chain(
            tmenuitem_create("~Z~oom", cmZoom, kbF5, 0, "F5"),
            tmenuitem_chain(
                tmenuitem_create("~N~ext", cmNext, kbF6, 0, "F6"),
                tmenuitem_chain(
                    tmenuitem_create("~C~lose", cmClose, kbAltF3, 0, "Alt-F3"),
                    tmenuitem_chain(
                        tmenuitem_create("~T~ile", cmTile, kbNoKey, 0, NULL),
                        tmenuitem_create("C~a~scade", cmCascade, kbNoKey, 0, NULL)
                    )
                )
            )
        )
    );

    /* Options > Desktop submenu */
    TMenuItem *desktop_items = tmenuitem_chain(
        tmenuitem_create("~S~ave desktop", cmSaveCmd, kbNoKey, 0, NULL),
        tmenuitem_create("~R~etrieve desktop", cmRestoreCmd, kbNoKey, 0, NULL)
    );

    /* Options menu */
    TMenuItem *opt_items = tmenuitem_chain(
        tmenuitem_create("~M~ouse...", cmMouseCmd, kbNoKey, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create("~C~olors...", cmColorCmd, kbNoKey, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create("~B~ackground...", cmChBackground, kbNoKey, 0, NULL),
                tmenuitem_create_submenu("~D~esktop", kbNoKey, 0,
                    tmenu_create(desktop_items))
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
                tmenuitem_chain(
                    tmenuitem_create_submenu("~W~indows", kbAltW, 0,
                        tmenu_create(win_items)),
                    tmenuitem_create_submenu("~O~ptions", kbAltO, 0,
                        tmenu_create(opt_items))
                )
            )
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu);
    return mb;
}
