/*------------------------------------------------------------*/
/* filename -       tevent.c                                  */
/*                                                            */
/* function(s)                                                */
/*                  Event queue functions                     */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/terminal.h>
#include <tvision/internal/debuglog.h>
#include <stdlib.h>
#include <string.h>

/* TEventQueue global variables */
Boolean teventqueue_mouse_events  = False;
Boolean teventqueue_mouse_reverse = False;

/* TMouse global variables */
uchar tmouse_button_count = 0;

/* TSystemError global variables */
Boolean tsyserr_ctrl_break_hit = False;

/* Internal state */
static MouseEventType teq_last_mouse;
static MouseEventType teq_cur_mouse;
static MouseEventType teq_down_mouse;
static ushort teq_down_ticks = 0;
static ushort teq_auto_ticks = 0;
static ushort teq_auto_delay = 0;
static ushort teq_double_delay = 8;
static ushort teq_repeat_delay = 8;
Boolean teq_pending_mouse_up = False;
TEvent teq_scheduled_mouse_up; /* release event with correct coords */

/* Pending mouse event from terminal (SGR/X10 mouse parsed in key path) */
static TEvent teq_pending_term_mouse;
static Boolean teq_has_pending_term_mouse = False;

/*------------------------------------------------------------*/
/* TMouse functions                                           */
/*------------------------------------------------------------*/

void tmouse_init(void)
{
    tmouse_button_count = 2; /* Assume 2-button mouse */
}

void tmouse_destroy(void)
{
}

void tmouse_show(void)
{
}

void tmouse_hide(void)
{
}

void tmouse_set_range(ushort rx, ushort ry)
{
    (void)rx; (void)ry;
}

void tmouse_get_event(MouseEventType *me)
{
    memset(me, 0, sizeof(*me));
}

Boolean tmouse_present(void)
{
    return (tmouse_button_count > 0) ? True : False;
}

void tmouse_resume(void)
{
    tmouse_button_count = 2;
}

void tmouse_suspend(void)
{
}

/*------------------------------------------------------------*/
/* TEventQueue functions                                      */
/*------------------------------------------------------------*/

void teventqueue_init(void)
{
    teventqueue_resume();
}

void teventqueue_destroy(void)
{
    teventqueue_suspend();
}

void teventqueue_resume(void)
{
    if (tmouse_present() == False)
        tmouse_resume();
    if (tmouse_present() == False)
        return;

    tmouse_get_event(&teq_cur_mouse);
    teq_last_mouse = teq_cur_mouse;
    teventqueue_mouse_events = True;
    tmouse_set_range(tscreen_screen_width - 1, tscreen_screen_height - 1);
}

void teventqueue_suspend(void)
{
    tmouse_suspend();
}

/*
 * Convert a raw evMouse event (from terminal SGR/X10 parser) to a specific
 * event type (evMouseDown, evMouseUp, evMouseMove, evMouseWheel).
 * Matches the logic in C++ TEventQueue::getMouseEvent.
 */
static void convert_raw_mouse_event(TEvent *ev)
{
    MouseEventType curMouse = ev->mouse;

    /* Reverse mouse buttons if configured */
    if (teventqueue_mouse_reverse == True &&
        curMouse.buttons != 0 && curMouse.buttons != 3)
        curMouse.buttons ^= 3;

    /* Handle wheel events directly */
    if (curMouse.wheel != 0) {
        ev->what = evMouseWheel;
        ev->mouse = curMouse;
        teq_last_mouse = curMouse;
        teq_last_mouse.wheel = 0;
        return;
    }

    /* Determine event type based on state change */
    if (curMouse.buttons != 0 && teq_last_mouse.buttons == 0) {
        /* Button pressed: evMouseDown */
        ev->what = evMouseDown;
        ev->mouse = curMouse;
        teq_down_mouse = curMouse;
        teq_auto_delay = teq_double_delay;
    } else if (curMouse.buttons == 0 && teq_last_mouse.buttons != 0) {
        /* Button released: evMouseUp.
         * Preserve the buttons that were released so views know which button. */
        ev->what = evMouseUp;
        ev->mouse = curMouse;
        ev->mouse.buttons = teq_last_mouse.buttons;
    } else if (curMouse.where.x != teq_last_mouse.where.x ||
               curMouse.where.y != teq_last_mouse.where.y) {
        /* Position changed: evMouseMove */
        ev->what = evMouseMove;
        ev->mouse = curMouse;
    } else if (curMouse.buttons != 0) {
        /* Buttons held, same position: evMouseAuto */
        ev->what = evMouseAuto;
        ev->mouse = curMouse;
    } else {
        ev->what = evNothing;
    }

    teq_last_mouse = curMouse;
    teq_last_mouse.wheel = 0;
}

void teventqueue_get_mouse_event(TEvent *ev)
{
    if (teventqueue_mouse_events == True) {
        /* Deliver scheduled mouse-up (from ncurses CLICKED events) */
        if (teq_pending_mouse_up == True) {
            *ev = teq_scheduled_mouse_up;
            teq_last_mouse = ev->mouse;
            teq_last_mouse.buttons = 0;
            teq_pending_mouse_up = False;
            TV_LOG("MOUSE: scheduled mouse-up at (%d,%d) buttons=0x%02X\n",
                   ev->mouse.where.x, ev->mouse.where.y, ev->mouse.buttons);
            return;
        }

        /* Check for pending terminal mouse events (from SGR/X10 parsing) */
        if (teq_has_pending_term_mouse == True) {
            teq_has_pending_term_mouse = False;
            *ev = teq_pending_term_mouse;
            TV_LOG("MOUSE: pending term event what=0x%04X at (%d,%d) buttons=0x%02X\n",
                   ev->what, ev->mouse.where.x, ev->mouse.where.y,
                   ev->mouse.buttons);
            /* If the event is already a specific type (evMouseDown, etc.),
             * deliver it directly. Only convert raw evMouse events. */
            if (ev->what == evMouse) {
                convert_raw_mouse_event(ev);
                TV_LOG("MOUSE: converted to what=0x%04X buttons=0x%02X\n",
                       ev->what, ev->mouse.buttons);
            }
            /* Update last mouse state for future comparisons */
            teq_last_mouse = ev->mouse;
            return;
        }
    }
    ev->what = evNothing;
}

void teventqueue_get_key_event(TEvent *ev)
{
    tv_terminal_get_key_event(ev);

    /* If the terminal returned a mouse event (raw evMouse or specific
     * evMouseDown/evMouseUp/etc.), stash it for teventqueue_get_mouse_event
     * to deliver on the next event loop iteration. */
    if ((ev->what & evMouse) != 0) {
        teq_pending_term_mouse = *ev;
        teq_has_pending_term_mouse = True;
        ev->what = evNothing;
        return;
    }

    if (ev->what == evKeyDown) {
        TV_LOG("KEY: kc=0x%04X cc=0x%02X mods=0x%04X tlen=%d\n",
               ev->keyDown.keyCode, ev->keyDown.charScan.charCode,
               ev->keyDown.controlKeyState, ev->keyDown.textLength);
    } else if (ev->what != evNothing) {
        TV_LOG("EVENT: what=0x%04X\n", ev->what);
    }
}

void teventqueue_wait_for_events(int timeoutMs)
{
    tv_terminal_wait_for_events(timeoutMs);
}

/*------------------------------------------------------------*/
/* TSystemError functions                                     */
/*------------------------------------------------------------*/

void tsyserr_init(void)
{
}

void tsyserr_destroy(void)
{
}

void tsyserr_resume(void)
{
}

void tsyserr_suspend(void)
{
}
