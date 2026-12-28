/* Tests unitaires du catalogue de messages : chargement, consultation et clés de libellés. */
#include <string.h>

#include "gedview/i18n/catalog.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Écrit `content` dans un en.lang temporaire et le charge dans `c`. */
static const char *load_en(Catalog *c, const char *content) {
    const char *dir = fx_tempdir();
    fx_write(dir, "en.lang", content);
    memset(c, 0, sizeof *c);
    catalog_load(c, dir, "en");
    return dir;
}

/* Vérifie qu'une valeur de traduction est chargée par sa clé. */
static void catalog_load_reads_a_message_by_key(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=Unnamed\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", catalog_msg(&c, S_NONAME));
}

/* Vérifie que le message signalant un terminal trop petit est chargé. */
static void catalog_load_reads_the_small_terminal_message(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "SMALLSCREEN=Resize terminal\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("Resize terminal", catalog_msg(&c, S_SMALLSCREEN));
}

/* Vérifie qu'une clé absente du catalogue retourne NULL. */
static void catalog_msg_returns_null_for_a_key_not_in_the_file(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=Unnamed\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_DETAIL));
}

/* Vérifie que les commentaires et lignes sans signe égal ne créent pas d'entrée. */
static void catalog_load_ignores_comments_and_lines_without_equals_sign(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "# NONAME=commented out\nthis is not an entry\n\nDETAIL=Details\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_NONAME));
    TEST_ASSERT_EQUAL_STRING("Details", catalog_msg(&c, S_DETAIL));
}

/* Vérifie que les clés inconnues sont ignorées sans perturber les clés valides. */
static void catalog_load_ignores_unknown_keys(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "BOGUS=1\nNONAME=Unnamed\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", catalog_msg(&c, S_NONAME));
    TEST_ASSERT_EQUAL_INT(0, c.ntags);
}

/* Vérifie que la séquence échappée \n devient un retour à la ligne. */
static void catalog_load_turns_backslash_n_into_a_newline(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NOINDI=None found.\\n\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("None found.\n", catalog_msg(&c, S_NOINDI));
}

/* Vérifie qu'une double barre oblique inversée devient un seul caractère. */
static void catalog_load_turns_a_double_backslash_into_a_single_one(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=a\\\\b\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("a\\b", catalog_msg(&c, S_NONAME));
}

/* Vérifie que le chargement conserve les espaces autour de la valeur. */
static void catalog_load_keeps_leading_and_trailing_spaces(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "DETAIL= Details \n");

    // Then
    TEST_ASSERT_EQUAL_STRING(" Details ", catalog_msg(&c, S_DETAIL));
}

/* Vérifie que seul le premier signe égal sépare la clé de sa valeur. */
static void catalog_load_splits_at_the_first_equals_sign_only(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=a=b\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("a=b", catalog_msg(&c, S_NONAME));
}

/* Vérifie que les fins de ligne CRLF sont retirées des valeurs chargées. */
static void catalog_load_strips_windows_line_endings(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=Unnamed\r\nDETAIL=Details\r\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", catalog_msg(&c, S_NONAME));
    TEST_ASSERT_EQUAL_STRING("Details", catalog_msg(&c, S_DETAIL));
}

/* Vérifie qu'une valeur de traduction dépasse le tampon initial sans être tronquée. */
static void catalog_load_reads_a_message_longer_than_the_initial_buffer(void) {
    // Given
    char content[3200];
    char expected[3001];
    memcpy(content, "NONAME=", 7);
    memset(content + 7, 'x', 3000);
    content[3007] = 0;
    memset(expected, 'x', 3000);
    expected[3000] = 0;
    const char *dir = fx_tempdir();
    fx_write(dir, "en.lang", content);
    Catalog c TL_AUTOCLEAN(catalog_clear) = {0};

    // When
    catalog_load(&c, dir, "en");

    // Then
    TEST_ASSERT_EQUAL_STRING(expected, catalog_msg(&c, S_NONAME));
}

