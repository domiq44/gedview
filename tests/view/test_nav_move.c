/* Tests unitaires du déplacement et du défilement de la sélection (nav_move). */
#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/nav.h"

#include <string.h>

/* Individus triés : Alice (I1), Bob (I2), Carol (I3). Une famille F1, une source S1. */
static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n"
                          "0 @F1@ FAM\n1 HUSB @I2@\n1 WIFE @I1@\n"
                          "0 @S1@ SOUR\n1 TITL Registre\n";

#define FAR (1 << 30)

/* Enregistrement avec deux CONT dans un ADDR : 6 lignes d'affichage pour 2 nœuds. */
static const char *MULTILINE_TREE =
    "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 ADDR 1 rue\n2 CONT Impasse HOUPER\n2 CONT "
    "Bringuezac\n1 PHON 02 69 69 69 69\n";

/* --- nav_move --- */

/* Vérifie qu'un déplacement vers le bas sélectionne l'élément suivant. */
static void nav_move_down_selects_the_next_item(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'un déplacement vers le bas ne dépasse pas le dernier élément. */
static void nav_move_down_stops_at_the_last_item(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 2;
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
}

/* Vérifie qu'un déplacement vers le haut ne précède pas le premier élément. */
static void nav_move_up_stops_at_the_first_item(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, -1);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie qu'un grand delta place la sélection à la borne correspondante. */
static void nav_move_by_a_huge_delta_jumps_to_the_ends(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, FAR);
    int at_end = nav.sel;
    nav_move(&nav, &db, &d, -FAR);

    // Then
    TEST_ASSERT_EQUAL_INT(2, at_end);
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie qu'un déplacement dans une liste vide conserve la sélection à zéro. */
static void nav_move_on_an_empty_list_keeps_the_selection_at_zero(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_NOTE);
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie qu'un déplacement dans la liste remet la sélection du détail à zéro. */
static void nav_move_in_the_list_resets_the_detail_position(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 4;
    nav.det_top = 2;
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.det_top);
}

