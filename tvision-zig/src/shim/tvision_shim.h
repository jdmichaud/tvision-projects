#ifndef TVISION_SHIM_H
#define TVISION_SHIM_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Basic types ---- */

typedef struct {
    int ax, ay, bx, by;
} TVRect;

typedef struct {
    int x, y;
} TVPoint;

/* ---- Event constants ---- */

enum {
    TV_evNothing   = 0x0000,
    TV_evMouseDown = 0x0001,
    TV_evMouseUp   = 0x0002,
    TV_evMouseMove = 0x0004,
    TV_evMouseAuto = 0x0008,
    TV_evMouseWheel= 0x0020,
    TV_evKeyDown   = 0x0010,
    TV_evCommand   = 0x0100,
    TV_evBroadcast = 0x0200
};

/* ---- Command constants ---- */

enum {
    TV_cmValid  = 0,
    TV_cmQuit   = 1,
    TV_cmError  = 2,
    TV_cmMenu   = 3,
    TV_cmClose  = 4,
    TV_cmZoom   = 5,
    TV_cmResize = 6,
    TV_cmNext   = 7,
    TV_cmPrev   = 8,
    TV_cmHelp   = 9,
    TV_cmOK     = 10,
    TV_cmCancel = 11,
    TV_cmYes    = 12,
    TV_cmNo     = 13,
    TV_cmDefault= 14,
    TV_cmNew    = 30,
    TV_cmOpen   = 31,
    TV_cmSave   = 32,
    TV_cmSaveAs = 33,
    TV_cmCut    = 38,
    TV_cmCopy   = 39,
    TV_cmPaste  = 40,
    TV_cmUndo   = 37,
    TV_cmClear  = 41
};

/* ---- Key constants ---- */

enum {
    TV_kbNoKey  = 0x0000,
    TV_kbAltA   = 0x1E00,
    TV_kbAltB   = 0x3000,
    TV_kbAltC   = 0x2E00,
    TV_kbAltD   = 0x2000,
    TV_kbAltE   = 0x1200,
    TV_kbAltF   = 0x2100,
    TV_kbAltG   = 0x2200,
    TV_kbAltH   = 0x2300,
    TV_kbAltI   = 0x1700,
    TV_kbAltJ   = 0x2400,
    TV_kbAltK   = 0x2500,
    TV_kbAltL   = 0x2600,
    TV_kbAltM   = 0x3200,
    TV_kbAltN   = 0x3100,
    TV_kbAltO   = 0x1800,
    TV_kbAltP   = 0x1900,
    TV_kbAltQ   = 0x1000,
    TV_kbAltR   = 0x1300,
    TV_kbAltS   = 0x1F00,
    TV_kbAltT   = 0x1400,
    TV_kbAltU   = 0x1600,
    TV_kbAltV   = 0x2F00,
    TV_kbAltW   = 0x1100,
    TV_kbAltX   = 0x2D00,
    TV_kbAltY   = 0x1500,
    TV_kbAltZ   = 0x2C00,
    TV_kbF1     = 0x3B00,
    TV_kbF2     = 0x3C00,
    TV_kbF3     = 0x3D00,
    TV_kbF4     = 0x3E00,
    TV_kbF5     = 0x3F00,
    TV_kbF6     = 0x4000,
    TV_kbF7     = 0x4100,
    TV_kbF8     = 0x4200,
    TV_kbF9     = 0x4300,
    TV_kbF10    = 0x4400,
    TV_kbEsc    = 0x011B
};

/* ---- Help context ---- */

enum {
    TV_hcNoContext = 0,
    TV_hcDragging = 1
};

/* ---- Button flags ---- */

enum {
    TV_bfNormal    = 0x00,
    TV_bfDefault   = 0x01,
    TV_bfLeftJust  = 0x02,
    TV_bfBroadcast = 0x04
};

/* ---- Application callbacks ---- */

typedef struct {
    void  (*handleEvent)(void* self, void* event);
    void* (*initMenuBar)(TVRect r);
    void* (*initStatusLine)(TVRect r);
    void* (*initDeskTop)(TVRect r);
    void  (*idle)(void* self);
    void  (*getEvent)(void* self, void* event);
} TVAppCallbacks;

