/* Tests unitaires de l'orchestration de session (chargement et boucle) via le stub ncurses. */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"
#include "gedview/ui/session.h"

static const char *RECORDS = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n0 TRLR\n";

/* Renvoie l'indice du premier événement ncurses nommé name, ou -1 s'il est absent. */
static int first_event(const char *name) {
    for (int i = 0; i < ncurses_stub_event_count(); i++)
        if (strcmp(ncurses_stub_event_at(i), name) == 0) return i;
    return -1;
}

/* Libère un contexte d'affichage géré par TL_AUTOCLEAN (l'attribut reçoit l'adresse de la variable). */
static void free_screen_ctx(ScreenCtx **ctx) { screen_ctx_destroy(*ctx); }

/* Vérifie que session_load remet le nombre de lignes ignorées dans le compteur de sortie. */
static void session_load_counts_ignored_lines(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "bad.ged",
             "0 HEAD\n1 CHAR UTF-8\n0 @I1@ INDI\n1 NAME Alice/ALPHA/\n"
             "this line is garbage\n0 TRLR\n");
    char path[PATH_MAX + 32];
    snprintf(path, sizeof path, "%s/bad.ged", dir);
    Node *root = NULL;
    Database db;
    size_t ignored = 0;

    // When
    int ok = session_load(path, &root, &db, &ignored);

    // Then
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL_INT(1, (int)ignored);
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_INDI].count);
    gedcom_free(root);
    db_destroy(&db);
}

/* Vérifie que session_run ouvre ncurses avant le modal et avant le premier dessin. */
static void session_run_opens_ncurses_before_warning(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(RECORDS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail detail TL_AUTOCLEAN(detail_destroy) = {0};
    const InputHooks hooks = {0};
    ScreenCtx *ctx TL_AUTOCLEAN(free_screen_ctx) = screen_ctx_create();
    TEST_ASSERT_NOT_NULL(ctx);
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('q'); /* ferme le modal */
    ncurses_stub_simulate_getch('q'); /* termine la boucle */

    // When
    int rc = session_run(ctx, &db, &nav, &detail, &hooks, "ignored.ged", 2);

    // Then : initscr d'abord, le modal lu avant le premier redraw, puis fermeture
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_STRING("initscr", ncurses_stub_event_at(0));
    int first_getch = first_event("getch");
    int first_clear = first_event("clear");
    int endwin = first_event("endwin");
    TEST_ASSERT_NOT_EQUAL(-1, first_getch);
    TEST_ASSERT_NOT_EQUAL(-1, first_clear);
    TEST_ASSERT_NOT_EQUAL(-1, endwin);
    TEST_ASSERT_LESS_THAN_INT(first_clear, first_getch);
    TEST_ASSERT_EQUAL_INT(ncurses_stub_event_count() - 1, endwin);
}

/* Vérifie qu'aucun modal n'est affiché avant le premier dessin sans lignes ignorées. */
static void session_run_skips_modal_without_ignored_lines(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(RECORDS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail detail TL_AUTOCLEAN(detail_destroy) = {0};
    const InputHooks hooks = {0};
    ScreenCtx *ctx TL_AUTOCLEAN(free_screen_ctx) = screen_ctx_create();
    TEST_ASSERT_NOT_NULL(ctx);
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('q'); /* termine la boucle */

    // When
    int rc = session_run(ctx, &db, &nav, &detail, &hooks, "clean.ged", 0);

    // Then : le premier getch est celui de la boucle, après le premier redraw
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_STRING("initscr", ncurses_stub_event_at(0));
    int first_getch = first_event("getch");
    int first_clear = first_event("clear");
    TEST_ASSERT_NOT_EQUAL(-1, first_getch);
    TEST_ASSERT_NOT_EQUAL(-1, first_clear);
    TEST_ASSERT_GREATER_THAN_INT(first_clear, first_getch);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(session_load_counts_ignored_lines);
    RUN_TEST(session_run_opens_ncurses_before_warning);
    RUN_TEST(session_run_skips_modal_without_ignored_lines);
    return UNITY_END();
}
