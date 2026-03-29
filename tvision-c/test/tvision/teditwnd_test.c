/*
 * teditwnd_test.c - Tests for TEditWindow initialization.
 *
 * Verifies that TEditWindow creates scrollbars, indicator,
 * and a file editor as subviews.
 */
#include "test.h"
#include <tvision/tv.h>

/* TEditWindow layout from teditwnd.c */
typedef struct TEditWindow {
    TWindow window;
    TEditor *editor;
} TEditWindow;
extern void teditwnd_init(TEditWindow *self, TRect bounds, const char *fileName, int aNumber);

static void setup_program(void) {
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));
}

static void teardown_program(void) {
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

TEST(EditWindow, ShouldCreateWithEditorSubview)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TEditWindow *ew = (TEditWindow *)calloc(1, sizeof(TEditWindow));
    ASSERT_TRUE(ew != NULL);
    teditwnd_init(ew, tv_rect(0, 0, 60, 20), NULL, 0);

    /* Editor should be non-NULL */
    EXPECT_TRUE(ew->editor != NULL);

    /* The window's group should have subviews (frame, scrollbars, indicator, editor) */
    EXPECT_TRUE(ew->window.group.last != NULL);

    /* Count subviews - should be at least 5 (frame + hscroll + vscroll + indicator + editor) */
    int count = 0;
    if (ew->window.group.last) {
        TView *p = ew->window.group.last->next;
        do {
            count++;
            p = p->next;
        } while (p != ew->window.group.last->next);
    }
    EXPECT_TRUE(count >= 5);

    /* Editor should have a valid vtable */
    EXPECT_TRUE(ew->editor->view.base.vtable != NULL);

    /* Editor should have a buffer */
    EXPECT_TRUE(ew->editor->buffer != NULL);
    EXPECT_TRUE(ew->editor->isValid == True);

    /* Window should be tileable */
    EXPECT_TRUE((ew->window.group.view.options & ofTileable) != 0);

    teardown_program();
}

TEST(EditWindow, ShouldDrawWithoutCrashing)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TEditWindow *ew = (TEditWindow *)calloc(1, sizeof(TEditWindow));
    ASSERT_TRUE(ew != NULL);
    teditwnd_init(ew, tv_rect(2, 2, 60, 18), NULL, 1);

    tgroup_insert(&tprogram_desktop->group, (TView *)ew);
    tgroup_redraw(&tprogram_desktop->group);

    /* Check that cells in the editor area have been drawn */
    int nonzero = 0;
    for (int y = 2; y < 18; y++)
        for (int x = 2; x < 60; x++)
            if (tscreen_screen_buffer[y * 80 + x].attr.value != 0)
                nonzero++;
    EXPECT_TRUE(nonzero > 100);

    teardown_program();
}

TEST(EditWindow, ShouldLoadFileWhenNameProvided)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    /* Create a temp file to load */
    const char *tmppath = "/tmp/tvedit_test_file.txt";
    FILE *f = fopen(tmppath, "w");
    if (f) {
        fprintf(f, "Hello World\nLine 2\n");
        fclose(f);
    }

    TEditWindow *ew = (TEditWindow *)calloc(1, sizeof(TEditWindow));
    ASSERT_TRUE(ew != NULL);
    teditwnd_init(ew, tv_rect(0, 0, 60, 20), tmppath, 0);

    /* Editor should have loaded the file content */
    EXPECT_TRUE(ew->editor != NULL);
    EXPECT_TRUE(ew->editor->bufLen > 0);

    /* Clean up */
    remove(tmppath);
    teardown_program();
}
