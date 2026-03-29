/*-----------------------------------------------------------*/
/* filename -        toutline.c                              */
/*                                                           */
/* function(s)                                               */
/*                   TNode and TOutlineViewer (C99)          */
/*-----------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* ---- TNode ---- */

TNode *tnode_create(const char *text, TNode *children, TNode *next, Boolean expanded)
{
    TNode *n = (TNode *)malloc(sizeof(TNode));
    if (!n) return NULL;
    n->text = tv_new_str(text);
    n->childList = children;
    n->next = next;
    n->expanded = expanded;
    return n;
}

void tnode_destroy(TNode *node)
{
    /* Recursive destroy - same as C++ disposeNode */
    toutlineviewer_dispose_node(node);
}

void toutlineviewer_dispose_node(TNode *node)
{
    if (!node) return;
    if (node->childList)
        toutlineviewer_dispose_node(node->childList);
    if (node->next)
        toutlineviewer_dispose_node(node->next);
    free((void *)node->text);
    free(node);
}

/* ---- Outline palette ---- */

/* cpOutlineViewer maps viewer indices 1-4 to window indices 6,7,3,8.
 * C++ has: cpOutlineViewer = "\x6\x7\x3\x8" */
static const uchar cpOutlineViewer[] = { 0x06, 0x07, 0x03, 0x08 };

/* ---- TNode accessor helpers ---- */

static Boolean outline_has_children(TNode *node)
{
    return node->childList != NULL ? True : False;
}

static Boolean outline_is_expanded(TNode *node)
{
    return node->expanded;
}

static TNode *outline_get_next(TNode *node)
{
    return node->next;
}

static TNode *outline_get_child(TNode *node, int i)
{
    TNode *p = node->childList;
    while (i > 0 && p != NULL) {
        i--;
        p = p->next;
    }
    return p;
}

static const char *outline_get_text(TNode *node)
{
    return node->text;
}

/* ---- Graph string building ----
 *
 * Builds the tree-line prefix for a node.
 * Uses CP437 box-drawing characters:
 *   0x20 = space (filler)
 *   0xB3 = vertical bar (level mark)
 *   0xC3 = tee (not last child)
 *   0xC0 = L-shape (last child)
 *   0xC4 = horizontal bar (end filler)
 *   '+' = retracted (has children, collapsed)
 */
char *toutlineviewer_get_graph(TOutlineViewer *self, int level, long lines, ushort flags)
{
    (void)self;
    static const char graphChars[] = " \xB3\xC3\xC0\xC4\xC4+\xC4";
    /* Indices into graphChars:
     * [0] = filler       (space)
     * [1] = level mark   (vertical bar)
     * [2] = end first (not last)  (tee)
     * [3] = end first (last)      (L-shape)
     * [4] = end filler   (horizontal)
     * [5] = end child    (horizontal) - not used with our endWidth
     * [6] = retracted    (+)
     * [7] = expanded     (horizontal)
     */

    int levWidth = 3;
    int endWidth = 3;

    Boolean expanded_f = (Boolean)((flags & ovExpanded) != 0);
    Boolean children_f = (Boolean)((flags & ovChildren) != 0);
    Boolean last_f     = (Boolean)((flags & ovLast) != 0);

    char *graph = (char *)malloc((size_t)(level * levWidth + endWidth + 1));
    if (!graph) return NULL;
    char *p = graph;

    /* Level marks */
    int lv = level;
    long ln = lines;
    while (lv > 0) {
        *p++ = (ln & 1) ? graphChars[1] : graphChars[0];
        memset(p, graphChars[0], (size_t)(levWidth - 1));
        p += levWidth - 1;
        ln >>= 1;
        lv--;
    }

    /* End graphic */
    int ew = endWidth;
    if (--ew > 0) {
        *p++ = last_f ? graphChars[3] : graphChars[2];
        if (--ew > 0) {
            if (--ew > 0) {
                memset(p, graphChars[4], (size_t)ew);
                p += ew;
            }
            *p++ = children_f ? graphChars[5] : graphChars[4];
        }
        *p++ = expanded_f ? graphChars[7] : graphChars[6];
    }
    *p = '\0';
    return graph;
}

/* ---- Traversal ---- */

