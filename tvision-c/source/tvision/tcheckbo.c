/*------------------------------------------------------------*/
/* filename -       tcheckbo.c                                */
/*                                                            */
/* function(s)                                                */
/*          TCheckBoxes member functions                       */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>

/* Checkbox icon: "[ ] " */
static const char *checkbox_icon = " [ ] ";

/* Defined in views.c */
extern void tcheckboxes_set_vtable(TCheckBoxes *self);

/* Virtual dispatch wrappers for TCluster function pointers */
static void tcheckboxes_press_dispatch(TCluster *self, int item)
{
    tcheckboxes_press((TCheckBoxes *)self, item);
}

static Boolean tcheckboxes_mark_dispatch(TCluster *self, int item)
{
    return tcheckboxes_mark((TCheckBoxes *)self, item);
}

void tcheckboxes_init(TCheckBoxes *self, TRect bounds, TSItem *aStrings)
{
    tcluster_init(&self->cluster, bounds, aStrings);
    tcheckboxes_set_vtable(self);
    /* Override virtual method callbacks */
    self->cluster.press = tcheckboxes_press_dispatch;
    self->cluster.mark = tcheckboxes_mark_dispatch;
}

void tcheckboxes_destroy(TCheckBoxes *self)
{
    tcluster_destroy(&self->cluster);
}

void tcheckboxes_draw(TCheckBoxes *self)
{
    tcluster_draw_multi_box(&self->cluster, checkbox_icon, " X");
}

Boolean tcheckboxes_mark(TCheckBoxes *self, int item)
{
    return (Boolean)((self->cluster.value & ((uint32_t)1 << item)) != 0);
}

void tcheckboxes_press(TCheckBoxes *self, int item)
{
    self->cluster.value = self->cluster.value ^ ((uint32_t)1 << item);
}
