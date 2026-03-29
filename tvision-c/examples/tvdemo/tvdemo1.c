/*----------------------------------------------------------*/
/*   Turbo Vision TVDEMO source file (C99)                  */
/*   tvdemo1.c: main(), constructor, getEvent, statusline,  */
/*              puzzle, retrieveDesktop, saveDesktop         */
/*----------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tvdemo.h"
#include "tvcmds.h"
#include "gadgets.h"
#include "fileview.h"
#include "puzzle.h"
#include "demohelp.h"
#include "evntview.h"

#define HELP_FILENAME "demohelp.h32"

/* Custom handleEvent for TVDemo app */
static void tvdemo_app_handle_event(TView *self, TEvent *event)
{
    tapplication_handle_event((TApplication *)self, event);

    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmAboutCmd:
            tvdemo_about_dlg_box(NULL);
            break;
        case cmCalendarCmd:
            tvdemo_calendar(NULL);
            break;
        case cmAsciiCmd:
            tvdemo_ascii_table(NULL);
            break;
        case cmCalcCmd:
            tvdemo_calculator(NULL);
            break;
        case cmPuzzleCmd:
            tvdemo_puzzle(NULL);
            break;
        case cmEventViewCmd:
            tvdemo_event_viewer(NULL);
            break;
        case cmChBackground:
            tvdemo_ch_background(NULL);
            break;
        case cmOpenCmd:
            tvdemo_open_file(NULL, "*.*");
            break;
        case cmChDirCmd:
            tvdemo_change_dir(NULL);
            break;
        case cmMouseCmd:
            tvdemo_mouse(NULL);
            break;
        case cmDosShell:
            {
                TApplication *app = (TApplication *)self;
                tapplication_suspend(app);
                system(getenv("SHELL") ? getenv("SHELL") : "/bin/sh");
                tapplication_resume(app);
                tgroup_redraw(&tprogram_desktop->group);
            }
            break;
        case cmColorCmd:
            tvdemo_colors(NULL);
            break;
        case cmSaveCmd:
            tvdemo_save_desktop(NULL);
            break;
        case cmRestoreCmd:
            tvdemo_retrieve_desktop(NULL);
            break;
        default:
            return;
        }
        event->what = evNothing;
    }
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable tvdemo_vtable;

static void tvdemo_install_vtable(TApplication *app)
{
    memcpy(&tvdemo_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    tvdemo_vtable.base.handleEvent = tvdemo_app_handle_event;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&tvdemo_vtable;
}

/*
 * main: create an application object.
 */
int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    TApplication app;
    tapplication_init_ex(&app,
        tvdemo_init_status_line,
        tvdemo_init_menu_bar,
        NULL);
    tvdemo_install_vtable(&app);
    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}

/*
 * Constructor for the application.
 */
void tvdemo_init(TVDemo *self, int argc, char **argv)
{
    memset(self, 0, sizeof(*self));

    /* TODO:
       TRect r = tapplication_get_extent(&self->base);
       r.a.x = r.b.x - 9;
       r.b.y = r.a.y + 1;
       self->clock = tclockview_init(malloc(sizeof(TClockView)), &r);
       self->clock->base.growMode = gfGrowLoX | gfGrowHiX;
       tgroup_insert(&self->base.base.base, (TView *)self->clock);

       r = tapplication_get_extent(&self->base);
       r.a.x = r.b.x - 13;
       r.a.y = r.b.y - 1;
       self->heap = theapview_init(malloc(sizeof(THeapView)), &r);
       self->heap->base.growMode = gfGrowAll;
       tgroup_insert(&self->base.base.base, (TView *)self->heap);

       while (--argc > 0) {
           char fileSpec[128];
           int len;
           strcpy(fileSpec, *++argv);
           len = strlen(fileSpec);
           if (fileSpec[len-1] == '\\' || fileSpec[len-1] == '/')
               strcat(fileSpec, "*.*");
           if (strchr(fileSpec, '*') || strchr(fileSpec, '?'))
               tvdemo_open_file(self, fileSpec);
           else {
               TView *w = tapplication_valid_view(&self->base,
                   (TView *)tfilewindow_init(malloc(sizeof(TFileWindow)), fileSpec));
               if (w)
                   tgroup_insert(self->base.deskTop, w);
           }
       }
    */
    (void)argc;
    (void)argv;
}

/*
 * TVDemo::getEvent()
 */
void tvdemo_get_event(TVDemo *self, TEvent *event)
{
    /* TODO: tapplication_get_event(&self->base, event); */
    tvdemo_print_event(self, event);

    switch (event->what) {
    case evCommand:
        if (event->message.command == cmHelp) {
            /* TODO: Open help file, show help window */
        } else if (event->message.command == cmVideoMode) {
            /* TODO: Toggle screen mode */
        }
        break;
    case evMouseDown:
        /* Ignore right-button clicks */
        if (event->mouse.buttons == mbRightButton)
            event->what = evNothing;
        break;
    }
    (void)self;
}

/*
 * Create statusline.
 */
TStatusLine *tvdemo_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    /* First status def: context 0-50 */
    TStatusItem *i1 = tstatusitem_create("~F1~ Help", kbF1, cmHelp);
    TStatusItem *i2 = tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit);
    TStatusItem *i3 = tstatusitem_create(NULL, kbShiftDel, cmCut);
    TStatusItem *i4 = tstatusitem_create(NULL, kbCtrlIns, cmCopy);
    TStatusItem *i5 = tstatusitem_create(NULL, kbShiftIns, cmPaste);
    TStatusItem *i6 = tstatusitem_create(NULL, kbAltF3, cmClose);
    TStatusItem *i7 = tstatusitem_create(NULL, kbF10, cmMenu);
    TStatusItem *i8 = tstatusitem_create(NULL, kbF5, cmZoom);
    TStatusItem *i9 = tstatusitem_create(NULL, kbCtrlF5, cmResize);
    i1->next = i2; i2->next = i3; i3->next = i4; i4->next = i5;
    i5->next = i6; i6->next = i7; i7->next = i8; i8->next = i9;
    TStatusDef *def1 = tstatusdef_create(0, 50, i1);

    /* Second status def: context 50-0xFFFF */
    TStatusItem *h1 = tstatusitem_create("Howdy", kbF1, cmHelp);
    TStatusDef *def2 = tstatusdef_create(50, 0xFFFF, h1);

    def1->next = def2;

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def1);
    return sl;
}

/*
 * Puzzle function
 */
void tvdemo_puzzle(TVDemo *self)
{
    (void)self;
    TPuzzleWindow *puzz = tpuzzlewindow_init(
        (TPuzzleWindow *)calloc(1, sizeof(TPuzzleWindow)));
    TView *v = tprogram_valid_view(tprogram_application, (TView *)puzz);
    if (v) {
        v->helpCtx = hcPuzzle;
        tgroup_insert(&tprogram_desktop->group, v);
    }
}

/*
 * retrieveDesktop()
 */
void tvdemo_retrieve_desktop(TVDemo *self)
{
    (void)self;
    tv_message_box("Retrieve desktop not implemented yet (requires streaming).",
                   mfInformation | mfOKButton);
}

/*
 * saveDesktop()
 */
void tvdemo_save_desktop(TVDemo *self)
{
    (void)self;
    tv_message_box("Save desktop not implemented yet (requires streaming).",
                   mfInformation | mfOKButton);
}
