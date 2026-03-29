/*------------------------------------------------------------*/
/* filename - stubs.c                                        */
/*                                                           */
/* Stub functions for streaming/registration (nm*.cpp) and   */
/* streaming save/restore (s*.cpp) files.                    */
/* These are not needed for basic TV functionality.          */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

/*
 * In the original Turbo Vision, nm*.cpp files define static
 * registration objects that register class names for the
 * object streaming system. The s*.cpp files implement
 * store/read methods for streaming.
 *
 * Since the C99 version doesn't use object streaming,
 * these are all empty stubs.
 */

/* ---- Registration name stubs (from nm*.cpp) ---- */

/* nmview.cpp */     const char *const tv_name_TView = "TView";
/* nmgroup.cpp */    const char *const tv_name_TGroup = "TGroup";
/* nmwindow.cpp */   const char *const tv_name_TWindow = "TWindow";
/* nmframe.cpp */    const char *const tv_name_TFrame = "TFrame";

/* nmbutton.cpp */   /* TButton registration - not needed */
/* nmbkgrnd.cpp */   /* TBackground registration - not needed */
/* nmchkbox.cpp */   /* TCheckBoxes registration - not needed */
/* nmchdrdl.cpp */   /* TChDirDialog registration - not needed */
/* nmclustr.cpp */   /* TCluster registration - not needed */
/* nmclrsel.cpp */   /* TColorSelector etc registration - not needed */
/* nmcollct.cpp */   /* TCollection registration - not needed */
/* nmdialog.cpp */   /* TDialog registration - not needed */
/* nmdirbox.cpp */   /* TDirListBox registration - not needed */
/* nmdircol.cpp */   /* TDirCollection registration - not needed */
/* nmdsktop.cpp */   /* TDeskTop registration - not needed */
/* nmeditor.cpp */   /* TEditor registration - not needed */
/* nmfilcol.cpp */   /* TFileCollection registration - not needed */
/* nmfildlg.cpp */   /* TFileDialog registration - not needed */
/* nmfillst.cpp */   /* TFileList registration - not needed */
/* nmhist.cpp */     /* THistory registration - not needed */
/* nminptln.cpp */   /* TInputLine registration - not needed */
/* nmlabel.cpp */    /* TLabel registration - not needed */
/* nmlstbox.cpp */   /* TListBox registration - not needed */
/* nmlstvwr.cpp */   /* TListViewer registration - not needed */
/* nmmnubar.cpp */   /* TMenuBar registration - not needed */
/* nmmnubox.cpp */   /* TMenuBox registration - not needed */
/* nmmnupop.cpp */   /* TMenuPopup registration - not needed */
/* nmmnuvw.cpp */    /* TMenuView registration - not needed */
/* nmmulchk.cpp */   /* TMultiCheckBoxes registration - not needed */
/* nmoutlin.cpp */   /* TOutline registration - not needed */
/* nmprmtxt.cpp */   /* TParamText registration - not needed */
/* nmrbtns.cpp */    /* TRadioButtons registration - not needed */
/* nmrescol.cpp */   /* TResourceCollection registration - not needed */
/* nmscoll.cpp */    /* TSortedCollection registration - not needed */
/* nmscrbar.cpp */   /* TScrollBar registration - not needed */
/* nmscroll.cpp */   /* TScroller registration - not needed */
/* nmstctxt.cpp */   /* TStaticText registration - not needed */
/* nmstddlg.cpp */   /* TFileInputLine etc registration - not needed */
/* nmstline.cpp */   /* TStatusLine registration - not needed */
/* nmstrlst.cpp */   /* TStringList registration - not needed */
/* nmstrcol.cpp */   /* TStringCollection registration - not needed */
/* nmvalida.cpp */   /* TValidator registration - not needed */

/* ---- Streaming store/read stubs (from s*.cpp) ---- */

/* sview.cpp */      /* TView::read/write - not needed */
/* sgroup.cpp */     /* TGroup::read/write - not needed */
/* swindow.cpp */    /* TWindow::read/write - not needed */
/* sframe.cpp */     /* TFrame::read/write - not needed */
/* sbutton.cpp */    /* TButton::read/write - not needed */
/* sbkgrnd.cpp */    /* TBackground::read/write - not needed */
/* scheckbo.cpp */   /* TCheckBoxes::read/write - not needed */
/* schdrdlg.cpp */   /* TChDirDialog::read/write - not needed */
/* scluster.cpp */   /* TCluster::read/write - not needed */
/* sclrsel.cpp */    /* TColorSelector::read/write - not needed */
/* sdialog.cpp */    /* TDialog::read/write - not needed */
/* sdirlist.cpp */   /* TDirListBox::read/write - not needed */
/* sdircoll.cpp */   /* TDirCollection::read/write - not needed */
/* sdesktop.cpp */   /* TDeskTop::read/write - not needed */
/* seditors.cpp */   /* TEditor::read/write - not needed */
/* sfilcoll.cpp */   /* TFileCollection::read/write - not needed */
/* sfildlg.cpp */    /* TFileDialog::read/write - not needed */
/* sfilelst.cpp */   /* TFileList::read/write - not needed */
/* sfinputl.cpp */   /* TFileInputLine::read/write - not needed */
/* sfinfpne.cpp */   /* TFilteredInputLine::read/write - not needed */
/* shistory.cpp */   /* THistory::read/write - not needed */
/* sinputli.cpp */   /* TInputLine::read/write - not needed */
/* slabel.cpp */     /* TLabel::read/write - not needed */
/* slistbox.cpp */   /* TListBox::read/write - not needed */
/* slstview.cpp */   /* TListViewer::read/write - not needed */
/* smenubar.cpp */   /* TMenuBar::read/write - not needed */
/* smenubox.cpp */   /* TMenuBox::read/write - not needed */
/* smenupop.cpp */   /* TMenuPopup::read/write - not needed */
/* smnuview.cpp */   /* TMenuView::read/write - not needed */
/* smulchkb.cpp */   /* TMultiCheckBoxes::read/write - not needed */
/* soutline.cpp */   /* TOutline::read/write - not needed */
/* sparamte.cpp */   /* TParamText::read/write - not needed */
/* sradiobu.cpp */   /* TRadioButtons::read/write - not needed */
/* srescoll.cpp */   /* TResourceCollection::read/write - not needed */
/* sscrlbar.cpp */   /* TScrollBar::read/write - not needed */
/* sscrolle.cpp */   /* TScroller::read/write - not needed */
/* sstatict.cpp */   /* TStaticText::read/write - not needed */
/* sstrcoll.cpp */   /* TStringCollection::read/write - not needed */
/* sstatusl.cpp */   /* TStatusLine::read/write - not needed */
/* sstrlst.cpp */    /* TStringList::read/write - not needed */
/* stddlg.cpp */     /* Standard dialog streaming - not needed */
/* strmstat.cpp */   /* Stream state - not needed */
/* svalid.cpp */     /* TValidator::read/write - not needed */

/* ---- Other stubs ---- */

/* tobjstrm.cpp - object stream implementation: not needed */
/* tresfile.cpp - resource file: not needed */
/* tstrlist.cpp - string list streaming: not needed */
/* new.cpp - custom new/delete: not needed in C99 */
/* newstr.cpp - newStr is in dialogs module */
/* help.cpp / helpbase.cpp - help system: not needed for basic functionality */
/* tvalidat.cpp - validators: not needed for basic functionality */
/* toutline.cpp - outline viewer: not needed for basic functionality */
/* tparamte.cpp - parameterized text: not needed for basic functionality */
