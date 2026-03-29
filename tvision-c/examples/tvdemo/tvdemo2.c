/*----------------------------------------------------------*/
/*   Turbo Vision TVDEMO source file (C99)                  */
/*   tvdemo2.c: handleEvent, aboutDlgBox, asciiTable,       */
/*              chBackground, calendar, calculator,          */
/*              eventViewer, printEvent, changeDir, colors   */
/*----------------------------------------------------------*/

#include <stdlib.h>
#include <signal.h>

#include "tvdemo.h"
#include "tvcmds.h"
#include "demohelp.h"
#include "ascii.h"
#include "calendar.h"
#include "calc.h"
#include "evntview.h"
#include "backgrnd.h"

/*
 * handleEvent()
 */
void tvdemo_handle_event(TVDemo *self, TEvent *event)
{
    tapplication_handle_event((TApplication *)self, event);

    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmAboutCmd:
            tvdemo_about_dlg_box(self);
            break;
        case cmCalendarCmd:
            tvdemo_calendar(self);
            break;
        case cmAsciiCmd:
            tvdemo_ascii_table(self);
            break;
        case cmCalcCmd:
            tvdemo_calculator(self);
            break;
        case cmPuzzleCmd:
            tvdemo_puzzle(self);
            break;
        case cmEventViewCmd:
            tvdemo_event_viewer(self);
            break;
        case cmChBackground:
            tvdemo_ch_background(self);
            break;
        case cmOpenCmd:
            tvdemo_open_file(self, "*.*");
            break;
        case cmChDirCmd:
            tvdemo_change_dir(self);
            break;
        case cmMouseCmd:
            tvdemo_mouse(self);
            break;
        case cmColorCmd:
            tvdemo_colors(self);
            break;
        case cmSaveCmd:
            tvdemo_save_desktop(self);
            break;
        case cmRestoreCmd:
            tvdemo_retrieve_desktop(self);
            break;
        default:
            return;
        }
        event->what = evNothing;
    }
}

/*
 * About Box
 */
void tvdemo_about_dlg_box(TVDemo *self)
{
    (void)self;

    TDialog *aboutBox = (TDialog *)calloc(1, sizeof(TDialog));
    if (!aboutBox) return;
    tdialog_init(aboutBox, tv_rect(0, 0, 39, 13), "About");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(9, 2, 30, 9),
        "\003Turbo Vision Demo\n\n"
        "\003C Version\n\n"
        "\003Copyright (c) 1994\n\n"
        "\003Borland International");
    tgroup_insert(&aboutBox->window.group, (TView *)st);

    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(14, 10, 26, 12), " OK", cmOK, bfDefault);
    tgroup_insert(&aboutBox->window.group, (TView *)ok);

    aboutBox->window.group.view.options |= (ofCenterX | ofCenterY);

    tgroup_exec_view(&tprogram_desktop->group, (TView *)aboutBox);
    tdialog_destroy(aboutBox);
    free(aboutBox);
}

/*
 * Ascii Chart
 */
void tvdemo_ascii_table(TVDemo *self)
{
    (void)self;
    TAsciiChart *chart = tasciichart_init((TAsciiChart *)calloc(1, sizeof(TAsciiChart)));
    TView *v = tprogram_valid_view(tprogram_application, (TView *)chart);
    if (v) {
        v->helpCtx = hcAsciiTable;
        tgroup_insert(&tprogram_desktop->group, v);
    }
}

void tvdemo_ch_background(TVDemo *self)
{
    (void)self;
    TChBackground *b = tchbackground_init(
        (TChBackground *)calloc(1, sizeof(TChBackground)),
        tprogram_desktop->background);
    TView *v = tprogram_valid_view(tprogram_application, (TView *)b);
    if (v) {
        tgroup_exec_view(&tprogram_desktop->group, v);
        tobject_destroy((TObject *)v);
        free(v);
    }
}

/*
 * Calendar
 */
void tvdemo_calendar(TVDemo *self)
{
    (void)self;
    TCalendarWindow *cal = tcalendarwindow_init(
        (TCalendarWindow *)calloc(1, sizeof(TCalendarWindow)));
    TView *v = tprogram_valid_view(tprogram_application, (TView *)cal);
    if (v) {
        v->helpCtx = hcCalendar;
        tgroup_insert(&tprogram_desktop->group, v);
    }
}

/*
 * Calculator
 */
void tvdemo_calculator(TVDemo *self)
{
    (void)self;
    TCalculator *calc = tcalculator_init(
        (TCalculator *)calloc(1, sizeof(TCalculator)));
    TView *v = tprogram_valid_view(tprogram_application, (TView *)calc);
    if (v) {
        v->helpCtx = hcCalculator;
        tgroup_insert(&tprogram_desktop->group, v);
    }
}

void tvdemo_event_viewer(TVDemo *self)
{
    (void)self;
    TEventViewer *viewer = (TEventViewer *)tv_message(
        (TView *)tprogram_desktop, evBroadcast, cmFndEventView, NULL);
    if (viewer) {
        teventviewer_toggle(viewer);
    } else {
        TRect r = tview_get_extent(&tprogram_desktop->group.view);
        TEventViewer *ev = teventviewer_init(
            (TEventViewer *)calloc(1, sizeof(TEventViewer)), &r, 0x0F00);
        if (ev)
            tgroup_insert(&tprogram_desktop->group, (TView *)ev);
    }
}

void tvdemo_print_event(TVDemo *self, const TEvent *ev)
{
    (void)self;
    if (tprogram_desktop) {
        TEventViewer *viewer = (TEventViewer *)tv_message(
            (TView *)tprogram_desktop, evBroadcast, cmFndEventView, NULL);
        if (viewer)
            teventviewer_print(viewer, ev);
    }
}