/* Vérifie que les libellés des tags GEDCOM sont chargés par tag. */
static void catalog_load_reads_tag_labels(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "TAG.NAME=Name\nTAG.BIRT=Birth\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("Name", catalog_tag(&c, "NAME"));
    TEST_ASSERT_EQUAL_STRING("Birth", catalog_tag(&c, "BIRT"));
}

/* Vérifie qu'un tag sans libellé dans le catalogue retourne NULL. */
static void catalog_tag_returns_null_for_an_unknown_tag(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "TAG.NAME=Name\n");

    // Then
    TEST_ASSERT_NULL(catalog_tag(&c, "DATE"));
}

/* Vérifie qu'un nom de tag trop long pour la table est ignoré. */
static void catalog_load_ignores_a_tag_name_too_long_for_the_table(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "TAG.TOOLONGTAGNAMELONGER=x\n");

    // Then
    TEST_ASSERT_EQUAL_INT(0, c.ntags);
}

/* Vérifie que les conversions printf autorisées sont acceptées pour chaque message. */
static void catalog_load_accepts_the_conversion_a_message_is_meant_to_have(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "T_INDI= Individuals (%d/%d) \nSEARCH=Search: %s\n");

    // Then
    TEST_ASSERT_EQUAL_STRING(" Individuals (%d/%d) ", catalog_msg(&c, S_T_INDI));
    TEST_ASSERT_EQUAL_STRING("Search: %s", catalog_msg(&c, S_SEARCH));
}

/* Vérifie qu'une conversion incompatible avec le type attendu est rejetée. */
static void catalog_load_rejects_a_conversion_of_the_wrong_type(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "T_INDI=%s\nSEARCH=%d\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_T_INDI));
    TEST_ASSERT_NULL(catalog_msg(&c, S_SEARCH));
}

/* Vérifie que la conversion dangereuse %n est rejetée. */
static void catalog_load_rejects_a_dangerous_conversion(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "SEARCH=%n\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_SEARCH));
}

/* Vérifie qu'un message contenant deux conversions est rejeté. */
static void catalog_load_accepts_a_message_with_two_d_conversions(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "T_INDI=Individus (%d/%d)\n");

    // Then
    TEST_ASSERT_NOT_NULL(catalog_msg(&c, S_T_INDI));
    TEST_ASSERT_EQUAL_STRING("Individus (%d/%d)", catalog_msg(&c, S_T_INDI));
}

/* Vérifie qu'un message avec trois conversions %d est rejeté. */
static void catalog_load_rejects_a_message_with_three_d_conversions(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "T_INDI=%d %d %d\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_T_INDI));
}

/* Vérifie qu'une conversion est rejetée pour un message sans argument printf. */
static void catalog_load_rejects_a_conversion_in_a_message_that_takes_none(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=100%\nDETAIL=%s\n");

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_NONAME));
    TEST_ASSERT_NULL(catalog_msg(&c, S_DETAIL));
}

/* Vérifie qu'un pourcentage échappé est accepté comme texte littéral. */
static void catalog_load_accepts_an_escaped_percent_sign(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);

    // When
    load_en(&c, "NONAME=100%%\n");

    // Then
    TEST_ASSERT_EQUAL_STRING("100%%", catalog_msg(&c, S_NONAME));
}

/* Vérifie qu'une nouvelle valeur remplace celle déjà chargée pour la même clé. */
static void catalog_load_replaces_a_value_loaded_earlier(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);
    const char *dir = load_en(&c, "NONAME=First\n");
    fx_write(dir, "fr.lang", "NONAME=Second\n");

    // When
    catalog_load(&c, dir, "fr");

    // Then
    TEST_ASSERT_EQUAL_STRING("Second", catalog_msg(&c, S_NONAME));
}

