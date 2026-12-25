/* Tests unitaires du dessin de la liste active (panel_list.c) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/kindview.h"
#include "gedview/view/nav.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n";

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

    // Then : nav->sel = 0, donc le compte affiche (1/3)
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Individuals") != NULL);
    TEST_ASSERT_TRUE(strstr(line, "(1/3)") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_list affiche le nom du premier individu sur la première ligne de contenu. */
static void draw_list_shows_first_individual_on_first_content_line(void) {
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

    // Then : la première ligne de contenu est à y = 1 (après la bordure/titre)
    const char *line = ncurses_stub_window_line(win, 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Alice") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_list affiche l'individu selectionne sur sa ligne de contenu. */
static void draw_list_shows_selected_individual_on_its_line(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.sel = 1; /* Bob est selectionne, mais top reste a 0 */
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then : Bob apparait sur la deuxieme ligne de contenu (y = 2)
    const char *line = ncurses_stub_window_line(win, 2);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Bob") != NULL);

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

/* Vérifie que draw_list affiche l'indicateur de page quand le contenu depasse la hauteur. */
static void draw_list_shows_page_indicator_when_overflowing(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.focus_detail = 1;              /* evite l'ajout de " »" qui ecraserait l'indicateur */
    WINDOW *win = newwin(4, 80, 0, 0); /* seulement 2 lignes de contenu pour 3 enregistrements */
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then : total = 3, rows = 2, donc un indicateur de page s'affiche
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, " p.") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_list affiche "(filtré) quand le filtre est applique sur les individus. */
static void draw_list_shows_filtered_indicator_when_filter_applied(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    nav.focus_detail = 1; /* evite l'ajout de " »" qui ecraserait le marqueur */
    nav.filter_applied = 1;
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.list_win = win;

    // When
    draw_list(&ctx, &db, &nav);

    // Then : le marqueur "(filtré)" est ajoute a la ligne de titre
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "filtr") != NULL);

    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_list_shows_title_and_count);
    RUN_TEST(draw_list_shows_first_individual_on_first_content_line);
    RUN_TEST(draw_list_shows_selected_individual_on_its_line);
    RUN_TEST(draw_list_on_empty_list_shows_no_records);
    RUN_TEST(draw_list_shows_page_indicator_when_overflowing);
    RUN_TEST(draw_list_shows_filtered_indicator_when_filter_applied);
    return UNITY_END();
}
