/*------------------------------------------------------------*/
/* filename - tgrmv.c                                        */
/*                                                           */
/* function(s)                                               */
/*                     TGroup removeView member function     */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

void tgroup_remove_view(TGroup *self, TView *p)
{
    TView *s;

    if (!self->last)
        return;

    s = self->last;
    while (s->next != p)
    {
        if (s->next == self->last)
            return;
        s = s->next;
    }
    s->next = p->next;
    if (p == self->last)
        self->last = (p == p->next) ? NULL : s;
}
