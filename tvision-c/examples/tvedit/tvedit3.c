/*----------------------------------------------------------*/
/*   tvedit3.c: initMenuBar, initStatusLine, outOfMemory,   */
/*              doEditDialog                                 */
/*----------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#include "tvedit.h"

/* TFileDialog layout - must match tfildlg.c */
typedef struct TFileDialog {
    TDialog dialog;
    char wildCard[260];
    const char *directory;
    TInputLine *fileInput;
    void *fileList;
} TFileDialog;
extern void tfiledialog_init(TFileDialog *self, TStringView aWildCard, TStringView aTitle,
                              ushort aOptions, uchar histId);

TMenuBar *teditorapp_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    /* File menu */
    TMenuItem *file_items = tmenuitem_chain(
        tmenuitem_create("~O~pen", cmOpen, kbF3, 0, "F3"),
        tmenuitem_chain(
            tmenuitem_create("~N~ew", cmNew, kbCtrlN, 0, "Ctrl-N"),
            tmenuitem_chain(
                tmenuitem_create("~S~ave", cmSave, kbF2, 0, "F2"),
                tmenuitem_chain(
                    tmenuitem_create("S~a~ve as...", cmSaveAs, kbNoKey, 0, NULL),
                    tmenuitem_chain(
                        tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
                        tmenuitem_chain(
                            tmenuitem_create("~C~hange dir...", cmChangeDrct, kbNoKey, 0, NULL),
                            tmenuitem_chain(
                                tmenuitem_create("~D~OS shell", cmDosShell, kbNoKey, 0, NULL),
                                tmenuitem_create("E~x~it", cmQuit, kbCtrlQ, 0, "Ctrl-Q")
                            )
                        )
                    )
                )
            )
        )
    );

    /* Edit menu */
    TMenuItem *edit_items = tmenuitem_chain(
        tmenuitem_create("~U~ndo", cmUndo, kbCtrlU, 0, "Ctrl-U"),
        tmenuitem_chain(
            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
            tmenuitem_chain(
                tmenuitem_create("Cu~t~", cmCut, kbShiftDel, 0, "Shift-Del"),
                tmenuitem_chain(
                    tmenuitem_create("~C~opy", cmCopy, kbCtrlIns, 0, "Ctrl-Ins"),
                    tmenuitem_chain(
                        tmenuitem_create("~P~aste", cmPaste, kbShiftIns, 0, "Shift-Ins"),
                        tmenuitem_chain(
                            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
                            tmenuitem_create("~C~lear", cmClear, kbCtrlDel, 0, "Ctrl-Del")
                        )
                    )
                )
            )
        )
    );

    /* Search menu */
    TMenuItem *search_items = tmenuitem_chain(
        tmenuitem_create("~F~ind...", cmFind, kbNoKey, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create("~R~eplace...", cmReplace, kbNoKey, 0, NULL),
            tmenuitem_create("~S~earch again", cmSearchAgain, kbNoKey, 0, NULL)
        )
    );

    /* Windows menu */
    TMenuItem *win_items = tmenuitem_chain(
        tmenuitem_create("~S~ize/move", cmResize, kbCtrlF5, 0, "Ctrl-F5"),
        tmenuitem_chain(
            tmenuitem_create("~Z~oom", cmZoom, kbF5, 0, "F5"),
            tmenuitem_chain(
                tmenuitem_create("~T~ile", cmTile, kbNoKey, 0, NULL),
                tmenuitem_chain(
                    tmenuitem_create("C~a~scade", cmCascade, kbNoKey, 0, NULL),
                    tmenuitem_chain(
                        tmenuitem_create("~N~ext", cmNext, kbF6, 0, "F6"),
                        tmenuitem_chain(
                            tmenuitem_create("~P~revious", cmPrev, kbShiftF6, 0, "Shift-F6"),
                            tmenuitem_create("~C~lose", cmClose, kbCtrlW, 0, "Ctrl+W")
                        )
                    )
                )
            )
        )
    );

    TMenu *menu = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create_submenu("~F~ile", kbAltF, 0,
                tmenu_create(file_items)),
            tmenuitem_chain(
                tmenuitem_create_submenu("~E~dit", kbAltE, 0,
                    tmenu_create(edit_items)),
                tmenuitem_chain(
                    tmenuitem_create_submenu("~S~earch", kbAltS, 0,
                        tmenu_create(search_items)),
                    tmenuitem_create_submenu("~W~indows", kbAltW, 0,
                        tmenu_create(win_items))
                )
            )
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu);
    return mb;
}

