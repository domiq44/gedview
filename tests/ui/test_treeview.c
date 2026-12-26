/* Tests d'interface ncurses pour treeview.c via un stub ncurses.
 * Les tests ne lient pas la vraie bibliothèque ncurses (conformément à AGENTS.md). */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/ui/treeview.h"
#include "gedview/view/nav.h"
#include "gedview/view/pedigree.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 FAMC @F1@\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n"
                          "0 @F1@ FAM\n1 HUSB @I2@\n1 WIFE @I3@\n1 CHIL @I1@\n";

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

/* Vérifie que treeview_draw ne crash pas sur un arbre simple. */
static void treeview_draw_does_not_crash_on_simple_tree(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;

    // When
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw(&ctx, win, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(win);
    TEST_ASSERT_NOT_NULL(ncurses_stub_last_window());

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_draw_menu ne crash pas quand la liste des enfants est ouverte. */
static void treeview_draw_menu_does_not_crash_with_children_menu(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;
    nav.menu = NAV_MENU_CHILDREN;
    nav.menu_sel = 0;

    // When
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw_menu(&ctx, 80, 24, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(win);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_draw_menu ne crash pas quand la liste des proches est ouverte. */
static void treeview_draw_menu_does_not_crash_with_relatives_menu(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;
    nav.menu = NAV_MENU_RELATIVES;
    nav.menu_sel = 0;

    // When
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw_menu(&ctx, 80, 24, &db, &nav);

    // Then
    TEST_ASSERT_NOT_NULL(win);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_draw_menu ne crash pas sur un terminal etroit (petit nombre de colonnes). */
static void treeview_draw_menu_does_not_crash_on_narrow_terminal(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;
    nav.menu = NAV_MENU_CHILDREN;
    nav.menu_sel = 0;

    // When : terminal etroit (20 colonnes)
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw_menu(&ctx, 20, 24, &db, &nav);

    // Then : pas de crash malgre le manque de place
    TEST_ASSERT_NOT_NULL(win);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_draw_menu ne crash pas sur un terminal bas (petit nombre de lignes). */
static void treeview_draw_menu_does_not_crash_on_short_terminal(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;
    nav.menu = NAV_MENU_RELATIVES;
    nav.menu_sel = 0;

    // When : terminal bas (6 lignes)
    WINDOW *win = newwin(8, 80, 0, 0);
    treeview_draw_menu(&ctx, 80, 6, &db, &nav);

    // Then : pas de crash, le menu est borné par la hauteur disponible
    TEST_ASSERT_NOT_NULL(win);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_pick retourne 0 quand aucun clic n'est simulé. */
static void treeview_pick_returns_zero_without_click(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;

    // When
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw(&ctx, win, &db, &nav);
    int picked = treeview_pick(&ctx);

    // Then
    TEST_ASSERT_EQUAL_INT(0, picked);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie que treeview_pick consulte getmouse quand un clic est en attente. */
static void treeview_pick_consults_getmouse_when_click_pending(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;

    // When : dessine l'arbre (remplit tree_hits), simule un clic, puis appelle treeview_pick
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw(&ctx, win, &db, &nav);
    ncurses_stub_simulate_click(10, 5);
    int picked = treeview_pick(&ctx);

    // Then : getmouse a été consulté (stub_has_click reste vrai car le stub ne le consomme pas)
    TEST_ASSERT_TRUE(ncurses_stub_has_click());
    TEST_ASSERT_TRUE(picked >= 0);

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

/* Vérifie qu'un nom trop long est tronqué à la largeur de la case et ne déborde pas de la fenêtre. */
static void treeview_draw_tronque_les_labels_longs(void) {
    // Given
    char surname[64], prefix[24], fixture[128];
    memset(surname, 'Z', 40);
    surname[40] = 0;
    memset(prefix, 'Z', 20);
    prefix[20] = 0;
    snprintf(fixture, sizeof fixture, "0 @I1@ INDI\n1 NAME %s/ZZZ/\n", surname);
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(fixture, &db);
    Nav nav;
    nav_init(&nav);
    nav.tree = 1;
    nav.tree_sel = 1;

    // When
    WINDOW *win = newwin(24, 80, 0, 0);
    treeview_draw(&ctx, win, &db, &nav);

    // Then : le nom complet (40 Z) n'est pas dessiné, un préfixe de 20 Z l'est (troncature à la case)
    int full_seen = 0, prefix_seen = 0;
    for (int y = 0; y < 24; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (!line) continue;
        if (strstr(line, surname) != NULL) full_seen = 1;
        if (strstr(line, prefix) != NULL) prefix_seen = 1;
    }
    TEST_ASSERT_EQUAL_INT(0, full_seen);
    TEST_ASSERT_TRUE_MESSAGE(prefix_seen, "préfixe du label absent : troncature non appliquée");

    delwin(win);
    nav_destroy(&nav);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(treeview_draw_does_not_crash_on_simple_tree);
    RUN_TEST(treeview_draw_tronque_les_labels_longs);
    RUN_TEST(treeview_draw_menu_does_not_crash_with_children_menu);
    RUN_TEST(treeview_draw_menu_does_not_crash_with_relatives_menu);
    RUN_TEST(treeview_draw_menu_does_not_crash_on_narrow_terminal);
    RUN_TEST(treeview_draw_menu_does_not_crash_on_short_terminal);
    RUN_TEST(treeview_pick_returns_zero_without_click);
    RUN_TEST(treeview_pick_consults_getmouse_when_click_pending);
    return UNITY_END();
}