/* Vérifie qu'un déplacement dans le détail ne change pas la sélection de liste. */
static void nav_move_in_the_detail_moves_the_detail_selection_only(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    Detail d = {.count = 5};

    // When
    nav_move(&nav, &db, &d, 2);

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie que la sélection du détail ne dépasse pas sa dernière ligne. */
static void nav_move_in_the_detail_stops_at_the_last_line(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    Detail d = {.count = 5};

    // When
    nav_move(&nav, &db, &d, FAR);

    // Then
    TEST_ASSERT_EQUAL_INT(4, nav.det_sel);
}

/* --- nav_scroll --- */

/* Vérifie que le défilement descend pour garder la sélection de liste visible. */
static void nav_scroll_moves_the_window_down_to_keep_the_selection_visible(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 10;
    Detail d = {.count = 1};

    // When
    nav_scroll(&nav, NULL, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(6, nav.top);
}

/* Vérifie que le défilement remonte pour garder la sélection de liste visible. */
static void nav_scroll_moves_the_window_up_to_keep_the_selection_visible(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.top = 8;
    nav.sel = 3;
    Detail d = {.count = 1};

    // When
    nav_scroll(&nav, NULL, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(3, nav.top);
}

/* Vérifie que le défilement ne bouge pas si la sélection est déjà visible. */
static void nav_scroll_leaves_the_window_alone_when_the_selection_is_visible(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.top = 4;
    nav.sel = 6;
    Detail d = {.count = 1};

    // When
    nav_scroll(&nav, NULL, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(4, nav.top);
}

/* Vérifie que le défilement du détail garde sa ligne sélectionnée à l'écran. */
static void nav_scroll_keeps_the_detail_selection_visible(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 9;
    Detail d = {.count = 20};

    // When
    nav_scroll(&nav, NULL, &d, 4);

    // Then
    TEST_ASSERT_EQUAL_INT(6, nav.det_top);
}

/* Vérifie que la sélection du détail est ramenée dans les limites de ses lignes. */
static void nav_scroll_clamps_the_detail_selection_to_the_number_of_lines(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 9;
    Detail d = {.count = 3};

    // When
    nav_scroll(&nav, NULL, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.det_sel);
}

/* Vérifie que l'absence de lignes remet la sélection du détail à zéro. */
static void nav_scroll_resets_the_detail_selection_when_there_are_no_lines(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 4;
    Detail d = {.count = 0};

    // When
    nav_scroll(&nav, NULL, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
}

/* --- défilement de la vue GEDCOM (lignes aplaties) --- */

/* Vérifie que le déplacement du détail GEDCOM utilise le nombre de lignes aplaties des CONT. */
static void nav_move_in_gedcom_view_uses_the_flattened_line_count(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(MULTILINE_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.sel = 0;
    nav.focus_detail = 1;
    nav.detail_gedcom = 1;
    nav.det_sel = 1;
    Detail d = {.count = 2};

    // When
    nav_move(&nav, &db, &d, FAR);

    // Then
    TEST_ASSERT_EQUAL_INT(5, nav.det_sel);
}

/* Vérifie que le défilement du détail GEDCOM clampe à la dernière ligne aplatie. */
static void nav_scroll_in_gedcom_view_clamps_to_the_flattened_line_count(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(MULTILINE_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.focus_detail = 1;
    nav.detail_gedcom = 1;
    nav.det_sel = 9;
    Detail d = {.count = 2};

    // When
    nav_scroll(&nav, &db, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(5, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(1, nav.det_top);
}

/* --- citations (focus == 2, kind == K_SRC) --- */

static const char *SRC_WITH_CITS = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 BIRT\n2 SOUR @S1@\n3 PAGE 10\n"
                                   "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 DEAT\n2 SOUR @S1@\n"
                                   "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 BIRT\n2 SOUR @S2@\n"
                                   "0 @S1@ SOUR\n1 TITL Source principale\n"
                                   "0 @S2@ SOUR\n1 TITL Source secondaire\n";

/* Vérifie que nav_move déplace la sélection dans les citations quand le focus est sur elles. */
static void nav_move_moves_the_selection_in_citations(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);
    int first = nav.cit_sel;
    nav_move(&nav, &db, &d, 1);
    int second = nav.cit_sel;
    nav_move(&nav, &db, &d, -1);
    int third = nav.cit_sel;

    // Then
    TEST_ASSERT_EQUAL_INT(1, first);
    TEST_ASSERT_EQUAL_INT(1, second);
    TEST_ASSERT_EQUAL_INT(0, third);
}

/* Vérifie que nav_move dans les citations s'arrête à la dernière. */
static void nav_move_in_citations_stops_at_the_last_one(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    nav.cit_sel = 1;
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.cit_sel);
}

/* Vérifie que nav_scroll borne cit_sel et ajuste cit_top. */
static void nav_scroll_bounds_cit_sel_and_adjusts_cit_top(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    nav.cit_sel = 9;
    Detail d = {.count = 1};

    // When
    nav_scroll(&nav, &db, &d, 5);

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.cit_sel);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_move_down_selects_the_next_item);
    RUN_TEST(nav_move_down_stops_at_the_last_item);
    RUN_TEST(nav_move_up_stops_at_the_first_item);
    RUN_TEST(nav_move_by_a_huge_delta_jumps_to_the_ends);
    RUN_TEST(nav_move_on_an_empty_list_keeps_the_selection_at_zero);
    RUN_TEST(nav_move_in_the_list_resets_the_detail_position);
    RUN_TEST(nav_move_in_the_detail_moves_the_detail_selection_only);
    RUN_TEST(nav_move_in_the_detail_stops_at_the_last_line);
    RUN_TEST(nav_scroll_moves_the_window_down_to_keep_the_selection_visible);
    RUN_TEST(nav_scroll_moves_the_window_up_to_keep_the_selection_visible);
    RUN_TEST(nav_scroll_leaves_the_window_alone_when_the_selection_is_visible);
    RUN_TEST(nav_scroll_keeps_the_detail_selection_visible);
    RUN_TEST(nav_scroll_clamps_the_detail_selection_to_the_number_of_lines);
    RUN_TEST(nav_scroll_resets_the_detail_selection_when_there_are_no_lines);
    RUN_TEST(nav_move_moves_the_selection_in_citations);
    RUN_TEST(nav_move_in_citations_stops_at_the_last_one);
    RUN_TEST(nav_scroll_bounds_cit_sel_and_adjusts_cit_top);
    return UNITY_END();
}