/* ---- Application lifecycle ---- */

void* tv_app_create(TVAppCallbacks cbs, void* zig_self);
void  tv_app_run(void* app);
void  tv_app_destroy(void* app);

/* ---- Base class calls from overrides ---- */

void tv_app_handle_event_super(void* app, void* event);

/* ---- Event access ---- */

unsigned short tv_event_what(void* event);
unsigned short tv_event_command(void* event);
void tv_event_clear(void* event);

/* ---- Dialog ---- */

void* tv_dialog_create(TVRect bounds, const char* title);
void  tv_group_insert(void* group, void* view);
void* tv_dialog_as_view(void* dialog);

/* ---- Controls ---- */

void* tv_button_create(TVRect bounds, const char* title,
                        unsigned short cmd, unsigned short flags);
void* tv_static_text_create(TVRect bounds, const char* text);
void  tv_static_text_set_text(void* static_text, const char* text);

/* ---- Desktop access ---- */

void* tv_get_desktop(void);
unsigned short tv_desktop_exec_view(void* desktop, void* view);

/* ---- Object destruction ---- */

void tv_object_destroy(void* obj);
void tv_view_end_modal(void* view, unsigned short command);
void tv_app_put_event(void* app, unsigned short what, unsigned short command);

/* ---- Menu building ---- */

void* tv_submenu_create(const char* name, unsigned short key, unsigned short helpCtx);
void* tv_menu_item_create(const char* name, unsigned short cmd,
                           unsigned short key, unsigned short helpCtx,
                           const char* param);
void* tv_menu_newline(void);
void* tv_submenu_add_line(void* sub);
void* tv_submenu_add_item(void* sub, void* item);
void* tv_submenu_chain(void* sub1, void* sub2);
void* tv_menubar_create(TVRect r, void* submenu);

/* ---- StatusLine building ---- */

void* tv_status_item_create(const char* text, unsigned short key, unsigned short cmd);
void* tv_status_def_create(unsigned short min_val, unsigned short max_val);
void* tv_status_def_add_item(void* def, void* item);
void* tv_statusline_create(TVRect r, void* defs);

/* ---- Option flags ---- */

enum {
    TV_ofSelectable  = 0x001,
    TV_ofTopSelect   = 0x002,
    TV_ofFirstClick  = 0x004,
    TV_ofFramed      = 0x008,
    TV_ofPreProcess  = 0x010,
    TV_ofPostProcess = 0x020,
    TV_ofBuffered    = 0x040,
    TV_ofTileable    = 0x080,
    TV_ofCenterX     = 0x100,
    TV_ofCenterY     = 0x200,
    TV_ofCentered    = 0x300,
    TV_ofValidate    = 0x400
};

/* ---- Window flags ---- */

enum {
    TV_wfMove  = 0x01,
    TV_wfGrow  = 0x02,
    TV_wfClose = 0x04,
    TV_wfZoom  = 0x08
};

/* ---- Window number ---- */

enum {
    TV_wnNoNumber = 0
};

/* ---- View bridge (custom TView with Zig callbacks) ---- */

typedef struct {
    void (*draw)(void* self);
    void (*handleEvent)(void* self, void* event);
    void (*setState)(void* self, unsigned short state, int enable);
    void (*sizeLimits)(void* self, TVPoint* minP, TVPoint* maxP);
    unsigned short (*getHelpCtx)(void* self);
    /* getPalette returns a pointer to palette data + length via out params */
    int (*getPalette)(void* self, const unsigned char** data, unsigned short* len);
} TVViewCallbacks;

void* tv_view_bridge_create(TVRect bounds, TVViewCallbacks cbs, void* zig_self);
void  tv_view_draw_super(void* view);
void  tv_view_handle_event_super(void* view, void* event);
unsigned int tv_view_get_color(void* view, unsigned char index);
void  tv_view_write_line(void* view, short x, short y, short w, short h, void* buf);
void  tv_view_set_options(void* view, unsigned short opts);
void  tv_view_or_options(void* view, unsigned short opts);

/* ---- DrawBuffer ---- */