static TNode *traverse_tree(TOutlineViewer *ov, TOutlineVisitor action, void *arg,
                            int *position, Boolean checkResult, TNode *cur,
                            int level, long lines, Boolean lastChild)
{
    ushort flags;
    Boolean children;
    TNode *ret;

    if (!cur) return NULL;

    children = outline_has_children(cur);
    flags = 0;
    if (lastChild)
        flags |= ovLast;
    if (children && outline_is_expanded(cur))
        flags |= ovChildren;
    if (!children || outline_is_expanded(cur))
        flags |= ovExpanded;

    (*position)++;

    Boolean result = action(ov, cur, level, *position, lines, flags, arg);
    if (checkResult && result)
        return cur;

    if (children && outline_is_expanded(cur)) {
        long childLines = lines;
        if (!lastChild)
            childLines |= 1L << level;
        TNode *child = outline_get_child(cur, 0);
        while (child) {
            TNode *next = outline_get_next(child);
            ret = traverse_tree(ov, action, arg, position, checkResult,
                                child, level + 1, childLines,
                                (Boolean)(next == NULL));
            child = next;
            if (ret) return ret;
        }
    }

    /* Handle multiple root-level siblings */
    if (cur == ov->root) {
        TNode *next = cur;
        while ((next = outline_get_next(next)) != NULL) {
            ret = traverse_tree(ov, action, arg, position, checkResult,
                                next, level, lines,
                                (Boolean)(outline_get_next(next) == NULL));
            if (ret) return ret;
        }
    }

    return NULL;
}

static TNode *iterate(TOutlineViewer *ov, TOutlineVisitor action, void *arg, Boolean checkResult)
{
    int position = -1;
    if (ov->root)
        return traverse_tree(ov, action, arg, &position, checkResult,
                             ov->root, 0, 0,
                             (Boolean)(outline_get_next(ov->root) == NULL));
    return NULL;
}

TNode *toutlineviewer_first_that(TOutlineViewer *self, TOutlineVisitor test, void *arg)
{
    return iterate(self, test, arg, True);
}

TNode *toutlineviewer_for_each(TOutlineViewer *self, TOutlineVisitor action, void *arg)
{
    return iterate(self, action, arg, False);
}

/* ---- getNode helper ---- */

static int gn_target_pos;

static Boolean is_node_at_pos(TOutlineViewer *ov, TNode *cur, int level,
                              int position, long lines, ushort flags, void *arg)
{
    (void)ov; (void)cur; (void)level; (void)lines; (void)flags; (void)arg;
    return (Boolean)(gn_target_pos == position);
}

TNode *toutlineviewer_get_node(TOutlineViewer *self, int i)
{
    gn_target_pos = i;
    return toutlineviewer_first_that(self, is_node_at_pos, NULL);
}

/* ---- Adjust (expand/collapse) ---- */

void toutlineviewer_adjust(TOutlineViewer *self, TNode *node, Boolean expand)
{
    (void)self;
    node->expanded = expand;
}

/* ---- Expand all ---- */

void toutlineviewer_expand_all(TOutlineViewer *self, TNode *node)
{
    if (outline_has_children(node)) {
        toutlineviewer_adjust(self, node, True);
        TNode *child = node->childList;
        while (child) {
            toutlineviewer_expand_all(self, child);
            child = child->next;
        }
    }
}

/* ---- Update limits ---- */

static int update_count;
static int update_max_x;

static Boolean count_node(TOutlineViewer *ov, TNode *p, int level,
                          int position, long lines, ushort flags, void *arg)
{
    (void)position; (void)arg;
    update_count++;
    char *graph = toutlineviewer_get_graph(ov, level, lines, flags);
    int len = tv_strwidth(tv_sv(outline_get_text(p)));
    if (graph) {
        len += tv_strwidth(tv_sv(graph));
        free(graph);
    }
    if (update_max_x < len)
        update_max_x = len;
    return False;
}

/* adjustFocus - clamp focus to valid range and scroll if needed */
static void adjust_focus(TOutlineViewer *self, int newFocus)
{
    if (newFocus < 0)
        newFocus = 0;
    else if (newFocus >= self->scroller.limit.y)
        newFocus = self->scroller.limit.y - 1;
    if (newFocus < 0) newFocus = 0;

    if (self->foc != newFocus)
        toutlineviewer_focused(self, newFocus);

    if (newFocus < self->scroller.delta.y)
        tscroller_scroll_to(&self->scroller, self->scroller.delta.x, newFocus);
    else if ((newFocus - self->scroller.view.size.y) >= self->scroller.delta.y)
        tscroller_scroll_to(&self->scroller, self->scroller.delta.x,
                            newFocus - self->scroller.view.size.y + 1);
}

