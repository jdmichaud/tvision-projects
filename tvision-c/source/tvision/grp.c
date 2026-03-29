/*------------------------------------------------------------*/
/* filename - grp.c                                          */
/*                                                           */
/* function(s)                                               */
/*            TGroup helper member functions                  */
/*            (at, firstThat, forEach, indexOf)               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

TView *tgroup_at(TGroup *self, short index)
{
    TView *temp = self->last;
    while (index-- > 0)
        temp = temp->next;
    return temp;
}

TView *tgroup_first_that(TGroup *self, Boolean (*func)(TView *, void *), void *args)
{
    TView *temp = self->last;
    if (temp == NULL)
        return NULL;

    do {
        temp = temp->next;
        if (func(temp, args) == True)
            return temp;
    } while (temp != self->last);
    return NULL;
}

void tgroup_for_each(TGroup *self, void (*func)(TView *, void *), void *args)
{
    TView *term = self->last;
    TView *temp = self->last;
    TView *next;

    if (temp == NULL)
        return;

    next = temp->next;
    do {
        temp = next;
        next = temp->next;
        func(temp, args);
    } while (temp != term);
}

short tgroup_index_of(TGroup *self, TView *p)
{
    short index;
    TView *temp;

    if (self->last == NULL)
        return 0;

    index = 0;
    temp = self->last;
    do {
        index++;
        temp = temp->next;
    } while (temp != p && temp != self->last);

    if (temp != p)
        return 0;
    return index;
}