void* tv_drawbuf_create(void);
void  tv_drawbuf_destroy(void* buf);
void  tv_drawbuf_move_str(void* buf, unsigned short indent, const char* str, unsigned int attr);
void  tv_drawbuf_move_char(void* buf, unsigned short indent, char c, unsigned int attr, unsigned short count);

/* ---- Window bridge (custom TWindow with Zig callbacks) ---- */

typedef struct {
    void (*handleEvent)(void* self, void* event);
    void (*sizeLimits)(void* self, TVPoint* minP, TVPoint* maxP);
    int (*getPalette)(void* self, const unsigned char** data, unsigned short* len);
} TVWindowCallbacks;

void* tv_window_bridge_create(TVRect bounds, const char* title, short number,
                                TVWindowCallbacks cbs, void* zig_self);
void  tv_window_handle_event_super(void* win, void* event);
void  tv_window_set_flags(void* win, unsigned char flags);
TVRect tv_window_get_extent(void* win);
void  tv_window_insert(void* win, void* view);

/* ---- MenuBar bridge (custom TMenuBar with Zig callbacks) ---- */

typedef struct {
    void (*handleEvent)(void* self, void* event);
} TVMenuBarCallbacks;

void* tv_menubar_bridge_create(TVRect r, void* menu, TVMenuBarCallbacks cbs, void* zig_self);
void  tv_menubar_handle_event_super(void* mb, void* event);
void  tv_menubar_set_menu(void* mb, void* menu);
void  tv_view_draw_view(void* view);

/* ---- Menu creation (TMenu from TMenuItem) ---- */

void* tv_menu_create(void* items);
void* tv_menubar_create_from_menu(TVRect r, void* menu);

/* ---- TMenuItem with next pointer ---- */

void* tv_menu_item_create_with_next(const char* name, unsigned short cmd,
                                     unsigned short key, unsigned short helpCtx,
                                     const char* param, void* next);

/* ---- TMenuItem submenu constructor ---- */

void* tv_menu_item_submenu(const char* name, unsigned short key,
                            void* submenu, unsigned short helpCtx, void* next);

/* ---- TMenuItem operator+ (chain two items) ---- */

void* tv_menu_item_chain(void* item1, void* item2);

/* ---- Access TProgram::menuBar ---- */

void* tv_get_menubar(void);

/* ---- cmMMChangeMenu constant ---- */

enum {
    TV_cmMMChangeMenu = 0x1000
};

/* ---- Event info access ---- */

int tv_event_info_int(void* event);

/* ---- Messaging ---- */

void* tv_message(void* receiver, unsigned short what, unsigned short command, void* info_ptr);

/* ---- Desktop insert/validView ---- */

void tv_desktop_insert(void* desktop, void* view);
void* tv_valid_view(void* app, void* view);

/* ---- Rect operations ---- */

TVRect tv_rect_grow(TVRect r, int dx, int dy);

/* ---- View size access ---- */

TVPoint tv_view_get_size(void* view);

/* ---- App getPalette callback support ---- */

typedef struct {
    void  (*handleEvent)(void* self, void* event);
    void* (*initMenuBar)(TVRect r);
    void* (*initStatusLine)(TVRect r);
    void* (*initDeskTop)(TVRect r);
    void  (*idle)(void* self);
    void  (*getEvent)(void* self, void* event);
    int   (*getPalette)(void* self, const unsigned char** data, unsigned short* len);
} TVAppCallbacksEx;

void* tv_app_create_ex(TVAppCallbacksEx cbs, void* zig_self);

/* ---- App execView and validView ---- */

unsigned short tv_app_exec_view(void* app, void* view);
void* tv_app_valid_view(void* app, void* view);

/* ---- sprintf helper for draw ---- */

int tv_snprintf(char* buf, int size, const char* fmt, int i, int attr);

/* ---- Scroller bridge ---- */

typedef struct {
    void (*draw)(void* self);
    void (*handleEvent)(void* self, void* event);
    void (*scrollDraw)(void* self);
    void (*changeBounds)(void* self, TVRect bounds);
} TVScrollerCallbacks;

void* tv_scroller_bridge_create(TVRect bounds, void* hScrollBar, void* vScrollBar,
                                  TVScrollerCallbacks cbs, void* zig_self);
