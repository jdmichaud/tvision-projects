/*------------------------------------------------------------*/
/*   Calc.c: TCalcDisplay and TCalculator (C99)               */
/*------------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <math.h>

#include "calc.h"

static double tcalcdisplay_get_display(TCalcDisplay *self)
{
    return atof(self->number);
}

/*
 * TCalcDisplay vtable overrides
 */
static void tcalcdisplay_destroy_impl(TObject *obj)
{
    tcalcdisplay_destroy((TCalcDisplay *)obj);
}

static void tcalcdisplay_draw_impl(TView *self)
{
    tcalcdisplay_draw((TCalcDisplay *)self);
}

static void tcalcdisplay_handle_event_impl(TView *self, TEvent *event)
{
    tcalcdisplay_handle_event((TCalcDisplay *)self, event);
}

static TViewVTable tcalcdisplay_vtable;

static void tcalcdisplay_set_vtable(TCalcDisplay *self)
{
    if (tcalcdisplay_vtable.base.destroy == NULL) {
        memcpy(&tcalcdisplay_vtable, self->base.base.vtable, sizeof(TViewVTable));
        tcalcdisplay_vtable.base.destroy = tcalcdisplay_destroy_impl;
        tcalcdisplay_vtable.draw = tcalcdisplay_draw_impl;
        tcalcdisplay_vtable.handleEvent = tcalcdisplay_handle_event_impl;
    }
    self->base.base.vtable = (const TObjectVTable *)&tcalcdisplay_vtable;
}

TCalcDisplay *tcalcdisplay_init(TCalcDisplay *self, TRect *r)
{
    if (!self) return NULL;
    tview_init(&self->base, *r);
    tcalcdisplay_set_vtable(self);
    self->base.options |= ofSelectable;
    self->base.eventMask = (evKeyboard | evBroadcast);
    self->number = (char *)malloc(DISPLAYLEN);
    tcalcdisplay_clear(self);
    return self;
}

void tcalcdisplay_destroy(TCalcDisplay *self)
{
    free(self->number);
    self->number = NULL;
}

void tcalcdisplay_handle_event(TCalcDisplay *self, TEvent *event)
{
    tview_handle_event(&self->base, event);
    switch (event->what) {
    case evKeyboard:
        tcalcdisplay_calc_key(self, event->keyDown.charScan.charCode);
        event->what = evNothing;
        break;
    case evBroadcast:
        if (event->message.command == cmCalcButton) {
            TButton *btn = (TButton *)event->message.infoPtr;
            tcalcdisplay_calc_key(self, (unsigned char)btn->title[0]);
            event->what = evNothing;
        }
        break;
    }
}

void tcalcdisplay_draw(TCalcDisplay *self)
{
    TDrawBuffer buf;
    TColorAttr color = tview_map_color(&self->base, 1);
    short i = (short)(self->base.size.x - (short)strlen(self->number) - 2);

    tdrawbuffer_init(&buf);
    tdrawbuffer_move_char(&buf, 0, ' ', color, (ushort)self->base.size.x);
    tdrawbuffer_move_char(&buf, (ushort)i, self->sign, color, 1);
    tdrawbuffer_move_str(&buf, (ushort)(i + 1), tv_sv(self->number), color, 0, 0);
    tview_write_line(&self->base, 0, 0, (short)self->base.size.x, 1, buf.data);
    tdrawbuffer_destroy(&buf);
}

void tcalcdisplay_error(TCalcDisplay *self)
{
    self->status = csError;
    strcpy(self->number, "Error");
    self->sign = ' ';
}

void tcalcdisplay_clear(TCalcDisplay *self)
{
    self->status = csFirst;
    strcpy(self->number, "0");
    self->sign = ' ';
    self->operate = '=';
    self->operand = 0;
}

