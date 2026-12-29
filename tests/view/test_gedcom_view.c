/* Tests unitaires de la sélection et de l'extraction de la section GEDCOM affichée. */
#include "support/fixtures.h"
#include "support/unity_support.h"

#include <string.h>

#include "gedview/core/alloc.h"
#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/view/gedcom.h"
#include "gedview/view/nav.h"

static const char *TREE =
    "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SOUR @S1@\n2 PAGE 418\n2 QUAY 1\n2 NOTE Note inline\n"
    "0 @S1@ SOUR\n1 TITL Source record\n";

static const char *NO_SOURCE_TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n";

static const char *MULTILINE_TREE =
    "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 ADDR 1 rue\n2 CONT Impasse HOUPER\n2 CONT "
    "Bringuezac\n1 SOUR @S1@\n2 PAGE 418\n";

static const char *CONC_TREE = "0 @I1@ INDI\n1 ADDR 1 rue\n2 CONC Impasse\n";

/* Configure nav avec la vue courante donnée. */
static void build_nav(Nav *nav, Kind kind, int focus, int cit_sel) {
    nav_init(nav);
    nav->kind = kind;
    nav->sel = 0;
    nav->focus_detail = focus;
    nav->cit_sel = cit_sel;
}

/* Vérifie qu'une ligne d'affichage porte le tag du nœud attendu. */
static void assert_line_tag(const GedcomLine *line, const char *tag) {
    TEST_ASSERT_EQUAL_STRING(tag, line->node->tag);
}

/* Vérifie qu'une ligne d'affichage porte la valeur segment attendue. */
static void assert_line_value(const GedcomLine *line, const char *expected) {
    TEST_ASSERT_EQUAL_STRING_LEN(expected, line->value, (int)strlen(expected));
}

/* Vérifie qu'une ligne d'affichage est la première ligne de son nœud. */
static void assert_not_continuation(const GedcomLine *line) { TEST_ASSERT_EQUAL_INT(0, line->continuation); }

/* Vérifie qu'une ligne d'affichage poursuit la valeur de son nœud. */
static void assert_continuation(const GedcomLine *line) { TEST_ASSERT_EQUAL_INT(1, line->continuation); }

/* Handler d'allocation silencieux pour les tests de dégradation. */
static void silent_alloc_handler(const char *operation) { (void)operation; }

/* Vérifie qu'en vue Sources le GEDCOM affiche l'entité Source (0 @S..@ SOUR) et non
   la citation inline, même quand le focus est sur le panel Citations. */
