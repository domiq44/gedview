/* Tests unitaires de l'activation de liens et de la sélection d'individus (nav_activate). */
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

static const char *SRC_WITH_CITS = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 BIRT\n2 SOUR @S1@\n3 PAGE 10\n"
                                   "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 DEAT\n2 SOUR @S1@\n"
                                   "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 BIRT\n2 SOUR @S2@\n"
                                   "0 @S1@ SOUR\n1 TITL Source principale\n"
                                   "0 @S2@ SOUR\n1 TITL Source secondaire\n";

/* --- nav_select_individual --- */

/* Vérifie que l'individu ciblé est sélectionné et que l'ancienne position entre dans l'historique. */
static void nav_select_individual_selects_the_target_and_records_history(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 3;
    nav.det_top = 2;

    // When
    nav_select_individual(&nav, &db, db_find(&db, "@I3@"));

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@I3@", nav_current(&nav, &db)->xref);
    TEST_ASSERT_EQUAL_INT(1, (int)nav.history_count);
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.det_top);
}

/* Vérifie que la sélection d'un individu hors du filtre actif désactive le filtre
   et sélectionne bien l'individu ciblé (régression). */
static void nav_select_individual_clears_filter_when_target_is_filtered_out(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.filter_count = 1;
    strncpy(nav.filter[0].tag, "NAME", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "Alice", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav_filter_apply(&nav);

    // When
    nav_select_individual(&nav, &db, db_find(&db, "@I2@"));

    // Then
    TEST_ASSERT_FALSE(nav.filter_applied);
    TEST_ASSERT_EQUAL_STRING("@I2@", nav_current(&nav, &db)->xref);
}

/* Vérifie que sélectionner l'individu déjà sélectionné n'ajoute rien à l'historique. */
static void nav_select_individual_does_not_record_history_when_the_selection_is_unchanged(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_select_individual(&nav, &db, db_find(&db, "@I2@"));

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
}

/* Vérifie qu'un enregistrement qui n'est pas un individu laisse la sélection inchangée. */
static void nav_select_individual_ignores_a_node_that_is_not_an_individual(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_select_individual(&nav, &db, db_find(&db, "@F1@"));

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
}

/* Vérifie qu'un enregistrement inconnu (NULL) laisse la sélection inchangée. */
static void nav_select_individual_ignores_an_unknown_node(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_select_individual(&nav, &db, db_find(&db, "@I9@"));

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
}

/* --- nav_activate --- */

/* Vérifie qu'Entrée depuis la liste donne le focus au panneau de détail. */
static void nav_activate_from_the_list_gives_the_focus_to_the_detail(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    Detail d = {0};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.focus_detail);
}

/* Vérifie qu'activer un lien d'individu ouvre sa liste et le sélectionne. */
static void nav_activate_on_a_link_to_an_individual_selects_that_individual(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    Line lines[2] = {
        {"header", "", LINE_LINK_RECORD, 0, 0},
        {"HUSB: Carol", "@I3@", LINE_LINK_RECORD, 0, 0},
    };
    Detail d = {.lines = lines, .count = 2};
    nav.det_sel = 1;

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
}

/* Vérifie qu'un lien vers un autre type ouvre la liste correspondante. */
static void nav_activate_on_a_link_to_another_kind_switches_to_that_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    Line lines[1] = {{"FAMS: @F1@", "@F1@", LINE_LINK_RECORD, 0, 0}};
    Detail d = {.lines = lines, .count = 1};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_FAM, nav.kind);
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
    TEST_ASSERT_EQUAL_INT(1, nav.focus_detail);
}

