#include "gedview/core/database.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Résout xref dans db puis calcule son libellé de test, ou une chaîne vide s'il manque. */
static void label_of(const Database *db, Kind kind, const char *xref, char *out, size_t sz) {
    record_label(db, kind, db_find(db, xref), out, sz);
}

/* --- format_name --- */

/* Vérifie que le patronyme précède le prénom et en est séparé par une virgule. */
static void format_name_places_surname_before_given_name(void) {
    // Given
    const char *raw = "Jean/DUPONT/";
    char out[64];

    // When
    format_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPONT, Jean", out);
}

/* Vérifie qu'un patronyme initial garde la même présentation Nom, Prénom. */
static void format_name_formats_surname_first_input_with_a_comma(void) {
    // Given
    const char *raw = "/DUPONT/Jean";
    char out[64];

    // When
    format_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPONT, Jean", out);
}

/* Vérifie qu'un nom GEDCOM vide produit une chaîne vide. */
static void format_name_returns_empty_string_when_name_is_empty(void) {
    // Given
    const char *raw = "//";
    char out[64] = "junk";

    // When
    format_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("", out);
}

/* Vérifie que format_name tronque le résultat sans dépasser le tampon fourni. */
static void format_name_truncates_to_the_output_size(void) {
    // Given
    const char *raw = "Jean/DUPONT/";
    char out[5];

    // When
    format_name(raw, out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPO", out);
}

/* --- kind_from_tag --- */

/* Vérifie que chaque tag d'enregistrement connu correspond à son enum Kind. */
static void kind_from_tag_maps_every_record_tag_to_its_kind(void) {
    // Given
    const char *tags[] = {"INDI", "FAM", "SOUR", "REPO", "OBJE", "NOTE"};
    const Kind kinds[] = {K_INDI, K_FAM, K_SRC, K_REPO, K_OBJ, K_NOTE};

    for (int i = 0; i < 6; i++) {
        // When
        int kind = kind_from_tag(tags[i]);

        // Then
        TEST_ASSERT_EQUAL_INT(kinds[i], kind);
    }
}

/* Vérifie qu'un tag d'en-tête non pris en charge retourne -1. */
static void kind_from_tag_returns_minus_one_for_non_record_tags(void) {
    // Given
    const char *tag = "HEAD";

    // When
    int kind = kind_from_tag(tag);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, kind);
}

/* --- record_label --- */

