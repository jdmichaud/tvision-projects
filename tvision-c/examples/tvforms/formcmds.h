/*-------------------------------------------------------*/
/*   Formcmds.h: Support header file for TVFORMS (C99)   */
/*-------------------------------------------------------*/

#ifndef FORMCMDS_H
#define FORMCMDS_H

/* Misc UI commands */
enum {
    cmAboutBox_f  = 2000,
    cmChgDir_f    = 2001,
    cmVideoMode_f = 2002
};

/* List & form-oriented commands (Cannot be disabled) */
enum {
    cmListOpen   = 3000,
    cmListSave   = 3001,
    cmFormEdit   = 3002,
    cmFormNew    = 3003,
    cmFormSave   = 3004,
    cmFormDel    = 3005
};

/* Broadcast commands */
enum {
    cmTopForm      = 3050,
    cmRegisterForm = 3051,
    cmEditingForm  = 3052,
    cmCanCloseForm = 3053,
    cmCloseForm    = 3054,
    cmTopList      = 3055,
    cmEditingFile  = 3056
};

/* History list IDs */
enum {
    hlChangeDir_fm   = 1,
    hlOpenListDlg_fm = 2
};

#endif /* FORMCMDS_H */
