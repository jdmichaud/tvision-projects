/* ------------------------------------------------------------------------*/
/*                                                                         */
/*   OUTLINE.H                                                             */
/*                                                                         */
/*   defines the types TNode, TOutlineViewer, and TOutline (C99).          */
/*                                                                         */
/* ------------------------------------------------------------------------*/

#ifndef TVISION_OUTLINE_H
#define TVISION_OUTLINE_H

#include <tvision/ttypes.h>
#include <tvision/dialogs.h>

/* Outline flags used by the traversal callback */
enum {
    ovExpanded = 0x01,
    ovChildren = 0x02,
    ovLast     = 0x04
};

/* Command sent when an outline item is selected */
enum {
    cmOutlineItemSelected = 301
};

/* ---- TNode ---- */

typedef struct TNode {
    struct TNode *next;
    const char *text;
    struct TNode *childList;
    Boolean expanded;
} TNode;

TNode *tnode_create(const char *text, TNode *children, TNode *next, Boolean expanded);
void tnode_destroy(TNode *node); /* recursive destroy of node, its children, and its next chain */

/* ---- TOutlineViewer ---- */

/* Forward declaration */
typedef struct TOutlineViewer TOutlineViewer;

/* Callback type for traverse functions */
typedef Boolean (*TOutlineVisitor)(TOutlineViewer *ov, TNode *cur,
                                   int level, int position,
                                   long lines, ushort flags, void *arg);

/*
 * TOutlineViewer - a scrollable tree viewer.
 *
 * Inherits from TScroller (first member). Uses a TNode tree as data.
 * For our C99 simplified version, we combine TOutlineViewer + TOutline
 * into one struct (since the concrete data is always TNode).
 *
 * Palette layout:
 *   1 = Normal color
 *   2 = Focus color
 *   3 = Select color
 *   4 = Not expanded color
 */
struct TOutlineViewer {
    TScroller scroller;  /* base - must be first */
    TNode *root;         /* root node of the tree */
    int foc;             /* focused item index */
};

/* Initialize / Destroy */
void toutlineviewer_init(TOutlineViewer *self, TRect bounds,
                         TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                         TNode *aRoot);
void toutlineviewer_destroy(TOutlineViewer *self);

/* Drawing */
void toutlineviewer_draw(TOutlineViewer *self);

/* Event handling */
void toutlineviewer_handle_event(TOutlineViewer *self, TEvent *event);

/* State */
void toutlineviewer_set_state(TOutlineViewer *self, ushort aState, Boolean enable);

/* Update the scroll limits (call after data changes) */
void toutlineviewer_update(TOutlineViewer *self);

/* Get the node at display position i */
TNode *toutlineviewer_get_node(TOutlineViewer *self, int i);

/* Toggle expand/collapse */
void toutlineviewer_adjust(TOutlineViewer *self, TNode *node, Boolean expand);

/* Expand all children recursively */
void toutlineviewer_expand_all(TOutlineViewer *self, TNode *node);

/* Traversal: call visitor for each visible node; stops if visitor returns True */
TNode *toutlineviewer_first_that(TOutlineViewer *self, TOutlineVisitor test, void *arg);
TNode *toutlineviewer_for_each(TOutlineViewer *self, TOutlineVisitor action, void *arg);

/* Build the graph prefix string for a node.
 * Caller must free() the returned string. */
char *toutlineviewer_get_graph(TOutlineViewer *self, int level, long lines, ushort flags);

/* Called when focus changes (can be overridden via function pointer) */
void toutlineviewer_focused(TOutlineViewer *self, int i);

/* Called when an item is selected (double-click or Enter) */
void toutlineviewer_selected(TOutlineViewer *self, int i);

/* Dispose an entire node tree recursively */
void toutlineviewer_dispose_node(TNode *node);

/* Install vtable for TOutlineViewer */
void toutlineviewer_set_vtable(TOutlineViewer *self);

/* Callback that can be set to override the focused() behavior.
 * If non-NULL, called instead of the default focused(). */
typedef void (*TOutlineFocusedFunc)(TOutlineViewer *self, int i);

/* Extended outline viewer with callbacks for overriding behavior */
typedef struct TOutlineViewerEx {
    TOutlineViewer base;
    TOutlineFocusedFunc onFocused;  /* custom focused callback */
} TOutlineViewerEx;

#endif /* TVISION_OUTLINE_H */
