/* Tests unitaires de la construction des lignes de détail à partir d'un enregistrement. */
#include <stdlib.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/detail.h"

/* Sans catalogue chargé, tag_label() renvoie le tag lui-même : "NAME: valeur". */

/* Parse le GEDCOM de scénario et reconstruit le détail de l'enregistrement xref. */
static void build(Detail *d, const char *text, Kind kind, const char *xref) {
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(text, &db);
    detail_build(d, &db, kind, db_find(&db, xref));
}

/* Vérifie que le détail commence par le libellé et le XREF de l'enregistrement. */
static void detail_starts_with_a_header_line_made_of_the_label_and_the_xref(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 NAME Jean/DUPONT/\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPONT, Jean  @I1@", d.lines[0].text);
    detail_destroy(&d);
}

/* Vérifie qu'une ligne vide sépare l'en-tête du contenu du détail. */
static void detail_header_is_followed_by_a_blank_line(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 NAME Jean/DUPONT/\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("", d.lines[1].text);
    detail_destroy(&d);
}

/* Vérifie que le nom affiché dans le détail ne contient pas les barres GEDCOM. */
static void detail_shows_name_without_slashes(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 NAME Jean/DUPONT/\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("NAME: DUPONT, Jean", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("", d.lines[2].link);
    detail_destroy(&d);
}

/* Vérifie qu'une valeur ordinaire est affichée sans lien navigable. */
static void detail_shows_plain_values_without_link(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 OCCU Farmer\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("OCCU: Farmer", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("", d.lines[2].link);
    detail_destroy(&d);
}

/* Vérifie l'indentation des sous-niveaux et l'absence de deux-points pour une valeur vide. */
static void detail_indents_sub_levels_and_omits_colon_for_empty_values(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 BIRT\n2 DATE 1 JAN 1900\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("BIRT", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("  DATE: 1 JAN 1900", d.lines[3].text);
    TEST_ASSERT_EQUAL_INT(4, d.count);
    detail_destroy(&d);
}

/* Vérifie que les segments CONT d'une valeur occupent des lignes de détail séparées. */
static void detail_spreads_a_multi_line_value_over_several_lines(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 NOTE first\n2 CONT second\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("NOTE: first", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("  second", d.lines[3].text);
    detail_destroy(&d);
}

/* Vérifie que le détail d'une note inclut son texte complet, y compris les CONT. */
static void detail_of_a_note_record_shows_its_full_text(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @N1@ NOTE first\n1 CONT second\n", K_NOTE, "@N1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("first  @N1@", d.lines[0].text);
    TEST_ASSERT_EQUAL_STRING("TEXT: first", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("  second", d.lines[3].text);
    detail_destroy(&d);
}

/* Vérifie que le détail d'une citation montre sa source, son origine et ses informations de page. */
static void detail_shows_source_citation_and_origin_links(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 NAME Jean/DUPONT/\n1 BIRT\n2 SOUR @X1@\n3 PAGE 10\n3 QUAY 2\n"
                       "0 @X1@ SOUR\n1 TITL Registre\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(text, &db);
    const Node *individual = db_find(&db, "@I1@");
    const Node *citation = node_sub(node_sub(individual, "BIRT"), "SOUR");
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    detail_build(&d, &db, K_CITA, citation);

    // Then
    TEST_ASSERT_EQUAL_STRING("DUPONT, Jean - BIRT - Registre  @X1@", d.lines[0].text);
    TEST_ASSERT_EQUAL_STRING("SOUR: Registre", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("@X1@", d.lines[2].link);
    TEST_ASSERT_EQUAL_STRING("ORIGIN: DUPONT, Jean", d.lines[3].text);
    TEST_ASSERT_EQUAL_STRING("@I1@", d.lines[3].link);
    TEST_ASSERT_EQUAL_STRING("PAGE: 10", d.lines[4].text);
    TEST_ASSERT_EQUAL_STRING("QUAY: 2", d.lines[5].text);
    detail_destroy(&d);
}

/* Vérifie que les URL HTTP(S) dans une note deviennent des liens sans ponctuation finale. */
static void detail_marks_http_urls_in_notes_as_links(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @N1@ NOTE HTTPS https://example.test/page,\n"
                       "1 CONT HTTP http://example.test/image.jpg.";

    // When
    build(&d, text, K_NOTE, "@N1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("https://example.test/page", d.lines[2].link);
    TEST_ASSERT_EQUAL_INT(12, (int)d.lines[2].link_start);
    TEST_ASSERT_EQUAL_INT((int)strlen("https://example.test/page"), (int)d.lines[2].link_length);
    TEST_ASSERT_EQUAL_STRING("http://example.test/image.jpg", d.lines[3].link);
    TEST_ASSERT_EQUAL_INT(7, (int)d.lines[3].link_start);
    TEST_ASSERT_EQUAL_INT((int)strlen("http://example.test/image.jpg"), (int)d.lines[3].link_length);
    detail_destroy(&d);
}

/* Vérifie que le chemin FILE d'un objet multimédia est présenté comme un lien média. */
static void detail_marks_media_file_paths_as_links(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @M1@ OBJE\n1 FILE media/portrait.jpg\n", K_OBJ, "@M1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("media/portrait.jpg", d.lines[2].link);
    TEST_ASSERT_EQUAL_INT(LINE_LINK_MEDIA, d.lines[2].link_kind);
    TEST_ASSERT_EQUAL_INT(6, (int)d.lines[2].link_start);
    TEST_ASSERT_EQUAL_INT((int)strlen("media/portrait.jpg"), (int)d.lines[2].link_length);
    detail_destroy(&d);
}

/* Vérifie qu'une référence à un individu affiche son nom et conserve son lien XREF. */
static void detail_shows_a_reference_to_an_individual_as_a_link_with_the_target_name(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @I1@ INDI\n1 NAME Jean/DUPONT/\n0 @F1@ FAM\n1 HUSB @I1@\n";

    // When
    build(&d, text, K_FAM, "@F1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("HUSB: DUPONT, Jean", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("@I1@", d.lines[2].link);
    TEST_ASSERT_EQUAL_INT(6, (int)d.lines[2].link_start);
    TEST_ASSERT_EQUAL_INT((int)strlen("DUPONT, Jean"), (int)d.lines[2].link_length);
    detail_destroy(&d);
}

/* Vérifie qu'une référence à une source affiche son titre et reste cliquable. */
static void detail_shows_a_reference_to_a_source_with_its_title(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @I1@ INDI\n1 SOUR @S1@\n0 @S1@ SOUR\n1 TITL Registre paroissial\n";

    // When
    build(&d, text, K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("SOUR: Registre paroissial", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("@S1@", d.lines[2].link);
    detail_destroy(&d);
}

/* Vérifie qu'une référence inconnue reste en texte brut sans lien. */
static void detail_shows_a_reference_to_an_unknown_record_as_raw_text_without_link(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};

    // When
    build(&d, "0 @I1@ INDI\n1 NOTE @N9@\n", K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("NOTE: @N9@", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("", d.lines[2].link);
    detail_destroy(&d);
}

/* Vérifie qu'une référence à une famille est affichée comme XREF cliquable. */
static void detail_shows_the_family_reference_itself_as_a_link(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @I1@ INDI\n1 FAMS @F1@\n0 @F1@ FAM\n";

    // When
    build(&d, text, K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_STRING("FAMS: @F1@", d.lines[2].text);
    TEST_ASSERT_EQUAL_STRING("@F1@", d.lines[2].link);
    detail_destroy(&d);
}

/* Vérifie qu'une ligne FAMC développe les membres et le mariage de la famille. */
static void detail_expands_the_family_under_a_famc_line(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @I1@ INDI\n1 NAME Kid/X/\n1 FAMC @F1@\n"
                       "0 @I2@ INDI\n1 NAME Dad/D/\n0 @I3@ INDI\n1 NAME Mom/M/\n"
                       "0 @F1@ FAM\n1 HUSB @I2@\n1 WIFE @I3@\n1 CHIL @I1@\n1 MARR\n2 DATE 1990\n";

    // When
    build(&d, text, K_INDI, "@I1@");

    // Then
    TEST_ASSERT_EQUAL_INT(9, d.count);
    TEST_ASSERT_EQUAL_STRING("FAMC: @F1@", d.lines[3].text);
    TEST_ASSERT_EQUAL_STRING("  HUSB: D, Dad", d.lines[4].text);
    TEST_ASSERT_EQUAL_STRING("@I2@", d.lines[4].link);
    TEST_ASSERT_EQUAL_INT(8, (int)d.lines[4].link_start);
    TEST_ASSERT_EQUAL_INT((int)strlen("D, Dad"), (int)d.lines[4].link_length);
    TEST_ASSERT_EQUAL_STRING("  WIFE: M, Mom", d.lines[5].text);
    TEST_ASSERT_EQUAL_STRING("  CHIL: X, Kid", d.lines[6].text);
    TEST_ASSERT_EQUAL_STRING("  MARR", d.lines[7].text);
    TEST_ASSERT_EQUAL_STRING("    DATE: 1990", d.lines[8].text);
    detail_destroy(&d);
}

/* Vérifie que le détail d'une famille n'ajoute pas une seconde expansion de ses membres. */
static void detail_does_not_expand_the_family_of_a_family_record(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const char *text = "0 @I1@ INDI\n1 NAME Dad/D/\n0 @F1@ FAM\n1 HUSB @I1@\n";

    // When
    build(&d, text, K_FAM, "@F1@");

    // Then
    TEST_ASSERT_EQUAL_INT(3, d.count);
    detail_destroy(&d);
}

/* Vérifie qu'une nouvelle construction remplace les anciennes lignes du détail. */
static void detail_build_replaces_the_previous_content(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME A/B/\n1 SEX M\n1 OCCU X\n0 @I2@ INDI\n1 NAME C/D/\n", &db);
    detail_build(&d, &db, K_INDI, db_find(&db, "@I1@"));

    // When
    detail_build(&d, &db, K_INDI, db_find(&db, "@I2@"));

    // Then
    TEST_ASSERT_EQUAL_INT(3, d.count);
    TEST_ASSERT_EQUAL_STRING("D, C  @I2@", d.lines[0].text);
    detail_destroy(&d);
}

/* Vérifie qu'un tag long est tronqué à la taille de ligne sans débordement mémoire. */
static void detail_truncates_a_long_tag_without_writing_past_the_line_buffer(void) {
    // Given
    char text[3100];
    const char *prefix = "0 @I1@ INDI\n1 ";
    size_t prefix_len = strlen(prefix);
    memcpy(text, prefix, prefix_len);
    memset(text + prefix_len, 'X', 3000);
    text[prefix_len + 3000] = '\n';
    text[prefix_len + 3001] = 0;
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(text, &db);
    Detail d TL_AUTOCLEAN(detail_destroy) = {.lines = malloc(sizeof(Line)), .cap = 1};
    TEST_ASSERT_NOT_NULL(d.lines);

    // When
    detail_build(&d, &db, K_INDI, db_find(&db, "@I1@"));

    // Then
    TEST_ASSERT_EQUAL_INT((int)sizeof d.lines[2].text - 1, (int)strlen(d.lines[2].text));
    detail_destroy(&d);
}

/* Vérifie que detail_destroy libère les lignes et remet tous les champs à zéro. */
static void detail_destroy_resets_the_detail(void) {
    // Given
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build(&d, "0 @I1@ INDI\n1 NAME Ada/LOVELACE/\n", K_INDI, "@I1@");

    // When
    detail_destroy(&d);

    // Then
    TEST_ASSERT_NULL(d.lines);
    TEST_ASSERT_EQUAL_INT(0, d.count);
    TEST_ASSERT_EQUAL_INT(0, d.cap);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(detail_starts_with_a_header_line_made_of_the_label_and_the_xref);
    RUN_TEST(detail_header_is_followed_by_a_blank_line);
    RUN_TEST(detail_shows_name_without_slashes);
    RUN_TEST(detail_shows_plain_values_without_link);
    RUN_TEST(detail_indents_sub_levels_and_omits_colon_for_empty_values);
    RUN_TEST(detail_spreads_a_multi_line_value_over_several_lines);
    RUN_TEST(detail_of_a_note_record_shows_its_full_text);
    RUN_TEST(detail_shows_source_citation_and_origin_links);
    RUN_TEST(detail_marks_http_urls_in_notes_as_links);
    RUN_TEST(detail_marks_media_file_paths_as_links);
    RUN_TEST(detail_shows_a_reference_to_an_individual_as_a_link_with_the_target_name);
    RUN_TEST(detail_shows_a_reference_to_a_source_with_its_title);
    RUN_TEST(detail_shows_a_reference_to_an_unknown_record_as_raw_text_without_link);
    RUN_TEST(detail_shows_the_family_reference_itself_as_a_link);
    RUN_TEST(detail_expands_the_family_under_a_famc_line);
    RUN_TEST(detail_does_not_expand_the_family_of_a_family_record);
    RUN_TEST(detail_build_replaces_the_previous_content);
    RUN_TEST(detail_truncates_a_long_tag_without_writing_past_the_line_buffer);
    RUN_TEST(detail_destroy_resets_the_detail);
    return UNITY_END();
}