void toutlineviewer_update(TOutlineViewer *self)
{
    update_count = 0;
    update_max_x = 0;
    toutlineviewer_first_that(self, count_node, NULL);
    tscroller_set_limit(&self->scroller, update_max_x, update_count);
    adjust_focus(self, self->foc);
}

/* ---- Draw ---- */

static TDrawBuffer *draw_buf;
static int draw_last_pos;

static Boolean draw_tree(TOutlineViewer *ov, TNode *cur, int level,
                         int position, long lines, ushort flags, void *arg)
{
    (void)arg;
    TDrawBuffer *dBuf = draw_buf;
    TAttrPair color;
    int x;

    if (position >= ov->scroller.delta.y) {
        if (position >= ov->scroller.delta.y + ov->scroller.view.size.y)
            return True;

        /* Match C++ 3-mode color logic:
         * 1. Focused item + view focused: getColor(0x0202) = reverse video
         * 2. Selected item + view unfocused: getColor(0x0303) = distinct color
         * 3. Normal: getColor(0x0401) = lo=normal fill, hi=collapsed-text */
        if (position == ov->foc && (ov->scroller.view.state & sfFocused) != 0) {
            /* Focused + view active: both lo and hi = palette 2 */
            color.lo = tview_map_color(&ov->scroller.view, 2);
            color.hi = tview_map_color(&ov->scroller.view, 2);
        } else if (position == ov->foc) {
            /* Selected but view not focused: both lo and hi = palette 3 */
            color.lo = tview_map_color(&ov->scroller.view, 3);
            color.hi = tview_map_color(&ov->scroller.view, 3);
        } else {
            /* Normal: lo=palette 1 (fill), hi=palette 4 (collapsed text) */
            color.lo = tview_map_color(&ov->scroller.view, 1);
            color.hi = tview_map_color(&ov->scroller.view, 4);
        }

        /* Text color: expanded nodes use color.lo, collapsed use color.hi
         * Matches C++: (flags & ovExpanded) ? color : (color >> 8) */
        TColorAttr textColor = (flags & ovExpanded) ? color.lo : color.hi;

        /* Fill entire row with lo color */
        tdrawbuffer_move_char(dBuf, 0, ' ', color.lo, (ushort)ov->scroller.view.size.x);

        /* Draw graph (tree lines) with lo color */
        char *graph = toutlineviewer_get_graph(ov, level, lines, flags);
        if (graph) {
            int graphWidth = tv_strwidth(tv_sv(graph));
            x = graphWidth - ov->scroller.delta.x;
            if (x > 0)
                tdrawbuffer_move_str(dBuf, 0, tv_sv(graph), color.lo,
                                    (ushort)0xFFFF, (ushort)ov->scroller.delta.x);
            free(graph);
        } else {
            x = 0;
        }

        /* Draw text with textColor */
        const char *text = outline_get_text(cur);
        if (text) {
            int xpos = tv_max(0, x);
            int sindent = tv_max(0, -x);
            tdrawbuffer_move_str(dBuf, (ushort)xpos, tv_sv(text), textColor,
                                (ushort)0xFFFF, (ushort)sindent);
        }

        tview_write_line(&ov->scroller.view, 0,
                         (short)(position - ov->scroller.delta.y),
                         (short)ov->scroller.view.size.x, 1, dBuf->data);
        draw_last_pos = position;
    }
    return False;
}

void toutlineviewer_draw(TOutlineViewer *self)
{
    TDrawBuffer dBuf;
    tdrawbuffer_init(&dBuf);
    draw_buf = &dBuf;
    draw_last_pos = -1;

    TColorAttr nrmColor = tview_map_color(&self->scroller.view, 1);

    toutlineviewer_first_that(self, draw_tree, NULL);

    /* Fill remaining lines with spaces */
    int filledRows = draw_last_pos - self->scroller.delta.y + 1;
    if (filledRows < 0) filledRows = 0;
    if (filledRows < self->scroller.view.size.y) {
        tdrawbuffer_move_char(&dBuf, 0, ' ', nrmColor, (ushort)self->scroller.view.size.x);
        tview_write_line(&self->scroller.view, 0, (short)filledRows,
                         (short)self->scroller.view.size.x,
                         (short)(self->scroller.view.size.y - filledRows),
                         dBuf.data);
    }

    tdrawbuffer_destroy(&dBuf);
}