/* Vérifie qu'un chargement complémentaire conserve les clés qu'il ne redéfinit pas. */
static void catalog_load_keeps_values_the_second_file_does_not_define(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);
    const char *dir = load_en(&c, "NONAME=First\nDETAIL=Details\n");
    fx_write(dir, "fr.lang", "NONAME=Second\n");

    // When
    catalog_load(&c, dir, "fr");

    // Then
    TEST_ASSERT_EQUAL_STRING("Details", catalog_msg(&c, S_DETAIL));
}

/* Vérifie qu'un fichier de langue manquant ne modifie pas le catalogue existant. */
static void catalog_load_leaves_the_catalog_untouched_when_the_file_is_missing(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);
    const char *dir = load_en(&c, "NONAME=Unnamed\n");

    // When
    catalog_load(&c, dir, "xx");

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", catalog_msg(&c, S_NONAME));
}

/* Vérifie que catalog_clear libère et efface les messages et libellés de tags. */
static void catalog_clear_removes_every_message_and_tag(void) {
    // Given
    Catalog c TL_AUTOCLEAN(catalog_clear);
    load_en(&c, "NONAME=Unnamed\nTAG.NAME=Name\n");

    // When
    catalog_clear(&c);

    // Then
    TEST_ASSERT_NULL(catalog_msg(&c, S_NONAME));
    TEST_ASSERT_NULL(catalog_tag(&c, "NAME"));
    TEST_ASSERT_EQUAL_INT(0, c.ntags);
}

/* Vérifie que l'identifiant d'une clé correspond à son nom dans les fichiers .lang. */
static void catalog_key_name_is_the_name_used_in_lang_files(void) {
    // Given
    const int id = S_T_INDI;

    // When
    const char *name = catalog_key_name(id);

    // Then
    TEST_ASSERT_EQUAL_STRING("T_INDI", name);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(catalog_load_reads_a_message_by_key);
    RUN_TEST(catalog_load_reads_the_small_terminal_message);
    RUN_TEST(catalog_msg_returns_null_for_a_key_not_in_the_file);
    RUN_TEST(catalog_load_ignores_comments_and_lines_without_equals_sign);
    RUN_TEST(catalog_load_ignores_unknown_keys);
    RUN_TEST(catalog_load_turns_backslash_n_into_a_newline);
    RUN_TEST(catalog_load_turns_a_double_backslash_into_a_single_one);
    RUN_TEST(catalog_load_keeps_leading_and_trailing_spaces);
    RUN_TEST(catalog_load_splits_at_the_first_equals_sign_only);
    RUN_TEST(catalog_load_strips_windows_line_endings);
    RUN_TEST(catalog_load_reads_a_message_longer_than_the_initial_buffer);
    RUN_TEST(catalog_load_reads_tag_labels);
    RUN_TEST(catalog_tag_returns_null_for_an_unknown_tag);
    RUN_TEST(catalog_load_ignores_a_tag_name_too_long_for_the_table);
    RUN_TEST(catalog_load_accepts_the_conversion_a_message_is_meant_to_have);
    RUN_TEST(catalog_load_rejects_a_conversion_of_the_wrong_type);
    RUN_TEST(catalog_load_rejects_a_dangerous_conversion);
    RUN_TEST(catalog_load_accepts_a_message_with_two_d_conversions);
    RUN_TEST(catalog_load_rejects_a_message_with_three_d_conversions);
    RUN_TEST(catalog_load_rejects_a_conversion_in_a_message_that_takes_none);
    RUN_TEST(catalog_load_accepts_an_escaped_percent_sign);
    RUN_TEST(catalog_load_replaces_a_value_loaded_earlier);
    RUN_TEST(catalog_load_keeps_values_the_second_file_does_not_define);
    RUN_TEST(catalog_load_leaves_the_catalog_untouched_when_the_file_is_missing);
    RUN_TEST(catalog_clear_removes_every_message_and_tag);
    RUN_TEST(catalog_key_name_is_the_name_used_in_lang_files);
    return UNITY_END();
}
