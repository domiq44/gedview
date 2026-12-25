/* Tests unitaires de l'historique de navigation et du changement de vue (nav_history). */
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

/* --- nav_set_kind / focus --- */

/* Vérifie que nav_set_kind active la liste correspondant au type demandé. */
static void nav_set_kind_switches_the_displayed_list(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_set_kind(&nav, K_SRC);

    // Then
    TEST_ASSERT_EQUAL_INT(K_SRC, nav.kind);
}

/* Vérifie que revenir à une liste restaure sa sélection et son défilement précédents. */
static void nav_set_kind_restores_the_position_of_a_list_when_coming_back(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 2;
    nav.top = 1;

    // When
    nav_set_kind(&nav, K_FAM);
    int sel_in_families = nav.sel;
    nav_set_kind(&nav, K_INDI);

    // Then
    TEST_ASSERT_EQUAL_INT(0, sel_in_families);
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
    TEST_ASSERT_EQUAL_INT(1, nav.top);
}

/* Vérifie que changer de type rend le focus à la liste. */
static void nav_set_kind_gives_the_focus_back_to_the_list(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;

    // When
    nav_set_kind(&nav, K_FAM);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie qu'un changement de type réinitialise la sélection et le défilement du détail. */
static void nav_set_kind_resets_the_detail_position(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 3;
    nav.det_top = 1;

    // When
    nav_set_kind(&nav, K_FAM);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.det_top);
}

/* --- nav_back --- */

/* Vérifie que le retour arrière restaure les enregistrements visités et leur lien sélectionné. */
static void nav_back_restores_each_linked_record_in_order(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    nav.det_sel = 1;
    Line individual_lines[] = {
        {"header", "", LINE_LINK_RECORD, 0, 0},
        {"FAMS: @F1@", "@F1@", LINE_LINK_RECORD, 0, 0},
    };
    Detail individual_detail = {.lines = individual_lines, .count = 2};
    nav_activate(&nav, &db, &individual_detail);
    Line family_lines[] = {{"HUSB: Bob", "@I2@", LINE_LINK_RECORD, 0, 0}};
    Detail family_detail = {.lines = family_lines, .count = 1};
    nav_activate(&nav, &db, &family_detail);

    // When
    nav_back(&nav);
    int first_kind = nav.kind;
    int first_det_sel = nav.det_sel;
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_FAM, first_kind);
    TEST_ASSERT_EQUAL_INT(0, first_det_sel);
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_STRING("@I1@", nav_current(&nav, &db)->xref);
    TEST_ASSERT_EQUAL_INT(1, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(1, nav.focus_detail);
}

/* Vérifie qu'un retour arrière sans visite de lien ne change pas la navigation. */
static void nav_back_does_nothing_when_history_is_empty(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que le dernier retour arrière vide l'historique et libère son tableau. */
static void nav_back_empties_the_history(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_set_kind(&nav, K_FAM);
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
    TEST_ASSERT_NULL(nav.history);
}

/* Vérifie que l'historique est borné : les plus anciennes entrées sont perdues. */
static void nav_history_keeps_at_most_the_limit_entries(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    for (int i = 0; i < 300; i++)
        nav_set_kind(&nav, i % 2 ? K_FAM : K_REPO);

    // Then
    TEST_ASSERT_EQUAL_INT(128, (int)nav.history_count);
}

/* Vérifie que le retour arrière restaure l'individu précédent après un déplacement dans la liste. */
static void nav_back_restores_the_previous_list_selection(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail d = {0};
    nav_move(&nav, &db, &d, 1);

    // When
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que le retour arrière restaure la vue et la sélection quittées. */
static void nav_back_restores_the_previous_view(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_set_kind(&nav, K_FAM);
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que nav_set_kind réinitialise cit_sel et cit_top. */
static void nav_set_kind_resets_citation_position(void) {
    // Given
    static const char *SRC_WITH_CITS = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 BIRT\n2 SOUR @S1@\n3 PAGE 10\n"
                                       "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 DEAT\n2 SOUR @S1@\n"
                                       "0 @S1@ SOUR\n1 TITL Source principale\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    nav.cit_sel = 3;
    nav.cit_top = 1;

    // When
    nav_set_kind(&nav, K_FAM);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.cit_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.cit_top);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_set_kind_switches_the_displayed_list);
    RUN_TEST(nav_set_kind_restores_the_position_of_a_list_when_coming_back);
    RUN_TEST(nav_set_kind_gives_the_focus_back_to_the_list);
    RUN_TEST(nav_set_kind_resets_the_detail_position);
    RUN_TEST(nav_back_restores_each_linked_record_in_order);
    RUN_TEST(nav_back_does_nothing_when_history_is_empty);
    RUN_TEST(nav_back_empties_the_history);
    RUN_TEST(nav_history_keeps_at_most_the_limit_entries);
    RUN_TEST(nav_back_restores_the_previous_list_selection);
    RUN_TEST(nav_back_restores_the_previous_view);
    RUN_TEST(nav_set_kind_resets_citation_position);
    return UNITY_END();
}
