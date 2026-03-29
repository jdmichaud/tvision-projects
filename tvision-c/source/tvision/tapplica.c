/*-------------------------------------------------------------------*/
/* filename -       tapplica.c                                      */
/*                                                                  */
/* function(s)                                                      */
/*         TApplication member functions (constructor & destructor)  */
/*-------------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

extern void history_init(void);
extern void history_done(void);

static Boolean tapplica_subsystems_initialized = False;

static void tapplica_init_subsystems(void)
{
    if (!tapplica_subsystems_initialized) {
        tscreen_init();
        tmouse_init();
        teventqueue_init();
        tsyserr_init();
        tapplica_subsystems_initialized = True;
    }
}

void tapplication_init(TApplication *self)
{
    tapplica_init_subsystems();

    tprogram_init(&self->program, NULL, NULL, NULL);

    history_init();
}

void tapplication_init_ex(TApplication *self,
                          TProgCreateStatusLine cStatusLine,
                          TProgCreateMenuBar cMenuBar,
                          TProgCreateDeskTop cDeskTop)
{
    tapplica_init_subsystems();

    tprogram_init(&self->program, cStatusLine, cMenuBar, cDeskTop);

    history_init();
}

void tapplication_destroy(TApplication *self)
{
    history_done();
    tprogram_destroy(&self->program);
    tscreen_destroy();
}

void tapplication_suspend(TApplication *self)
{
    (void)self;
    tsyserr_suspend();
    teventqueue_suspend();
    tscreen_suspend();
}

void tapplication_resume(TApplication *self)
{
    (void)self;
    tscreen_resume();
    teventqueue_resume();
    tsyserr_resume();
}

void tapplication_cascade(TApplication *self)
{
    (void)self;
    if (tprogram_desktop != NULL) {
        TRect r = tapplication_get_tile_rect(self);
        tdesktop_cascade(tprogram_desktop, r);
    }
}

void tapplication_tile(TApplication *self)
{
    (void)self;
    if (tprogram_desktop != NULL) {
        TRect r = tapplication_get_tile_rect(self);
        tdesktop_tile(tprogram_desktop, r);
    }
}

TRect tapplication_get_tile_rect(TApplication *self)
{
    (void)self;
    if (tprogram_desktop != NULL)
        return tview_get_extent(&tprogram_desktop->group.view);
    return tv_rect(0, 0, 0, 0);
}

void tapplication_handle_event(TApplication *self, TEvent *event)
{
    tprogram_handle_event(&self->program, event);

    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmCascade:
            tapplication_cascade(self);
            break;
        case cmTile:
            tapplication_tile(self);
            break;
        default:
            return;
        }
        event->what = evNothing;
        event->message.infoPtr = self;
    }
}

void tapplication_run(TApplication *self)
{
    tprogram_run(&self->program);
}
