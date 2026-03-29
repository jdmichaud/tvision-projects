/*------------------------------------------------------------*/
/* filename -       msgbox.c                                  */
/*                                                            */
/* function(s)                                                */
/*                  messageBox related functions              */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

static const char *buttonName[] = {
    "~Y~es",
    "~N~o",
    "O~K~",
    "Cancel"
};

static ushort commands[] = {
    cmYes,
    cmNo,
    cmOK,
    cmCancel
};

static const char *titles[] = {
    "Warning",
    "Error",
    "Information",
    "Confirm"
};

/* tv_message_box: display a simple message box */
ushort tv_message_box(const char *msg, ushort aOptions)
{
    TDialog *dialog;
    short i, x, buttonCount;
    TView *buttonList[5];
    ushort ccode;
    TRect r;

    /* Compute a default rect */
    r = tv_rect(0, 0, 40, 9);

    /* Adjust height if message is long */
    int width = (int)strlen(msg);
    if (width > (r.b.x - 7) * (r.b.y - 6))
        r.b.y = width / (r.b.x - 7) + 6 + 1;

    /* Center on desktop if available */
    if (tprogram_desktop != NULL)
    {
        int dx = (tprogram_desktop->group.view.size.x - (r.b.x - r.a.x)) / 2;
        int dy = (tprogram_desktop->group.view.size.y - (r.b.y - r.a.y)) / 2;
        r.a.x += dx; r.b.x += dx;
        r.a.y += dy; r.b.y += dy;
    }

    dialog = (TDialog *)calloc(1, sizeof(TDialog));
    if (dialog == NULL)
        return cmCancel;
    tdialog_init(dialog, r, titles[aOptions & 0x3]);

    /* Add static text for the message */
    {
        TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
        tstatictext_init(st, tv_rect(3, 2, dialog->window.group.view.size.x - 2,
                                     dialog->window.group.view.size.y - 3), msg);
        tgroup_insert(&dialog->window.group, (TView *)st);
    }

    /* Count buttons and compute sizes */
    buttonCount = 0;
    x = -2;
    for (i = 0; i < 4; i++)
    {
        if ((aOptions & (0x0100 << i)) != 0)
        {
            TButton *b = (TButton *)calloc(1, sizeof(TButton));
            tbutton_init(b, tv_rect(0, 0, 10, 2), buttonName[i], commands[i], bfNormal);
            buttonList[buttonCount] = (TView *)b;
            x += buttonList[buttonCount]->size.x + 2;
            buttonCount++;
        }
    }

    /* Position and insert buttons */
    x = (dialog->window.group.view.size.x - x) / 2;
    for (i = 0; i < buttonCount; i++)
    {
        tgroup_insert(&dialog->window.group, buttonList[i]);
        tview_move_to(buttonList[i], x,
                      dialog->window.group.view.size.y - 3);
        x += buttonList[i]->size.x + 2;
    }

    tgroup_select_next(&dialog->window.group, False);

    /* Execute the dialog modally on the desktop */
    if (tprogram_desktop != NULL)
    {
        ccode = tgroup_exec_view(&tprogram_desktop->group, (TView *)dialog);
    }
    else
    {
        ccode = cmCancel;
    }

    tdialog_destroy(dialog);
    free(dialog);
    return ccode;
}

/* tv_message_box_fmt: formatted message box */
ushort tv_message_box_fmt(ushort aOptions, const char *fmt, ...)
{
    va_list argptr;
    char buf[512];

    va_start(argptr, fmt);
    vsnprintf(buf, sizeof(buf), fmt, argptr);
    va_end(argptr);

    return tv_message_box(buf, aOptions);
}