/* Vérifie que le libellé d'un individu est son nom GEDCOM formaté. */
static void record_label_of_individual_is_the_formatted_name(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Marie/CURIE/\n", &db);
    char out[64];

    // When
    label_of(&db, K_INDI, "@I1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("CURIE, Marie", out);
}

/* Vérifie qu'un libellé multiligne est ramené sur une ligne seule. */
static void record_label_replaces_newlines_with_spaces(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME John\n2 CONT Doe\n", &db);
    char out[64];

    // When
    label_of(&db, K_INDI, "@I1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("John Doe", out);
}

/* Vérifie qu'un individu sans tag NAME reçoit un libellé vide. */
static void record_label_of_individual_without_name_is_empty(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n", &db);
    char out[64] = "junk";

    // When
    label_of(&db, K_INDI, "@I1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("", out);
}

/* Vérifie que le libellé d'une famille réunit les noms des deux conjoints. */
static void record_label_of_family_joins_husband_and_wife_names(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Pierre/CURIE/\n0 @I2@ INDI\n1 NAME Marie/CURIE/\n"
                "0 @F1@ FAM\n1 HUSB @I1@\n1 WIFE @I2@\n",
                &db);
    char out[128];

    // When
    label_of(&db, K_FAM, "@F1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("CURIE, Pierre & CURIE, Marie", out);
}

/* Vérifie qu'un conjoint référencé mais introuvable est indiqué par un point d'interrogation. */
static void record_label_of_family_shows_question_mark_for_a_missing_spouse(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Pierre/CURIE/\n0 @F1@ FAM\n1 HUSB @I1@\n1 WIFE @I9@\n", &db);
    char out[128];

    // When
    label_of(&db, K_FAM, "@F1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("CURIE, Pierre & ?", out);
}

/* Vérifie qu'un conjoint sans nom affichable est remplacé par un point d'interrogation. */
static void record_label_of_family_shows_question_mark_for_a_nameless_spouse(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n0 @F1@ FAM\n1 WIFE @I1@\n", &db);
    char out[128];

    // When
    label_of(&db, K_FAM, "@F1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("? & ?", out);
}

/* Vérifie que le titre d'une source prévaut sur son abréviation. */
static void record_label_of_source_prefers_title_over_abbreviation(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @S1@ SOUR\n1 ABBR Reg\n1 TITL Registre paroissial\n", &db);
    char out[64];

    // When
    label_of(&db, K_SRC, "@S1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("Registre paroissial", out);
}

/* Vérifie que l'abréviation sert de libellé si la source n'a pas de titre. */
static void record_label_of_source_falls_back_to_abbreviation(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @S1@ SOUR\n1 ABBR Reg\n", &db);
    char out[64];

    // When
    label_of(&db, K_SRC, "@S1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("Reg", out);
}

/* Vérifie que le XREF sert de libellé si une source n'a ni titre ni abréviation. */
static void record_label_of_source_falls_back_to_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @S1@ SOUR\n", &db);
    char out[64];

    // When
    label_of(&db, K_SRC, "@S1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("@S1@", out);
}

/* Vérifie que le nom est utilisé comme libellé d'un dépôt. */
static void record_label_of_repository_is_its_name(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @R1@ REPO\n1 NAME Archives departementales\n", &db);
    char out[64];

    // When
    label_of(&db, K_REPO, "@R1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("Archives departementales", out);
}

/* Vérifie que le XREF remplace le nom absent d'un dépôt. */
static void record_label_of_repository_without_name_is_its_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @R1@ REPO\n", &db);
    char out[64];

    // When
    label_of(&db, K_REPO, "@R1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("@R1@", out);
}

/* Vérifie que le titre d'un média prévaut sur son nom de fichier. */
static void record_label_of_media_prefers_title_over_file(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @M1@ OBJE\n1 FILE photo.jpg\n1 TITL Portrait\n", &db);
    char out[64];

    // When
    label_of(&db, K_OBJ, "@M1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("Portrait", out);
}

/* Vérifie que le média utilise d'abord le fichier, puis son XREF en dernier recours. */
static void record_label_of_media_falls_back_to_file_then_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @M1@ OBJE\n1 FILE photo.jpg\n0 @M2@ OBJE\n", &db);
    char with_file[64], without[64];

    // When
    label_of(&db, K_OBJ, "@M1@", with_file, sizeof with_file);
    label_of(&db, K_OBJ, "@M2@", without, sizeof without);

    // Then
    TEST_ASSERT_EQUAL_STRING("photo.jpg", with_file);
    TEST_ASSERT_EQUAL_STRING("@M2@", without);
}

/* Vérifie que le libellé d'une note ne contient que sa première ligne. */
static void record_label_of_note_is_its_first_line(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @N1@ NOTE first line\n1 CONT second line\n", &db);
    char out[64];

    // When
    label_of(&db, K_NOTE, "@N1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("first line", out);
}

/* Vérifie qu'une note vide utilise son XREF comme libellé. */
static void record_label_of_empty_note_is_its_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @N1@ NOTE\n", &db);
    char out[64];

    // When
    label_of(&db, K_NOTE, "@N1@", out, sizeof out);

    // Then
    TEST_ASSERT_EQUAL_STRING("@N1@", out);
}

/* --- source_citations --- */

static const char *CIT_TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 BIRT\n2 SOUR @S1@\n3 PAGE 10\n"
                              "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 DEAT\n2 SOUR @S1@\n"
                              "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 BIRT\n2 SOUR @S2@\n"
                              "0 @S1@ SOUR\n1 TITL Source principale\n"
                              "0 @S2@ SOUR\n1 TITL Source secondaire\n";

/* Vérifie que source_citations retourne les citations qui réfèrent une source donnée. */
static void source_citations_returns_citations_for_a_source(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);
    const Node *cits[8] = {0};

    // When
    int count = source_citations(&db, "@S1@", cits, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(2, count);
    TEST_ASSERT_EQUAL_STRING("SOUR", cits[0]->tag);
    TEST_ASSERT_EQUAL_STRING("@S1@", cits[0]->value);
    TEST_ASSERT_EQUAL_STRING("SOUR", cits[1]->tag);
    TEST_ASSERT_EQUAL_STRING("@S1@", cits[1]->value);
}

/* Vérifie que source_citations retourne zéro pour une source sans citation. */
static void source_citations_returns_zero_for_a_source_without_citations(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);
    const Node *cits[8] = {0};

    // When
    int count = source_citations(&db, "@S2@", cits, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(1, count);
}

/* Vérifie que source_citations retourne zéro pour un XREF inconnu. */
static void source_citations_returns_zero_for_an_unknown_source(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);
    const Node *cits[8] = {0};

    // When
    int count = source_citations(&db, "@S9@", cits, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(0, count);
}

/* Vérifie que source_citations respecte la limite max demandée. */
static void source_citations_respects_the_requested_maximum(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);
    const Node *cits[1] = {0};

    // When
    int count = source_citations(&db, "@S1@", cits, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, count);
}

/* Vérifie que source_citations retourne zéro avec un XREF NULL ou vide. */
static void source_citations_rejects_null_or_empty_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);
    const Node *cits[8] = {0};

    // When
    int count1 = source_citations(&db, NULL, cits, 8);
    int count2 = source_citations(&db, "", cits, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(0, count1);
    TEST_ASSERT_EQUAL_INT(0, count2);
}

/* --- source_citation_count --- */

/* Vérifie que source_citation_count compte toutes les citations sans plafond de 256. */
static void source_citation_count_returns_the_total_without_a_ceiling(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    char gedcom[32768];
    int pos = snprintf(gedcom, sizeof gedcom, "0 @S1@ SOUR\n1 TITL Source principale\n");
    for (int i = 0; i < 300; i++)
        pos += snprintf(gedcom + pos, sizeof gedcom - (size_t)pos,
                        "0 @I%03d@ INDI\n1 NAME A%03d/\n1 BIRT\n2 SOUR @S1@\n", i, i);
    fx_database(gedcom, &db);

    // When
    int count = source_citation_count(&db, "@S1@");

    // Then : aucune troncature à 256
    TEST_ASSERT_EQUAL_INT(300, count);
}

/* Vérifie que source_citation_count retourne zéro pour un XREF inconnu. */
static void source_citation_count_returns_zero_for_an_unknown_source(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);

    // When
    int count = source_citation_count(&db, "@S9@");

    // Then
    TEST_ASSERT_EQUAL_INT(0, count);
}

/* Vérifie que source_citation_count retourne zéro avec un XREF NULL ou vide. */
static void source_citation_count_rejects_null_or_empty_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CIT_TREE, &db);

    // When
    int count1 = source_citation_count(&db, NULL);
    int count2 = source_citation_count(&db, "");

    // Then
    TEST_ASSERT_EQUAL_INT(0, count1);
    TEST_ASSERT_EQUAL_INT(0, count2);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(format_name_places_surname_before_given_name);
    RUN_TEST(format_name_formats_surname_first_input_with_a_comma);
    RUN_TEST(format_name_returns_empty_string_when_name_is_empty);
    RUN_TEST(format_name_truncates_to_the_output_size);
    RUN_TEST(kind_from_tag_maps_every_record_tag_to_its_kind);
    RUN_TEST(kind_from_tag_returns_minus_one_for_non_record_tags);
    RUN_TEST(record_label_of_individual_is_the_formatted_name);
    RUN_TEST(record_label_of_individual_without_name_is_empty);
    RUN_TEST(record_label_of_family_joins_husband_and_wife_names);
    RUN_TEST(record_label_of_family_shows_question_mark_for_a_missing_spouse);
    RUN_TEST(record_label_of_family_shows_question_mark_for_a_nameless_spouse);
    RUN_TEST(record_label_of_source_prefers_title_over_abbreviation);
    RUN_TEST(record_label_of_source_falls_back_to_abbreviation);
    RUN_TEST(record_label_of_source_falls_back_to_xref);
    RUN_TEST(record_label_of_repository_is_its_name);
    RUN_TEST(record_label_of_repository_without_name_is_its_xref);
    RUN_TEST(record_label_of_media_prefers_title_over_file);
    RUN_TEST(record_label_of_media_falls_back_to_file_then_xref);
    RUN_TEST(record_label_of_note_is_its_first_line);
    RUN_TEST(record_label_of_empty_note_is_its_xref);
    RUN_TEST(source_citations_returns_citations_for_a_source);
    RUN_TEST(source_citations_returns_zero_for_a_source_without_citations);
    RUN_TEST(source_citations_returns_zero_for_an_unknown_source);
    RUN_TEST(source_citations_respects_the_requested_maximum);
    RUN_TEST(source_citations_rejects_null_or_empty_xref);
    RUN_TEST(source_citation_count_returns_the_total_without_a_ceiling);
    RUN_TEST(source_citation_count_returns_zero_for_an_unknown_source);
    RUN_TEST(source_citation_count_rejects_null_or_empty_xref);
    return UNITY_END();
}
