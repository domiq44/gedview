/* Tests unitaires pour screen_status.c via le stub ncurses. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/ui/screen.h"
#include "gedview/ui/platform.h"
#include "gedview/view/nav.h"

static const char *GEDCOM_PATH = "/tmp/gedcom-test.ged";

static void init_screen(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
    start_color();
    init_pair(SCREEN_PAIR_STATUS, COLOR_WHITE, COLOR_BLUE);
}

static void finish_screen(void) {
    endwin();
    ncurses_stub_reset();
}

/* Vérifie que draw_status affiche le statut et le chemin complet quand HOME n'est pas défini. */
static void draw_status_affiche_statut_et_chemin_complet_sans_home(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 1;
    GEDVIEW_UNSETENV("HOME");
    init_screen();

    // When
    draw_status(&ctx, 0, NULL, GEDCOM_PATH);

    // Then : le statut (clé sans catalogue) et le chemin complet figurent sur la ligne de statut
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "STATUS") != NULL, "statut absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, GEDCOM_PATH) != NULL,
                             "chemin complet absent de la ligne de statut");

    finish_screen();
    GEDVIEW_SETENV("HOME", "/tmp");
}

/* Vérifie que draw_status raccourcit le chemin en ~/ quand HOME est défini. */
static void draw_status_raccourcit_chemin_en_tilde_quand_home_est_defini(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 1;
    GEDVIEW_SETENV("HOME", "/home/utilisateur");
    const char *chemin = "/home/utilisateur/fichier.ged";
    init_screen();

    // When
    draw_status(&ctx, 0, NULL, chemin);

    // Then : le statut et le chemin raccourci figurent sur la ligne de statut
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "STATUS") != NULL, "statut absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "~/fichier.ged") != NULL,
                             "chemin raccourci absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "/home/utilisateur") == NULL,
                             "chemin complet present alors qu'il devrait etre raccourci");

    finish_screen();
    GEDVIEW_UNSETENV("HOME");
}

/* Vérifie que draw_status avec un chemin NULL n'affiche pas le chemin et ne crash pas. */
static void draw_status_chemin_null_ne_crash_pas(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 1;
    GEDVIEW_UNSETENV("HOME");
    init_screen();

    // When
    draw_status(&ctx, 0, NULL, NULL);

    // Then : seul le statut figure sur la ligne de statut, pas de separateur ni de chemin
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "STATUS") != NULL, "statut absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, " | ") == NULL, "separateur present sans chemin");

    finish_screen();
    GEDVIEW_SETENV("HOME", "/tmp");
}

/* Vérifie que draw_status affiche le statut arbre quand tree est non nul. */
static void draw_status_affiche_statut_arbre_quand_tree_non_nul(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 1;
    GEDVIEW_UNSETENV("HOME");
    init_screen();

    // When
    draw_status(&ctx, 1, NULL, GEDCOM_PATH);

    // Then : la cle du statut arbre figure sur la ligne de statut
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "STATUS_TREE") != NULL,
                             "statut arbre absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, GEDCOM_PATH) != NULL, "chemin absent de la ligne de statut");

    finish_screen();
    GEDVIEW_SETENV("HOME", "/tmp");
}

/* Vérifie que draw_status affiche le statut meme quand les couleurs sont desactivees. */
static void draw_status_affiche_statut_quand_couleurs_desactivees(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 0;
    GEDVIEW_UNSETENV("HOME");
    init_screen();

    // When
    draw_status(&ctx, 0, NULL, GEDCOM_PATH);

    // Then : le statut et le chemin figurent sur la ligne de statut sans planter
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, "STATUS") != NULL, "statut absent de la ligne de statut");
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, GEDCOM_PATH) != NULL, "chemin absent de la ligne de statut");

    finish_screen();
    GEDVIEW_SETENV("HOME", "/tmp");
}

/* Vérifie que draw_status affiche le statut de filtre quand le filtre est applique, sans panneau ouvert. */
static void draw_status_affiche_statut_filtre_quand_filtre_applique(void) {
    // Given
    ScreenCtx ctx = {0};
    ctx.colors_enabled = 1;
    GEDVIEW_UNSETENV("HOME");
    init_screen();
    Nav nav;
    nav_init(&nav);
    nav.filter_applied = 1;

    // When
    draw_status(&ctx, 0, &nav, GEDCOM_PATH);

    // Then : la ligne commence par le statut de filtre, pas le statut simple
    const char *line = ncurses_stub_stdscr_line(LINES - 1);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strncmp(line, "STATUS_FILTER", 13) == 0,
                             "le statut de filtre devrait figur en tete de ligne");

    finish_screen();
    GEDVIEW_SETENV("HOME", "/tmp");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_status_affiche_statut_et_chemin_complet_sans_home);
    RUN_TEST(draw_status_raccourcit_chemin_en_tilde_quand_home_est_defini);
    RUN_TEST(draw_status_chemin_null_ne_crash_pas);
    RUN_TEST(draw_status_affiche_statut_arbre_quand_tree_non_nul);
    RUN_TEST(draw_status_affiche_statut_quand_couleurs_desactivees);
    RUN_TEST(draw_status_affiche_statut_filtre_quand_filtre_applique);
    return UNITY_END();
}