void  tv_scroller_draw_super(void* scroller);
void  tv_scroller_handle_event_super(void* scroller, void* event);
void  tv_scroller_set_limit(void* scroller, int x, int y);
TVPoint tv_scroller_get_delta(void* scroller);
TVPoint tv_scroller_get_limit(void* scroller);

/* ---- ScrollBar creation ---- */

void* tv_scrollbar_create(TVRect bounds);
void  tv_scrollbar_set_params(void* sb, int value, int min, int max, int pgStep, int arStep);
void  tv_scrollbar_set_value(void* sb, int value);
int   tv_scrollbar_get_value(void* sb);
void  tv_view_set_grow_mode(void* view, unsigned short mode);

/* ---- Window methods ---- */

void* tv_window_standard_scrollbar(void* win, unsigned short options);

/* ---- TNode ---- */

void* tv_node_create(const char* text, void* children, void* next, int expanded);

/* ---- TOutline bridge ---- */

typedef void (*TVOutlineFocusedFunc)(void* self, int i);

void* tv_outline_create(TVRect bounds, void* hsb, void* vsb, void* root,
                          TVOutlineFocusedFunc focused_cb, void* zig_self);
void  tv_outline_get_current_path(void* outline, char* buffer, int bufsize);
int   tv_outline_get_focused(void* outline);

/* ---- TWindow palette ---- */

enum {
    TV_wpBlueWindow = 0,
    TV_wpCyanWindow = 1,
    TV_wpGrayWindow = 2
};

void tv_window_set_palette(void* win, int palette);
void tv_window_set_title(void* win, const char* title);

/* ---- TScreen ---- */

void tv_screen_flush(void);

/* ---- Group remove ---- */

void tv_group_remove(void* group, void* view);

/* ---- insertWindow (returns the window or null) ---- */

void* tv_app_insert_window(void* app, void* window);

/* ---- TFileDialog ---- */

void* tv_file_dialog_create(const char* wildcard, const char* title,
                              const char* inputName, unsigned short flags,
                              unsigned short histId);
int   tv_file_dialog_get_filename(void* dlg, char* buf, int bufsize);

/* ---- TChDirDialog ---- */

void* tv_chdir_dialog_create(unsigned short opts, unsigned short histId);

/* ---- messageBox ---- */

unsigned short tv_message_box(const char* msg, unsigned short flags);
unsigned short tv_message_box_fmt(unsigned short flags, const char* fmt, ...);

/* ---- MessageBox flags ---- */

enum {
    TV_mfWarning      = 0x0000,
    TV_mfError        = 0x0001,
    TV_mfInformation  = 0x0002,
    TV_mfConfirmation = 0x0003,
    TV_mfYesButton    = 0x0100,
    TV_mfNoButton     = 0x0200,
    TV_mfOKButton     = 0x0400,
    TV_mfCancelButton = 0x0800,
    TV_mfYesNoCancel  = 0x0B00,
    TV_mfOKCancel     = 0x0C00
};

/* ---- TInputLine ---- */

void* tv_input_line_create(TVRect bounds, int maxLen);
const char* tv_input_line_get_data(void* il);
void  tv_input_line_set_data(void* il, const char* text);

/* ---- TLabel ---- */

void* tv_label_create(TVRect bounds, const char* text, void* link);

/* ---- TCheckBoxes / TRadioButtons ---- */

void* tv_sitem_create(const char* text, void* next);
void* tv_checkboxes_create(TVRect bounds, void* sitem);
void* tv_radiobuttons_create(TVRect bounds, void* sitem);

/* ---- THistory ---- */

void* tv_history_create(TVRect bounds, void* inputLine, unsigned short histId);

/* ---- TParamText ---- */

void* tv_param_text_create(TVRect bounds, const char* text, int paramCount);
void  tv_param_text_set_text(void* pt, const char* fmt, ...);

/* ---- THelpFile / THelpWindow ---- */

void* tv_help_file_create(const char* filename);
void* tv_help_window_create(void* helpFile, unsigned short ctx);

/* ---- TColorDialog / TColorGroup / TColorItem ---- */

