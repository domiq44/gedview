/* Tests unitaires du dessin du panneau de détail (panel_detail.c) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SEX F\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n";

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
    nav->sel = 0;
    nav->det_sel = 0;
    nav->det_top = 0;
    nav->focus_detail = 0;
}

static Detail *build_detail(Detail *d, const Database *db, Kind kind, const Node *rec) {
    detail_build(d, db, kind, rec);
    return d;
}

/* Vérifie que draw_detail affiche le titre du panneau de détail. */
static void draw_detail_shows_title(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, NULL);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Details") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche la version du programme. */
static void draw_detail_shows_app_version(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, NULL);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "gedview") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche les lignes de détail d'un individu. */
static void draw_detail_shows_individual_lines(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, NULL);

    // Then
    int found_name = 0;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && (strstr(line, "NAME") != NULL || strstr(line, "Alice") != NULL)) {
            found_name = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_name);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail avec un detail vide n'affiche que le titre. */
static void draw_detail_on_empty_detail_shows_title_only(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Nav nav;
    build_nav(&nav);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    d.count = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, NULL);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Details") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche un lien XREF valide vers un enregistrement existant. */
static void draw_detail_shows_valid_xref_link(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    const char *TREE2 = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 FAMS @F1@\n"
                        "0 @F1@ FAM\n1 HUSB @I1@\n1 WIFE @I2@\n"
                        "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE2, &db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, NULL);

    // Then : le XREF @F1@ apparait dans une ligne de détail (lien vers la famille)
    int found_link = 0;
    for (int y = 1; y < d.count && y < 15; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && strstr(line, "@F1@") != NULL) {
            found_link = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_link);

    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_detail_shows_title);
    RUN_TEST(draw_detail_shows_app_version);
    RUN_TEST(draw_detail_shows_individual_lines);
    RUN_TEST(draw_detail_on_empty_detail_shows_title_only);
    RUN_TEST(draw_detail_shows_valid_xref_link);
    return UNITY_END();
}
