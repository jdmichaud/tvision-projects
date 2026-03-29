/*---------------------------------------------------------*/
/*   Evntview.c : TEventViewer implementation (C99)        */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "tvcmds.h"
#include "evntview.h"

static const char * const teventviewer_titles[2] = {
    "Event Viewer",
    "Event Viewer (Stopped)"
};

/*
 * TEventViewer vtable overrides
 */
static void teventviewer_destroy_impl(TObject *obj)
{
    teventviewer_destroy((TEventViewer *)obj);
    twindow_destroy(&((TEventViewer *)obj)->base);
}

static void teventviewer_handle_event_impl(TView *self, TEvent *event)
{
    teventviewer_handle_event((TEventViewer *)self, event);
}

static TGroupVTable teventviewer_vtable;

static void teventviewer_set_vtable(TEventViewer *self)
{
    if (teventviewer_vtable.base.base.destroy == NULL) {
        memcpy(&teventviewer_vtable, self->base.group.view.base.vtable, sizeof(TGroupVTable));
        teventviewer_vtable.base.base.destroy = teventviewer_destroy_impl;
        teventviewer_vtable.base.handleEvent = teventviewer_handle_event_impl;
    }
    self->base.group.view.base.vtable = (const TObjectVTable *)&teventviewer_vtable;
}

TEventViewer *teventviewer_init(TEventViewer *self, const TRect *bounds,
                                unsigned short aBufSize)
{
    TRect ir;

    if (!self) return NULL;

    twindow_init(&self->base, *bounds, NULL, wnNoNumber);
    teventviewer_set_vtable(self);
    self->base.group.view.eventMask |= evBroadcast;

    self->stopped = 0;
    self->eventCount = 0;
    self->bufSize = aBufSize;

    /* Set the title */
    free((char *)self->base.title);
    self->base.title = tv_new_str(teventviewer_titles[0]);

    self->scrollBar = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    ir = tview_get_extent(&self->base.group.view);
    {
        TRect sbr = tv_rect(ir.b.x - 1, ir.a.y + 1, ir.b.x, ir.b.y - 1);
        tscrollbar_init(self->scrollBar, sbr);
        self->scrollBar->view.options |= sbHandleKeyboard;
        self->scrollBar->view.growMode = gfGrowLoX | gfGrowHiX | gfGrowHiY;
        tgroup_insert(&self->base.group, (TView *)self->scrollBar);
    }

    ir = tview_get_extent(&self->base.group.view);
    tv_rect_grow(&ir, -1, -1);
    self->interior = (TTerminal *)calloc(1, sizeof(TTerminal));
    tterminal_init(self->interior, ir, NULL, self->scrollBar, self->bufSize);
    tgroup_insert(&self->base.group, (TView *)self->interior);

    return self;
}

void teventviewer_destroy(TEventViewer *self)
{
    /* title is dynamically allocated now */
    self->interior = NULL;
    self->scrollBar = NULL;
}

void teventviewer_toggle(TEventViewer *self)
{
    self->stopped = !self->stopped;
    free((char *)self->base.title);
    self->base.title = tv_new_str(teventviewer_titles[self->stopped ? 1 : 0]);
    if (self->base.frame)
        tview_draw_view((TView *)self->base.frame);
}

static void print_mouse_event(char *buf, size_t bufsize, const TEvent *ev)
{
    snprintf(buf, bufsize,
        "  .mouse = {\n"
        "    .where = {%d, %d},\n"
        "    .buttons = 0x%04x,\n"
        "    .wheel = 0x%04x\n"
        "  }\n",
        ev->mouse.where.x, ev->mouse.where.y,
        ev->mouse.buttons, ev->mouse.wheel);
}

static void print_key_event(char *buf, size_t bufsize, const TEvent *ev)
{
    char ch = ev->keyDown.charScan.charCode;
    if (ch >= 32 && ch < 127) {
        snprintf(buf, bufsize,
            "  .keyDown = {\n"
            "    .keyCode = 0x%04x,\n"
            "    .charCode = %d ('%c'),\n"
            "    .scanCode = %d\n"
            "  }\n",
            ev->keyDown.keyCode,
            (int)(unsigned char)ch, ch,
            (int)(unsigned char)ev->keyDown.charScan.scanCode);
    } else {
        snprintf(buf, bufsize,
            "  .keyDown = {\n"
            "    .keyCode = 0x%04x,\n"
            "    .charCode = %d,\n"
            "    .scanCode = %d\n"
            "  }\n",
            ev->keyDown.keyCode,
            (int)(unsigned char)ch,
            (int)(unsigned char)ev->keyDown.charScan.scanCode);
    }
}

static void print_command_event(char *buf, size_t bufsize, const TEvent *ev)
{
    snprintf(buf, bufsize,
        "  .message = {\n"
        "    .command = %d\n"
        "  }\n",
        ev->message.command);
}

void teventviewer_print(TEventViewer *self, const TEvent *ev)
{
    if (ev->what == evNothing || self->stopped || !self->interior)
        return;

    self->eventCount++;

    char header[64];
    snprintf(header, sizeof(header), "Event #%zu {\n", self->eventCount);

    char whatStr[64];
    snprintf(whatStr, sizeof(whatStr), "  .what = 0x%04x,\n", ev->what);

    char body[512];
    body[0] = '\0';
    if (ev->what & evMouse)
        print_mouse_event(body, sizeof(body), ev);
    else if (ev->what & evKeyboard)
        print_key_event(body, sizeof(body), ev);
    else if (ev->what & evCommand)
        print_command_event(body, sizeof(body), ev);

    tterminal_write_str(self->interior, header);
    tterminal_write_str(self->interior, whatStr);
    if (body[0] != '\0')
        tterminal_write_str(self->interior, body);
    tterminal_write_str(self->interior, "}\n");
}

void teventviewer_handle_event(TEventViewer *self, TEvent *ev)
{
    twindow_handle_event(&self->base, ev);
    if (ev->what == evBroadcast && ev->message.command == cmFndEventView) {
        ev->what = evNothing;
    }
}