/*
 * Change Directory
 */
/* TChDirDialog from tchdrdlg.c */
typedef struct TChDirDialog {
    TDialog dialog;
    void *dirList;
    void *dirInput;
    void *okButton;
    void *chDirButton;
} TChDirDialog;
extern void tchdrdialog_init(TChDirDialog *self, ushort opts, ushort histId);

void tvdemo_change_dir(TVDemo *self)
{
    (void)self;
    TChDirDialog *cd = (TChDirDialog *)calloc(1, sizeof(TChDirDialog));
    tchdrdialog_init(cd, cdNormal, 0);
    /* Execute the dialog modally on the desktop */
    TView *p = tprogram_valid_view(tprogram_application, (TView *)cd);
    if (p) {
        tgroup_exec_view(&tprogram_desktop->group, p);
        TGroup *owner = (TGroup *)p->owner;
        if (owner)
            tgroup_remove(owner, p);
        free(cd);
    }
}

/*
 * Color Control Dialog Box
 */
void tvdemo_colors(TVDemo *self)
{
    (void)self;

    /* Desktop */
    TColorGroup *group1 =
        tcolorgroup_create("Desktop",
            tcoloritem_create("Color", 1, NULL), NULL);

    /* Menus */
    TColorGroup *menus =
        tcolorgroup_create("Menus",
            tcoloritem_create("Normal", 2,
            tcoloritem_create("Disabled", 3,
            tcoloritem_create("Shortcut", 4,
            tcoloritem_create("Selected", 5,
            tcoloritem_create("Selected disabled", 6,
            tcoloritem_create("Shortcut selected", 7, NULL)))))), NULL);

    tcolorgroup_chain(group1, menus);

    /* Dialogs */
    TColorGroup *dialogs =
        tcolorgroup_create("Dialogs/Calc",
            tcoloritem_create("Frame/background", 33,
            tcoloritem_create("Frame icons", 34,
            tcoloritem_create("Scroll bar page", 35,
            tcoloritem_create("Scroll bar icons", 36,
            tcoloritem_create("Static text", 37,
            tcoloritem_create("Label normal", 38,
            tcoloritem_create("Label selected", 39,
            tcoloritem_create("Label shortcut", 40,
            tcoloritem_create("Button normal", 41,
            tcoloritem_create("Button default", 42,
            tcoloritem_create("Button selected", 43,
            tcoloritem_create("Button disabled", 44,
            tcoloritem_create("Button shortcut", 45,
            tcoloritem_create("Button shadow", 46,
            tcoloritem_create("Cluster normal", 47,
            tcoloritem_create("Cluster selected", 48,
            tcoloritem_create("Cluster shortcut", 49,
            tcoloritem_create("Input normal", 50,
            tcoloritem_create("Input selected", 51,
            tcoloritem_create("Input arrow", 52,
            tcoloritem_create("History button", 53,
            tcoloritem_create("History sides", 54,
            tcoloritem_create("History bar page", 55,
            tcoloritem_create("History bar icons", 56,
            tcoloritem_create("List normal", 57,
            tcoloritem_create("List focused", 58,
            tcoloritem_create("List selected", 59,
            tcoloritem_create("List divider", 60,
            tcoloritem_create("Information pane", 61,
            NULL))))))))))))))))))))))))))))), NULL);

    tcolorgroup_chain(group1, dialogs);

    /* Viewer & Puzzle */
    TColorGroup *viewer =
        tcolorgroup_create("Viewer",
            tcoloritem_create("Frame passive", 8,
            tcoloritem_create("Frame active", 9,
            tcoloritem_create("Frame icons", 10,
            tcoloritem_create("Scroll bar page", 11,
            tcoloritem_create("Scroll bar icons", 12,
            tcoloritem_create("Text", 13, NULL)))))), NULL);

    TColorGroup *puzzle =
        tcolorgroup_create("Puzzle",
            tcoloritem_create("Frame passive", 8,
            tcoloritem_create("Frame active", 9,
            tcoloritem_create("Frame icons", 10,
            tcoloritem_create("Scroll bar page", 11,
            tcoloritem_create("Scroll bar icons", 12,
            tcoloritem_create("Normal text", 13,
            tcoloritem_create("Highlighted text", 14, NULL))))))), NULL);

    tcolorgroup_chain(group1, viewer);
    tcolorgroup_chain(group1, puzzle);

    /* Calendar & Ascii table */
    TColorGroup *cal =
        tcolorgroup_create("Calendar",
            tcoloritem_create("Frame passive", 16,
            tcoloritem_create("Frame active", 17,
            tcoloritem_create("Frame icons", 18,
            tcoloritem_create("Scroll bar page", 19,
            tcoloritem_create("Scroll bar icons", 20,
            tcoloritem_create("Normal text", 21,
            tcoloritem_create("Current day", 22, NULL))))))), NULL);

    TColorGroup *ascii =
        tcolorgroup_create("Ascii table",
            tcoloritem_create("Frame passive", 24,
            tcoloritem_create("Frame active", 25,
            tcoloritem_create("Frame icons", 26,
            tcoloritem_create("Scroll bar page", 27,
            tcoloritem_create("Scroll bar icons", 28,
            tcoloritem_create("Text", 29, NULL)))))), NULL);

    tcolorgroup_chain(group1, cal);
    tcolorgroup_chain(group1, ascii);

    TDialog *c = tv_create_color_dialog(group1);
    if (c != NULL) {
        TView *p = tprogram_valid_view(tprogram_application, (TView *)c);
        if (p != NULL) {
            tgroup_exec_view(&tprogram_desktop->group, p);
            TGroup *owner = (TGroup *)p->owner;
            if (owner)
                tgroup_remove(owner, p);
            free(c);
        }
    }
}