/* ---- Focus / Selection callbacks ---- */

void toutlineviewer_focused(TOutlineViewer *self, int i)
{
    self->foc = i;
}

void toutlineviewer_selected(TOutlineViewer *self, int i)
{
    (void)self; (void)i;
    /* Default: do nothing. Subclass (TDirOutline) overrides via vtable */
}

/* ---- Handle event ---- */

/* Helper struct to store isFocused result */
static long foc_lines;
static ushort foc_flags;
static int foc_level;

static Boolean is_focused(TOutlineViewer *ov, TNode *cur, int level,
                          int position, long lines, ushort flags, void *arg)
{
    (void)cur; (void)arg;
    if (position == ov->foc) {
        foc_level = level;
        foc_lines = lines;
        foc_flags = flags;
        return True;
    }
    return False;
}

void toutlineviewer_handle_event(TOutlineViewer *self, TEvent *event)
{
    const int mouseAutoToSkip = 3;
    TPoint mouse;
    TNode *cur;
    int newFocus = 0;
    int count;
    uchar dragged;

    tscroller_handle_event(&self->scroller, event);

    switch (event->what) {
    case evMouseDown:
        count = 0;
        dragged = 0;
        newFocus = self->foc;
        do {
            if (dragged < 2)
                dragged++;
            mouse = tview_make_local(&self->scroller.view, event->mouse.where);
            if (tview_mouse_in_view(&self->scroller.view, event->mouse.where)) {
                int i = self->scroller.delta.y + mouse.y;
                newFocus = (i < self->scroller.limit.y) ? i : self->foc;
            } else {
                if (event->what == evMouseAuto)
                    count++;
                if (count == mouseAutoToSkip) {
                    count = 0;
                    if (mouse.y < 0) newFocus--;
                    if (mouse.y >= self->scroller.view.size.y) newFocus++;
                }
            }
            if (self->foc != newFocus) {
                adjust_focus(self, newFocus);
                tview_draw_view(&self->scroller.view);
            }
        } while (tview_mouse_event(&self->scroller.view, event,
                                    (ushort)(evMouseMove | evMouseAuto)));

        if (event->mouse.eventFlags & meDoubleClick) {
            toutlineviewer_selected(self, self->foc);
        } else {
            if (dragged < 2 && (cur = toutlineviewer_first_that(self, is_focused, NULL)) != NULL) {
                char *graph = toutlineviewer_get_graph(self, foc_level, foc_lines, foc_flags);
                if (graph) {
                    if (mouse.x < tv_strwidth(tv_sv(graph))) {
                        toutlineviewer_adjust(self, cur,
                                              (Boolean)(!outline_is_expanded(cur)));
                        toutlineviewer_update(self);
                        tview_draw_view(&self->scroller.view);
                    }
                    free(graph);
                }
            }
        }
        break;

    case evKeyDown:
        newFocus = self->foc;
        switch (tv_ctrl_to_arrow(event->keyDown.keyCode)) {
        case kbUp:
            newFocus--;
            break;
        case kbDown:
            newFocus++;
            break;
        case kbLeft:
            /* Collapse current node */
            cur = toutlineviewer_get_node(self, newFocus);
            if (cur && outline_has_children(cur) && outline_is_expanded(cur)) {
                toutlineviewer_adjust(self, cur, False);
                toutlineviewer_update(self);
            } else {
                newFocus--;
            }
            break;
        case kbRight:
            /* Expand current node */
            cur = toutlineviewer_get_node(self, newFocus);
            if (cur && outline_has_children(cur) && !outline_is_expanded(cur)) {
                toutlineviewer_adjust(self, cur, True);
                toutlineviewer_update(self);
            } else {
                newFocus++;
            }
            break;
        case kbPgDn:
            newFocus += self->scroller.view.size.y - 1;
            break;
        case kbPgUp:
            newFocus -= self->scroller.view.size.y - 1;
            break;
        case kbHome:
            newFocus = self->scroller.delta.y;
            break;
        case kbEnd:
            newFocus = self->scroller.delta.y + self->scroller.view.size.y - 1;
            break;
        case kbCtrlPgUp:
            newFocus = 0;
            break;
        case kbCtrlPgDn:
            newFocus = self->scroller.limit.y - 1;
            break;
        case kbEnter:
            toutlineviewer_selected(self, newFocus);
            break;
        default: {
            uchar code = event->keyDown.charScan.charCode;
            switch (code) {
            case '-':
            case '+':
                cur = toutlineviewer_get_node(self, newFocus);
                if (cur)
                    toutlineviewer_adjust(self, cur, (Boolean)(code == '+'));
                break;
            case '*':
                cur = toutlineviewer_get_node(self, newFocus);
                if (cur)
                    toutlineviewer_expand_all(self, cur);
                break;
            default:
                return; /* don't clear event */
            }
            toutlineviewer_update(self);
            break;
        }
        }
        event->what = evNothing;
        adjust_focus(self, newFocus);
        tview_draw_view(&self->scroller.view);
        break;
    }
}

