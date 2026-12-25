/* Tests unitaires du dessin du panneau de filtre (panel_filter.c) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/nav.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SEX F\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 SEX M\n";

static void init_test(ScreenCtx *ctx) {
    lang_init("en");
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
    start_color();
    init_pair(SCREEN_PAIR_FRAME, COLOR_CYAN, -1);
    init_pair(SCREEN_PAIR_TITLE, COLOR_GREEN, -1);
    init_pair(SCREEN_PAIR_LINK, COLOR_YELLOW, -1);
    init_pair(SCREEN_PAIR_STATUS, COLOR_WHITE, COLOR_BLUE);
    init_pair(SCREEN_PAIR_SELECTED, COLOR_BLACK, COLOR_CYAN);
    ctx->colors_enabled = 1;
}

static void finish_test(ScreenCtx *ctx) {
    endwin();
    ncurses_stub_reset();
    (void)ctx;
}

static void build_db(Database *db) { fx_database(TREE, db); }

static void build_nav(Nav *nav) {
    nav_init(nav);
    nav->kind = K_INDI;
    nav->filter_panel = 1;
    nav->filter_count = 0;
    nav->filter_field_sel = 0;
    nav->filter_edit_value = 1;
    nav->filter_applied = 0;
}

/* Vérifie que draw_filter affiche le titre du panneau de filtre. */
static void draw_filter_shows_title(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.filter_win = win;

    // When
    draw_filter(&ctx, &nav);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Filtre") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_filter affiche un champ de filtre avec son label et sa valeur. */
static void draw_filter_shows_field_label_and_value(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.filter_count = 1;
    snprintf(nav.filter[0].tag, sizeof nav.filter[0].tag, "NAME");
    snprintf(nav.filter[0].value, sizeof nav.filter[0].value, "Alice");
    nav.filter_field_sel = 0;
    nav.filter_edit_value = 1;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.filter_win = win;

    // When
    draw_filter(&ctx, &nav);

    // Then
    int found_name = 0;
    int found_value = 0;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line) {
            if (strstr(line, "Name") != NULL || strstr(line, "NAME") != NULL) found_name = 1;
            if (strstr(line, "Alice") != NULL) found_value = 1;
        }
    }
    TEST_ASSERT_TRUE(found_name);
    TEST_ASSERT_TRUE(found_value);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_filter affiche le bouton Filtrer en bas du panneau. */
static void draw_filter_shows_filter_button(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.filter_count = 0;
    nav.filter_field_sel = 0; /* sur le bouton quand filter_count == 0 */
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.filter_win = win;

    // When
    draw_filter(&ctx, &nav);

    // Then
    int found_button = 0;
    for (int y = 1; y < 24; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && strstr(line, "Filtrer") != NULL) {
            found_button = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_button);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_filter affiche le curseur de saisie sur la valeur en édition. */
static void draw_filter_shows_cursor_on_editing_value(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.filter_count = 1;
    snprintf(nav.filter[0].tag, sizeof nav.filter[0].tag, "NAME");
    snprintf(nav.filter[0].value, sizeof nav.filter[0].value, "Ali");
    nav.filter_field_sel = 0;
    nav.filter_edit_value = 1;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.filter_win = win;

    // When
    draw_filter(&ctx, &nav);

    // Then
    int found_cursor = 0;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && strstr(line, "_") != NULL && strstr(line, "Ali") != NULL) {
            found_cursor = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_cursor);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_filter avec plusieurs champs affiche chaque label sur sa propre ligne. */
static void draw_filter_shows_each_field_on_its_own_line(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.filter_count = 2;
    snprintf(nav.filter[0].tag, sizeof nav.filter[0].tag, "NAME");
    snprintf(nav.filter[0].value, sizeof nav.filter[0].value, "Alice");
    snprintf(nav.filter[1].tag, sizeof nav.filter[1].tag, "SEX");
    snprintf(nav.filter[1].value, sizeof nav.filter[1].value, "F");
    nav.filter_field_sel = 0;
    nav.filter_edit_value = 1;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.filter_win = win;

    // When
    draw_filter(&ctx, &nav);

    // Then
    int line_with_name = -1;
    int line_with_sex = -1;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line) {
            if (strstr(line, "Alice") != NULL) line_with_name = y;
            if (strstr(line, "F") != NULL) line_with_sex = y;
        }
    }
    TEST_ASSERT_TRUE(line_with_name >= 0);
    TEST_ASSERT_TRUE(line_with_sex >= 0);
    TEST_ASSERT_TRUE(line_with_sex > line_with_name);

    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_filter_shows_title);
    RUN_TEST(draw_filter_shows_field_label_and_value);
    RUN_TEST(draw_filter_shows_filter_button);
    RUN_TEST(draw_filter_shows_cursor_on_editing_value);
    RUN_TEST(draw_filter_shows_each_field_on_its_own_line);
    return UNITY_END();
}