static void gedcom_section_build_shows_the_source_record_in_source_view(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    build_nav(&nav, K_SRC, 2, 0);
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_PTR(db.lists[K_SRC].items[0], section.root);
    TEST_ASSERT_EQUAL_INT(2, section.count);
    assert_line_tag(&section.lines[0], "SOUR");
    TEST_ASSERT_EQUAL_STRING("@S1@", section.lines[0].node->xref);
    assert_line_tag(&section.lines[1], "TITL");
    assert_line_value(&section.lines[1], "Source record");
    int has_page = 0;
    for (int i = 0; i < section.count; i++)
        if (strcmp(section.lines[i].node->tag, "PAGE") == 0) has_page = 1;
    TEST_ASSERT_FALSE(has_page);

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie que changer de citation dans le panel Citations ne change pas le GEDCOM
   affiché en vue Sources (la Source reste la même). */
static void gedcom_section_build_is_stable_when_changing_citation(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    build_nav(&nav, K_SRC, 2, 0);
    GedcomSection first = {0};
    GedcomSection second = {0};

    // When : on construit deux fois avec une sélection de citation différente
    nav.cit_sel = 0;
    int rc1 = gedcom_section_build(&first, &nav, &db);
    nav.cit_sel = 1;
    int rc2 = gedcom_section_build(&second, &nav, &db);

    // Then : même racine et même nombre de lignes, la Source n'a pas bougé
    TEST_ASSERT_EQUAL_INT(0, rc1);
    TEST_ASSERT_EQUAL_INT(0, rc2);
    TEST_ASSERT_EQUAL_PTR(first.root, second.root);
    TEST_ASSERT_EQUAL_INT(first.count, second.count);
    for (int i = 0; i < first.count; i++)
        TEST_ASSERT_EQUAL_PTR(first.lines[i].node, second.lines[i].node);

    // Then
    gedcom_section_destroy(&first);
    gedcom_section_destroy(&second);
}

/* Vérifie qu'un enregistrement courant inclut sa citation imbriquée, sans la Source. */
static void gedcom_section_build_includes_nested_citation_in_the_record(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    build_nav(&nav, K_INDI, 0, 0);
    const Node *citation = node_sub(db.lists[K_INDI].items[0], "SOUR");
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_PTR(db.lists[K_INDI].items[0], section.root);
    TEST_ASSERT_EQUAL_INT(6, section.count);
    TEST_ASSERT_EQUAL_PTR(citation, section.lines[2].node);
    assert_line_tag(&section.lines[3], "PAGE");
    for (int i = 0; i < section.count; i++)
        TEST_ASSERT_NOT_EQUAL_PTR(db.lists[K_SRC].items[0], section.lines[i].node);

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie qu'hors vue Citations on affiche l'enregistrement Source courant. */
static void gedcom_section_build_returns_the_current_source_record(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    build_nav(&nav, K_SRC, 0, 0);
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_PTR(db.lists[K_SRC].items[0], section.root);
    TEST_ASSERT_EQUAL_INT(2, section.count);
    assert_line_tag(&section.lines[0], "SOUR");
    assert_line_tag(&section.lines[1], "TITL");
    assert_line_value(&section.lines[1], "Source record");

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie qu'une valeur de CONT devient plusieurs lignes d'affichage alignées sur la valeur. */
static void gedcom_section_build_splits_cont_values_into_display_lines(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(MULTILINE_TREE, &db);
    Nav nav;
    build_nav(&nav, K_INDI, 0, 0);
    const Node *addr = node_sub(db.lists[K_INDI].items[0], "ADDR");
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_INT(7, section.count);
    assert_line_tag(&section.lines[2], "ADDR");
    assert_line_value(&section.lines[2], "1 rue");
    assert_not_continuation(&section.lines[2]);
    TEST_ASSERT_EQUAL_PTR(addr, section.lines[3].node);
    assert_continuation(&section.lines[3]);
    assert_line_value(&section.lines[3], "Impasse HOUPER");
    TEST_ASSERT_EQUAL_PTR(addr, section.lines[4].node);
    assert_continuation(&section.lines[4]);
    assert_line_value(&section.lines[4], "Bringuezac");
    TEST_ASSERT_EQUAL_INT(section.lines[2].value_col, section.lines[3].value_col);
    TEST_ASSERT_EQUAL_INT(section.lines[2].value_col, section.lines[4].value_col);
    TEST_ASSERT_EQUAL_INT(0, section.lines[3].col);
    assert_line_tag(&section.lines[5], "SOUR");
    assert_line_tag(&section.lines[6], "PAGE");

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie qu'une valeur de CONC reste sur une seule ligne d'affichage. */
static void gedcom_section_build_keeps_conc_values_on_one_line(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CONC_TREE, &db);
    Nav nav;
    build_nav(&nav, K_INDI, 0, 0);
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_INT(2, section.count);
    assert_line_tag(&section.lines[1], "ADDR");
    assert_line_value(&section.lines[1], "1 rueImpasse");
    assert_not_continuation(&section.lines[1]);

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie que la construction échoue sans enregistrement courant. */
static void gedcom_section_build_returns_minus_one_without_record(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(NO_SOURCE_TREE, &db);
    Nav nav;
    build_nav(&nav, K_SRC, 2, 0);
    GedcomSection section = {0};

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, rc);
    TEST_ASSERT_NULL(section.lines);
    TEST_ASSERT_EQUAL_INT(0, section.count);

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie que la construction échoue proprement si l'allocation des lignes échoue. */
static void gedcom_section_build_fails_gracefully_on_allocation_error(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav;
    build_nav(&nav, K_INDI, 0, 0);
    GedcomSection section = {0};
    gedview_set_alloc_handler(silent_alloc_handler);
    gedview_alloc_set_fail_next(1);

    // When
    int rc = gedcom_section_build(&section, &nav, &db);

    // Then
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
    TEST_ASSERT_EQUAL_INT(-1, rc);
    TEST_ASSERT_NULL(section.lines);
    TEST_ASSERT_EQUAL_INT(0, section.count);

    // Then
    gedcom_section_destroy(&section);
}

/* Vérifie que le comptage des lignes reflète les valeurs CONT sans allouer. */
static void gedcom_line_count_counts_the_flattened_lines(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(MULTILINE_TREE, &db);
    Nav nav;
    build_nav(&nav, K_INDI, 0, 0);

    // When
    int count = gedcom_line_count(&nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(7, count);
}

/* Vérifie que le comptage retourne zéro sans enregistrement courant. */
static void gedcom_line_count_returns_zero_without_record(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(NO_SOURCE_TREE, &db);
    Nav nav;
    build_nav(&nav, K_SRC, 2, 0);

    // When
    int count = gedcom_line_count(&nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(0, count);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(gedcom_section_build_shows_the_source_record_in_source_view);
    RUN_TEST(gedcom_section_build_is_stable_when_changing_citation);
    RUN_TEST(gedcom_section_build_includes_nested_citation_in_the_record);
    RUN_TEST(gedcom_section_build_returns_the_current_source_record);
    RUN_TEST(gedcom_section_build_splits_cont_values_into_display_lines);
    RUN_TEST(gedcom_section_build_keeps_conc_values_on_one_line);
    RUN_TEST(gedcom_section_build_returns_minus_one_without_record);
    RUN_TEST(gedcom_section_build_fails_gracefully_on_allocation_error);
    RUN_TEST(gedcom_line_count_counts_the_flattened_lines);
    RUN_TEST(gedcom_line_count_returns_zero_without_record);
    return UNITY_END();
}