/* ---- setState ---- */

void toutlineviewer_set_state(TOutlineViewer *self, ushort aState, Boolean enable)
{
    tscroller_set_state(&self->scroller, aState, enable);
    if ((aState & sfFocused) != 0)
        tview_draw_view(&self->scroller.view);
}

/* ---- Init / Destroy ---- */

/* Forward declaration of vtable setup */
void toutlineviewer_set_vtable(TOutlineViewer *self);

void toutlineviewer_init(TOutlineViewer *self, TRect bounds,
                         TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                         TNode *aRoot)
{
    tscroller_init(&self->scroller, bounds, aHScrollBar, aVScrollBar);
    self->scroller.view.palette = cpOutlineViewer;
    self->scroller.view.paletteLen = sizeof(cpOutlineViewer);
    self->scroller.view.growMode = gfGrowHiX | gfGrowHiY;
    self->foc = 0;
    self->root = aRoot;

    toutlineviewer_set_vtable(self);
    toutlineviewer_update(self);
}

void toutlineviewer_destroy(TOutlineViewer *self)
{
    if (self->root) {
        toutlineviewer_dispose_node(self->root);
        self->root = NULL;
    }
    tscroller_destroy(&self->scroller);
}

/* ---- VTable ---- */

static void ov_draw_impl(TView *self) {
    toutlineviewer_draw((TOutlineViewer *)self);
}
static void ov_handle_event_impl(TView *self, TEvent *e) {
    toutlineviewer_handle_event((TOutlineViewer *)self, e);
}
static void ov_set_state_impl(TView *self, ushort s, Boolean e) {
    toutlineviewer_set_state((TOutlineViewer *)self, s, e);
}
static void ov_destroy_impl(TObject *self) {
    toutlineviewer_destroy((TOutlineViewer *)self);
}

/* We need the full vtable structure to support proper dispatch */
extern TColorAttr tview_map_color(TView *self, uchar index);
extern void tview_shut_down(TView *self);

static void ov_change_bounds_default(TView *self, TRect bounds) {
    tscroller_change_bounds(&((TOutlineViewer *)self)->scroller, bounds);
}

static ushort ov_get_help_ctx_default(TView *self) {
    return self->helpCtx;
}

static Boolean ov_valid_default(TView *self, ushort command) {
    (void)self; (void)command;
    return True;
}

static void ov_get_event_default(TView *self, TEvent *event) {
    if (self->owner != NULL) {
        TGroup *grp = (TGroup *)self->owner;
        tgroup_get_event(grp, event);
    }
}

static void ov_put_event_default(TView *self, TEvent *event) {
    if (self->owner != NULL)
        tgroup_put_event((TGroup *)self->owner, event);
}

static void *ov_get_message_default(TView *self, ushort what, ushort command, void *infoPtr) {
    (void)self; (void)what; (void)command; (void)infoPtr;
    return NULL;
}

static void ov_size_limits_default(TView *self, TPoint *minP, TPoint *maxP) {
    tview_size_limits(self, minP, maxP);
}

static const TViewVTable toutlineviewer_vtable = {
    { ov_destroy_impl },
    ov_handle_event_impl,
    ov_draw_impl,
    ov_set_state_impl,
    tview_map_color,
    ov_change_bounds_default,
    tview_shut_down,
    ov_get_help_ctx_default,
    ov_valid_default,
    ov_get_event_default,
    ov_put_event_default,
    ov_get_message_default,
    ov_size_limits_default
};

void toutlineviewer_set_vtable(TOutlineViewer *self)
{
    self->scroller.view.base.vtable = (const TObjectVTable *)&toutlineviewer_vtable;
}