TStatusLine *teditorapp_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    TStatusItem *i1  = tstatusitem_create(NULL, kbAltX, cmQuit);
    TStatusItem *i2  = tstatusitem_create("~F2~ Save", kbF2, cmSave);
    TStatusItem *i3  = tstatusitem_create("~F3~ Open", kbF3, cmOpen);
    TStatusItem *i4  = tstatusitem_create("~Ctrl-W~ Close", kbAltF3, cmClose);
    TStatusItem *i5  = tstatusitem_create("~F5~ Zoom", kbF5, cmZoom);
    TStatusItem *i6  = tstatusitem_create("~F6~ Next", kbF6, cmNext);
    TStatusItem *i7  = tstatusitem_create("~F10~ Menu", kbF10, cmMenu);
    TStatusItem *i8  = tstatusitem_create(NULL, kbShiftDel, cmCut);
    TStatusItem *i9  = tstatusitem_create(NULL, kbCtrlIns, cmCopy);
    TStatusItem *i10 = tstatusitem_create(NULL, kbShiftIns, cmPaste);
    TStatusItem *i11 = tstatusitem_create(NULL, kbCtrlF5, cmResize);
    i1->next = i2; i2->next = i3; i3->next = i4; i4->next = i5;
    i5->next = i6; i6->next = i7; i7->next = i8; i8->next = i9;
    i9->next = i10; i10->next = i11;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, i1);

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}

void teditorapp_out_of_memory(TEditorApp *self)
{
    (void)self;
    tv_message_box("Not enough memory for this operation.", mfError | mfOKButton);
}

unsigned short do_edit_dialog(int dialog, ...)
{
    va_list arg;
    char buf[256];

    memset(buf, 0, sizeof(buf));

    switch (dialog) {
    case edOutOfMemory:
        return tv_message_box("Not enough memory for this operation.",
                              mfError | mfOKButton);

    case edReadError:
        va_start(arg, dialog);
        snprintf(buf, sizeof(buf), "Error reading file %s.", va_arg(arg, char *));
        va_end(arg);
        return tv_message_box(buf, mfError | mfOKButton);

    case edWriteError:
        va_start(arg, dialog);
        snprintf(buf, sizeof(buf), "Error writing file %s.", va_arg(arg, char *));
        va_end(arg);
        return tv_message_box(buf, mfError | mfOKButton);

    case edCreateError:
        va_start(arg, dialog);
        snprintf(buf, sizeof(buf), "Error creating file %s.", va_arg(arg, char *));
        va_end(arg);
        return tv_message_box(buf, mfError | mfOKButton);

    case edSaveModify:
        va_start(arg, dialog);
        snprintf(buf, sizeof(buf), "%s has been modified. Save?", va_arg(arg, char *));
        va_end(arg);
        return tv_message_box(buf, mfInformation | mfYesNoCancel);

    case edSaveUntitled:
        return tv_message_box("Save untitled file?",
                              mfInformation | mfYesNoCancel);

    case edSaveAs: {
        va_start(arg, dialog);
        char *fname = va_arg(arg, char *);
        va_end(arg);
        TFileDialog *fd = (TFileDialog *)calloc(1, sizeof(TFileDialog));
        tfiledialog_init(fd, tv_sv("*.*"), tv_sv("Save file as"), fdOKButton, 101);
        return exec_dialog((TDialog *)fd, fname);
    }

    case edFind: {
        va_start(arg, dialog);
        char *findData = va_arg(arg, char *);
        va_end(arg);
        return exec_dialog(create_find_dialog(), findData);
    }

    case edSearchFailed:
        return tv_message_box("Search string not found.",
                              mfError | mfOKButton);

    case edReplace: {
        va_start(arg, dialog);
        char *replaceData = va_arg(arg, char *);
        va_end(arg);
        return exec_dialog(create_replace_dialog(), replaceData);
    }

    case edReplacePrompt: {
        /* Position dialog away from cursor */
        TRect r = tv_rect(0, 1, 40, 8);
        (void)r;
        return tv_message_box("Replace this occurence?",
                              mfYesNoCancel | mfInformation);
    }
    }

    return cmCancel;
}