/* Vérifie qu'activer une ligne sans lien ne modifie pas la navigation. */
static void nav_activate_on_a_line_without_link_changes_nothing(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    nav.sel = 1;
    Line lines[1] = {{"OCCU: Farmer", "", LINE_LINK_RECORD, 0, 0}};
    Detail d = {.lines = lines, .count = 1};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'un lien vers un XREF inconnu ne modifie pas la navigation. */
static void nav_activate_on_a_link_to_an_unknown_record_changes_nothing(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.focus_detail = 1;
    nav.sel = 1;
    Line lines[1] = {{"NOTE: @N9@", "@N9@", LINE_LINK_RECORD, 0, 0}};
    Detail d = {.lines = lines, .count = 1};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie que suivre un lien puis revenir restaure la position de la liste quittée. */
static void nav_activate_keeps_the_position_of_the_list_it_leaves(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;
    nav.focus_detail = 1;
    Line lines[1] = {{"SOUR: Registre", "@S1@", LINE_LINK_RECORD, 0, 0}};
    Detail d = {.lines = lines, .count = 1};

    // When
    nav_activate(&nav, &db, &d);
    nav_set_kind(&nav, K_INDI);

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* --- citations (focus == 2, kind == K_SRC) --- */

/* Vérifie que nav_toggle_focus cycle liste → détail → citations → liste dans la vue Sources. */
static void nav_toggle_focus_cycles_list_detail_citations_in_source_view(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);

    // When
    nav_toggle_focus(&nav);
    int after_detail = nav.focus_detail;
    nav_toggle_focus(&nav);
    int after_citations = nav.focus_detail;
    nav_toggle_focus(&nav);
    int back_to_list = nav.focus_detail;

    // Then
    TEST_ASSERT_EQUAL_INT(1, after_detail);
    TEST_ASSERT_EQUAL_INT(2, after_citations);
    TEST_ASSERT_EQUAL_INT(0, back_to_list);
}

/* Vérifie que nav_toggle_focus reste binaire liste/détail hors vue Sources. */
static void nav_toggle_focus_stays_binary_outside_source_view(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_toggle_focus(&nav);
    int after_first = nav.focus_detail;
    nav_toggle_focus(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(1, after_first);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que nav_activate avec focus citations bascule vers la vue Citations. */
static void nav_activate_from_citations_switches_to_citation_view(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    nav.cit_sel = 0;
    Detail d = {0};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_CITA, nav.kind);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que nav_activate depuis les citations sélectionne la bonne citation dans la vue K_CITA. */
static void nav_activate_from_citations_selects_the_correct_citation_index(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.focus_detail = 2;
    nav.cit_sel = 1; /* deuxième citation de @S1@ (celle de @I2@) */
    Detail d = {0};

    // When
    nav_activate(&nav, &db, &d);

    // Then
    TEST_ASSERT_EQUAL_INT(K_CITA, nav.kind);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
    /* La citation sélectionnée est la 2ème de @S1@, index 1 dans la liste K_CITA. */
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie que nav_back restaure l'état des citations. */
static void nav_back_restores_citation_focus_and_selection(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SRC_WITH_CITS, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    nav_restore_record(&nav, &db, K_SRC, "@S1@");
    nav.sel = 0;
    nav.focus_detail = 2;
    nav.cit_sel = 1;
    nav.cit_top = 0;

    // When
    nav_set_kind(&nav, K_FAM);
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_SRC, nav.kind);
    TEST_ASSERT_EQUAL_INT(2, nav.focus_detail);
    TEST_ASSERT_EQUAL_INT(1, nav.cit_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_select_individual_selects_the_target_and_records_history);
    RUN_TEST(nav_select_individual_clears_filter_when_target_is_filtered_out);
    RUN_TEST(nav_select_individual_does_not_record_history_when_the_selection_is_unchanged);
    RUN_TEST(nav_select_individual_ignores_a_node_that_is_not_an_individual);
    RUN_TEST(nav_select_individual_ignores_an_unknown_node);
    RUN_TEST(nav_activate_from_the_list_gives_the_focus_to_the_detail);
    RUN_TEST(nav_activate_on_a_link_to_an_individual_selects_that_individual);
    RUN_TEST(nav_activate_on_a_link_to_another_kind_switches_to_that_list);
    RUN_TEST(nav_activate_on_a_line_without_link_changes_nothing);
    RUN_TEST(nav_activate_on_a_link_to_an_unknown_record_changes_nothing);
    RUN_TEST(nav_activate_keeps_the_position_of_the_list_it_leaves);
    RUN_TEST(nav_toggle_focus_cycles_list_detail_citations_in_source_view);
    RUN_TEST(nav_toggle_focus_stays_binary_outside_source_view);
    RUN_TEST(nav_activate_from_citations_switches_to_citation_view);
    RUN_TEST(nav_activate_from_citations_selects_the_correct_citation_index);
    RUN_TEST(nav_back_restores_citation_focus_and_selection);
    return UNITY_END();
}