void* tv_color_item_create(const char* name, unsigned char index);
void* tv_color_item_chain(void* item1, void* item2);
void* tv_color_group_create(const char* name);
void* tv_color_group_add_item(void* group, void* item);
void* tv_color_group_chain(void* group1, void* group2);
void* tv_color_dialog_create(void* palette, void* groups);
void  tv_color_dialog_set_data_from_app(void* dialog, void* app);

/* ---- TEditWindow / TEditor ---- */

void* tv_edit_window_create(TVRect bounds, const char* filename, int number);
void  tv_editor_set_default_dialog(void);

/* ---- Editor introspection ---- */

int         tv_editor_is_edit_window(void* view);
const char* tv_editor_get_filename(void* edit_window);
void        tv_editor_get_cursor_pos(void* edit_window, int* out_line, int* out_col);
void        tv_editor_set_cursor_line_col(void* edit_window, int line, int col);
int         tv_editor_get_line_count(void* edit_window);
void        tv_editor_set_selection(void* edit_window, unsigned int sel_start, unsigned int sel_end);
unsigned int tv_editor_line_start(void* edit_window, int line);
unsigned int tv_editor_line_end(void* edit_window, int line);

/* ---- TFileWindow (read-only file viewer) ---- */

void* tv_file_window_create(const char* filename);

/* ---- TMemo ---- */

void* tv_memo_create(TVRect bounds, void* hScrollBar, void* vScrollBar,
                      void* indicator, unsigned int bufSize);

/* ---- TTerminal ---- */

void* tv_terminal_create(TVRect bounds, void* hScrollBar, void* vScrollBar,
                           unsigned int bufSize);
int   tv_terminal_write(void* terminal, const char* str, int len);

/* ---- App suspend/resume/redraw/dosShell/shellExec ---- */

void tv_app_dos_shell(void* app);
void tv_app_suspend(void* app);
void tv_app_resume(void* app);
void tv_app_redraw(void* app);
int  tv_app_shell_exec(void* app, const char* cmd);

/* ---- App cascade/tile ---- */

void tv_app_cascade(void* app);
void tv_app_tile(void* app);

/* ---- TCommandSet ---- */

void tv_app_enable_command(unsigned short cmd);
void tv_app_disable_command(unsigned short cmd);

/* ---- Screen mode ---- */

unsigned short tv_screen_get_mode(void);
void tv_app_set_screen_mode(void* app, unsigned short mode);

/* ---- View state/event ---- */

int tv_view_get_state(void* view, unsigned short state);
void tv_view_set_cursor(void* view, int x, int y);
void tv_view_show_cursor(void* view);
unsigned short tv_view_get_help_ctx(void* view);
void  tv_view_set_help_ctx(void* view, unsigned short ctx);
void  tv_view_set_event_mask(void* view, unsigned short mask);

/* ---- TDeskTop forEach/firstThat ---- */

typedef int (*TVForEachFunc)(void* view, void* arg);
void  tv_desktop_for_each(void* desktop, TVForEachFunc func, void* arg);
void* tv_desktop_first_that(void* desktop, TVForEachFunc func, void* arg);

/* ---- Grow mode flags ---- */

enum {
    TV_gfGrowLoX   = 0x01,
    TV_gfGrowLoY   = 0x02,
    TV_gfGrowHiX   = 0x04,
    TV_gfGrowHiY   = 0x08,
    TV_gfGrowAll   = 0x0F,
    TV_gfGrowRel   = 0x10,
    TV_gfFixed     = 0x00
};

/* ---- State flags ---- */

enum {
    TV_sfVisible    = 0x001,
    TV_sfCursorVis  = 0x002,
    TV_sfCursorIns  = 0x004,
    TV_sfShadow     = 0x008,
    TV_sfActive     = 0x010,
    TV_sfSelected   = 0x020,
    TV_sfFocused    = 0x040,
    TV_sfDragging   = 0x080,
    TV_sfDisabled   = 0x100,
    TV_sfModal      = 0x200,
    TV_sfExposed    = 0x800
};

/* ---- ScrollBar direction flags ---- */

enum {
    TV_sbHorizontal       = 0x000,
    TV_sbVertical         = 0x001,
    TV_sbHandleKeyboard   = 0x002
};

#ifdef __cplusplus
}
#endif

#endif /* TVISION_SHIM_H */