void tcalcdisplay_set_display(TCalcDisplay *self, double r)
{
    int len;
    char str[64];

    if (r < 0.0) {
        self->sign = '-';
        snprintf(str, sizeof(str), "%g", -r);
    } else {
        snprintf(str, sizeof(str), "%g", r);
        self->sign = ' ';
    }

    len = (int)strlen(str) - 1;
    if (len > DISPLAYLEN)
        tcalcdisplay_error(self);
    else
        strcpy(self->number, str);
}

void tcalcdisplay_check_first(TCalcDisplay *self)
{
    if (self->status == csFirst) {
        self->status = csValid;
        strcpy(self->number, "0");
        self->sign = ' ';
    }
}

void tcalcdisplay_calc_key(TCalcDisplay *self, unsigned char key)
{
    char stub[2] = " ";
    double r;

    key = (unsigned char)toupper(key);
    if (self->status == csError && key != 'C')
        key = ' ';

    switch (key) {
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        tcalcdisplay_check_first(self);
        if (strlen(self->number) < 15) {
            if (strcmp(self->number, "0") == 0)
                self->number[0] = '\0';
            stub[0] = (char)key;
            strcat(self->number, stub);
        }
        break;

    case '.':
        tcalcdisplay_check_first(self);
        if (strchr(self->number, '.') == NULL) {
            stub[0] = '.';
            strcat(self->number, stub);
        }
        break;

    case 8:
    case 27: {
        int len;
        tcalcdisplay_check_first(self);
        len = (int)strlen(self->number);
        if (len == 1)
            strcpy(self->number, "0");
        else
            self->number[len - 1] = '\0';
        break;
    }

    case '_':
    case 241:
        if (self->sign == ' ')
            self->sign = '-';
        else
            self->sign = ' ';
        break;

    case '+': case '-': case '*': case '/':
    case '=': case '%': case 13:
        if (self->status == csValid) {
            self->status = csFirst;
            r = tcalcdisplay_get_display(self) * ((self->sign == '-') ? -1.0 : 1.0);
            if (key == '%') {
                if (self->operate == '+' || self->operate == '-')
                    r = (self->operand * r) / 100;
                else
                    r /= 100;
            }
            switch (self->operate) {
            case '+':
                tcalcdisplay_set_display(self, self->operand + r);
                break;
            case '-':
                tcalcdisplay_set_display(self, self->operand - r);
                break;
            case '*':
                tcalcdisplay_set_display(self, self->operand * r);
                break;
            case '/':
                if (r == 0)
                    tcalcdisplay_error(self);
                else
                    tcalcdisplay_set_display(self, self->operand / r);
                break;
            }
        }
        self->operate = (char)key;
        self->operand = tcalcdisplay_get_display(self) * ((self->sign == '-') ? -1.0 : 1.0);
        break;

    case 'C':
        tcalcdisplay_clear(self);
        break;
    }
    tview_draw_view(&self->base);
}

static const char *keyChar[20] = {
    "C", "\x1B",    "%", "\xF1",
    "7",    "8",    "9",    "/",
    "4",    "5",    "6",    "*",
    "1",    "2",    "3",    "-",
    "0",    ".",    "=",    "+"
};

TCalculator *tcalculator_init(TCalculator *self)
{
    TRect wr, r;
    int i;

    if (!self) return NULL;

    wr = tv_rect(5, 3, 29, 18);
    tdialog_init(&self->base, wr, "Calculator");
    self->base.window.group.view.options |= ofFirstClick;

    for (i = 0; i <= 19; i++) {
        int x = (i % 4) * 5 + 2;
        int y = (i / 4) * 2 + 4;
        r = tv_rect(x, y, x + 5, y + 2);
        TButton *btn = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(btn, r, keyChar[i], cmCalcButton, bfNormal | bfBroadcast);
        btn->view.options &= ~ofSelectable;
        tgroup_insert(&self->base.window.group, (TView *)btn);
    }
    r = tv_rect(3, 2, 21, 3);
    tgroup_insert(&self->base.window.group,
        (TView *)tcalcdisplay_init(
            (TCalcDisplay *)calloc(1, sizeof(TCalcDisplay)), &r));

    return self;
}
