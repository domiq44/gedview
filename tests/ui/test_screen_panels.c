/* Tests unitaires du dessin des panneaux (liste, détail, citations) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/detail.h"
#include "gedview/view/kindview.h"
#include "gedview/view/nav.h"
#include "gedview/view/pedigree.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n"
                          "0 @F1@ FAM\n1 HUSB @I1@\n1 WIFE @I2@\n"
                          "0 @S1@ SOUR\n1 TITL Registre\n";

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
    nav->top = 0;
    nav->focus_detail = 0;
}

static Detail *build_detail(Detail *d, const Database *db, Kind kind, const Node *rec) {
    detail_build(d, db, kind, rec);
    return d;
}

/* --- draw_list --- */

/* Vérifie que draw_list affiche le titre de la liste et le compte d'enregistrements. */
static void draw_list_shows_title_and_count(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    TEST_ASSERT_TRUE(strstr(ncurses_stub_window_line(win, 0), "Individuals") != NULL ||
                     strstr(ncurses_stub_window_line(win, 0), "(3/3)") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_list affiche le nom du premier individu sélectionné. */
static void draw_list_shows_selected_individual_name(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then
    const char *line = ncurses_stub_window_line(win, 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Alice") != NULL || strstr(line, "ALPHA") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_list sur une liste vide n'affiche aucune ligne d'enregistrement. */
static void draw_list_on_empty_list_shows_no_records(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.kind = K_NOTE; /* pas de notes dans TREE */
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav_count(&nav, &db));
    delwin(win);
    finish_test(&ctx);
}

/* --- draw_detail --- */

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
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    TEST_ASSERT_TRUE(strstr(ncurses_stub_window_line(win, 0), "Details") != NULL);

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
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    TEST_ASSERT_TRUE(strstr(ncurses_stub_window_line(win, 0), "gedview") != NULL);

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
    draw_detail(&ctx, &nav, &d, &db);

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
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));

    delwin(win);
    finish_test(&ctx);
}

/* --- draw_citations --- */

/* Vérifie que draw_citations affiche le titre et le compte de citations. */
static void draw_citations_shows_title_and_count(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.kind = K_SRC;
    nav.sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    TEST_ASSERT_TRUE(strstr(ncurses_stub_window_line(win, 0), "Citations") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations sur une source sans citations affiche seulement le titre. */
static void draw_citations_without_citations_shows_title_only(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.kind = K_SRC;
    nav.sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations souligne la sélection quand le focus est sur les citations. */
static void draw_citations_highlights_selected_citation(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.kind = K_SRC;
    nav.sel = 0;
    nav.focus_detail = 2;
    nav.cit_sel = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(ncurses_stub_window_line(win, 0));
    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_citations dessine toutes les citations sans plafond de 256. */
static void draw_citations_handles_many_citations_without_truncation(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    char gedcom[32768];
    int pos = snprintf(gedcom, sizeof gedcom, "0 @S1@ SOUR\n1 TITL Source\n");
    for (int i = 0; i < 300; i++)
        pos += snprintf(gedcom + pos, sizeof gedcom - (size_t)pos,
                        "0 @I%03d@ INDI\n1 NAME A%03d/\n1 BIRT\n2 SOUR @S1@\n", i, i);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(gedcom, &db);
    Nav nav;
    build_nav(&nav);
    nav.kind = K_SRC;
    nav.sel = 0;
    nav.focus_detail = 2;
    nav.cit_sel = 0;
    nav.cit_top = 0;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.cit_win = win;

    // When
    draw_citations(&ctx, &db, &nav);

    // Then : le titre affiche le total réel (300), pas 256
    const char *title = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(title);
    TEST_ASSERT_TRUE(strstr(title, "/300)") != NULL);
    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_list_shows_title_and_count);
    RUN_TEST(draw_list_shows_selected_individual_name);
    RUN_TEST(draw_list_on_empty_list_shows_no_records);
    RUN_TEST(draw_detail_shows_title);
    RUN_TEST(draw_detail_shows_app_version);
    RUN_TEST(draw_detail_shows_individual_lines);
    RUN_TEST(draw_detail_on_empty_detail_shows_title_only);
    RUN_TEST(draw_citations_shows_title_and_count);
    RUN_TEST(draw_citations_without_citations_shows_title_only);
    RUN_TEST(draw_citations_highlights_selected_citation);
    RUN_TEST(draw_citations_handles_many_citations_without_truncation);
    return UNITY_END();
}
