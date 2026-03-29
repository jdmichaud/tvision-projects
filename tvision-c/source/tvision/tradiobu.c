/*------------------------------------------------------------*/
/* filename -       tradiobu.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TRadioButtons member functions             */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>

/* Radio button icon: "( ) " */
static const char *radio_button_icon = " ( ) ";

/* Defined in views.c */
extern void tradiobuttons_set_vtable(TRadioButtons *self);

/* Virtual dispatch wrappers for TCluster function pointers */
static void tradiobuttons_press_dispatch(TCluster *self, int item)
{
    tradiobuttons_press((TRadioButtons *)self, item);
}

static Boolean tradiobuttons_mark_dispatch(TCluster *self, int item)
{
    return tradiobuttons_mark((TRadioButtons *)self, item);
}

static void tradiobuttons_moved_to_dispatch(TCluster *self, int item)
{
    tradiobuttons_moved_to((TRadioButtons *)self, item);
}

void tradiobuttons_init(TRadioButtons *self, TRect bounds, TSItem *aStrings)
{
    tcluster_init(&self->cluster, bounds, aStrings);
    tradiobuttons_set_vtable(self);
    /* Override virtual method callbacks */
    self->cluster.press = tradiobuttons_press_dispatch;
    self->cluster.mark = tradiobuttons_mark_dispatch;
    self->cluster.movedTo = tradiobuttons_moved_to_dispatch;
}

void tradiobuttons_destroy(TRadioButtons *self)
{
    tcluster_destroy(&self->cluster);
}

void tradiobuttons_draw(TRadioButtons *self)
{
    tcluster_draw_multi_box(&self->cluster, radio_button_icon, " \x07");
}

Boolean tradiobuttons_mark(TRadioButtons *self, int item)
{
    return (Boolean)(item == (int)self->cluster.value);
}

void tradiobuttons_press(TRadioButtons *self, int item)
{
    self->cluster.value = (uint32_t)item;
}

void tradiobuttons_moved_to(TRadioButtons *self, int item)
{
    self->cluster.value = (uint32_t)item;
}

void tradiobuttons_set_data(TRadioButtons *self, void *rec)
{
    tcluster_set_data(&self->cluster, rec);
    self->cluster.sel = (int)self->cluster.value;
}
