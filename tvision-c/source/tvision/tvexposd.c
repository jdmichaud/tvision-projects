/*------------------------------------------------------------*/
/* filename - tvexposd.c                                     */
/*                                                           */
/* function(s)                                               */
/*                  TView exposed member function            */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

/*
 * The exposed() algorithm checks whether any part of a view
 * is visible on screen (not covered by sibling views).
 * This is a direct port of the C++ TVExposd class.
 */

typedef struct {
    int eax, ebx, ecx, esi;
    TView *target;
} TVExposd;

/* Forward declarations */
static Boolean tvexp_L0(TVExposd *e, TView *dest);
static Boolean tvexp_L1(TVExposd *e, TView *dest);
static Boolean tvexp_L10(TVExposd *e, TView *dest);
static Boolean tvexp_L11(TVExposd *e, TView *dest);
static Boolean tvexp_L12(TVExposd *e, TGroup *owner);
static Boolean tvexp_L13(TVExposd *e, TGroup *owner);
static Boolean tvexp_L20(TVExposd *e, TView *dest);
static Boolean tvexp_L21(TVExposd *e, TView *next);
static Boolean tvexp_L22(TVExposd *e, TView *next);
static Boolean tvexp_L23(TVExposd *e, TView *next);

Boolean tview_exposed(TView *self)
{
    TVExposd e;
    e.eax = e.ebx = e.ecx = e.esi = 0;
    e.target = NULL;
    return tvexp_L0(&e, self);
}

static Boolean tvexp_L0(TVExposd *e, TView *dest)
{
    if (!(dest->state & sfExposed))
        return False;
    if (0 >= dest->size.x || 0 >= dest->size.y)
        return False;
    return tvexp_L1(e, dest);
}

static Boolean tvexp_L1(TVExposd *e, TView *dest)
{
    int i = 0;
    do {
        e->eax = i;
        e->ebx = 0;
        e->ecx = dest->size.x;
        if (!tvexp_L11(e, dest))
            return True;
        ++i;
    } while (i < dest->size.y);
    return False;
}

static Boolean tvexp_L10(TVExposd *e, TView *dest)
{
    TGroup *owner = (TGroup *)dest->owner;
    if (owner->buffer != NULL || owner->lockFlag != 0)
        return False;
    return tvexp_L11(e, (TView *)owner);
}

static Boolean tvexp_L11(TVExposd *e, TView *dest)
{
    TGroup *owner;

    e->target = dest;
    e->eax += dest->origin.y;
    e->ebx += dest->origin.x;
    e->ecx += dest->origin.x;
    owner = (TGroup *)dest->owner;
    if (!owner)
        return False;
    if (e->eax < owner->clip.a.y)
        return True;
    if (e->eax >= owner->clip.b.y)
        return True;
    if (e->ebx < owner->clip.a.x)
        e->ebx = owner->clip.a.x;
    return tvexp_L12(e, owner);
}

static Boolean tvexp_L12(TVExposd *e, TGroup *owner)
{
    if (e->ecx > owner->clip.b.x)
        e->ecx = owner->clip.b.x;
    return tvexp_L13(e, owner);
}

static Boolean tvexp_L13(TVExposd *e, TGroup *owner)
{
    if (e->ebx >= e->ecx)
        return True;
    return tvexp_L20(e, owner->last);
}

static Boolean tvexp_L20(TVExposd *e, TView *dest)
{
    TView *next = dest->next;
    if (next == e->target)
        return tvexp_L10(e, next);
    return tvexp_L21(e, next);
}

static Boolean tvexp_L21(TVExposd *e, TView *next)
{
    if (!(next->state & sfVisible))
        return tvexp_L20(e, next);
    e->esi = next->origin.y;
    if (e->eax < e->esi)
        return tvexp_L20(e, next);
    e->esi += next->size.y;
    if (e->eax >= e->esi)
        return tvexp_L20(e, next);
    e->esi = next->origin.x;
    if (e->ebx < e->esi)
        return tvexp_L22(e, next);
    e->esi += next->size.x;
    if (e->ebx >= e->esi)
        return tvexp_L20(e, next);
    e->ebx = e->esi;
    if (e->ebx < e->ecx)
        return tvexp_L20(e, next);
    return True;
}

static Boolean tvexp_L22(TVExposd *e, TView *next)
{
    if (e->ecx <= e->esi)
        return tvexp_L20(e, next);
    e->esi += next->size.x;
    if (e->ecx > e->esi)
        return tvexp_L23(e, next);
    e->ecx = next->origin.x;
    return tvexp_L20(e, next);
}

static Boolean tvexp_L23(TVExposd *e, TView *next)
{
    TView *saved_target = e->target;
    int saved_esi = e->esi, saved_ecx = e->ecx, saved_eax = e->eax;
    Boolean b;

    e->ecx = next->origin.x;
    b = tvexp_L20(e, next);
    e->eax = saved_eax;
    e->ecx = saved_ecx;
    e->ebx = saved_esi;
    e->target = saved_target;
    if (b)
        return tvexp_L20(e, next);
    return False;
}
