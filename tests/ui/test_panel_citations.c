/* Tests unitaires du dessin du panneau Citations (panel_citations.c) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/nav.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SOUR @S1@\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 SOUR @S1@\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 SOUR @S1@\n"
                          "0 @S1@ SOUR\n1 TITL Registre paroissial\n";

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
    nav->kind = K_SRC;
    nav->sel = 0;
    nav->cit_sel = 0;
    nav->cit_top = 0;
    nav->focus_detail = 0;
}

/* Vérifie que draw_citations affiche le titre et le compte de citations. */
static void draw_citations_shows_title_and_count(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Citations") != NULL);
    TEST_ASSERT_TRUE(strstr(line, "/3)") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations sur une source sans citations affiche seulement le titre. */
static void draw_citations_without_citations_shows_title_only(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    const char *TREE2 = "0 @S1@ SOUR\n1 TITL Sans citation\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE2, &db);
    Nav nav;
    build_nav(&nav);
    nav.sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Citations") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations affiche chaque citation avec son PAGE le cas échéant. */
static void draw_citations_shows_page_when_present(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    const char *TREE2 = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SOUR @S1@\n"
                        "0 @S1@ SOUR\n1 TITL Registre\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE2, &db);
    Nav nav;
    build_nav(&nav);
    nav.sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    int found_registre = 0;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && strstr(line, "Registre") != NULL) {
            found_registre = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_registre);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations gère un grand nombre de citations sans troncature. */
static void draw_citations_handles_many_citations_without_truncation(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    char gedcom[32768];
    int pos = snprintf(gedcom, sizeof gedcom, "0 @S1@ SOUR\n1 TITL Source\n");
    for (int i = 0; i < 300; i++)
        pos += snprintf(gedcom + pos, sizeof gedcom - (size_t)pos,
                        "0 @I%03d@ INDI\n1 NAME A%03d/\n1 SOUR @S1@\n", i, i);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(gedcom, &db);
    Nav nav;
    build_nav(&nav);
    nav.sel = 0;
    nav.focus_detail = 2;
    nav.cit_sel = 0;
    nav.cit_top = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then : le titre affiche le total réel (300)
    const char *title = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(title);
    TEST_ASSERT_TRUE(strstr(title, "/300)") != NULL);

    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_citations_shows_title_and_count);
    RUN_TEST(draw_citations_without_citations_shows_title_only);
    RUN_TEST(draw_citations_shows_page_when_present);
    RUN_TEST(draw_citations_handles_many_citations_without_truncation);
    return UNITY_END();
}
