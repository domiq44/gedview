/* Tests unitaires du formatage des libellés d'enregistrement (noms, tags). */
#include "gedview/i18n/i18n.h"
#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/label.h"

/* Vérifie qu'un nom GEDCOM est affiché sans ses séparateurs obliques. */
static void display_name_formats_a_gedcom_name(void) {
    // Given
    const char *raw = "Jean/DUPONT/";
    char out[64];

    // When
    display_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPONT, Jean", out);
}

/* Vérifie qu'un nom vide est remplacé par le texte « sans nom ». */
static void display_name_substitutes_placeholder_when_name_is_empty(void) {
    // Given
    const char *raw = "//";
    char out[64];

    // When
    display_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING(T(S_NONAME), out);
}

/* Vérifie que display_label restitue le libellé calculé pour l'enregistrement. */
static void display_label_returns_the_record_label(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Marie/CURIE/\n", &db);
    char out[64];

    // When
    display_label(&db, K_INDI, db_find(&db, "@I1@"), out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("CURIE, Marie", out);
}

/* Vérifie qu'un libellé multiligne est ramené sur une ligne. */
static void display_label_replaces_newlines_in_a_multiline_label(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME John\n2 CONT Doe\n", &db);
    char out[64];

    // When
    display_label(&db, K_INDI, db_find(&db, "@I1@"), out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("John Doe", out);
}

/* Vérifie qu'un individu sans nom reçoit le libellé de remplacement. */
static void display_label_substitutes_placeholder_for_a_nameless_individual(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n", &db);
    char out[64];

    // When
    display_label(&db, K_INDI, db_find(&db, "@I1@"), out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING(T(S_NONAME), out);
}

/* Vérifie que les autres types conservent leur XREF lorsqu'aucun libellé n'existe. */
static void display_label_keeps_xref_fallback_of_other_kinds(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @S1@ SOUR\n", &db);
    char out[64];

    // When
    display_label(&db, K_SRC, db_find(&db, "@S1@"), out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("@S1@", out);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(display_name_formats_a_gedcom_name);
    RUN_TEST(display_name_substitutes_placeholder_when_name_is_empty);
    RUN_TEST(display_label_returns_the_record_label);
    RUN_TEST(display_label_replaces_newlines_in_a_multiline_label);
    RUN_TEST(display_label_substitutes_placeholder_for_a_nameless_individual);
    RUN_TEST(display_label_keeps_xref_fallback_of_other_kinds);
    return UNITY_END();
}
