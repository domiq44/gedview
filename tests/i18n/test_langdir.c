/* Tests unitaires de la découverte du dossier de langues et des codes .lang. */
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "gedview/i18n/langdir.h"
#include "gedview/ui/platform.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Libère les codes alloués par langdir_list après les assertions du scénario. */
static void free_codes(char **codes, int count) {
    for (int i = 0; i < count; i++)
        free(codes[i]);
}

/* Vérifie que GEDVIEW_LANG_DIR est utilisé lorsqu'il contient la langue de base. */
static void langdir_find_returns_the_directory_given_by_the_environment(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "en.lang", "NONAME=x\n");
    GEDVIEW_SETENV("GEDVIEW_LANG_DIR", dir);
    char out[PATH_MAX + 8];

    // When
    int found = langdir_find(out, sizeof out);

    // Then
    TEST_ASSERT_TRUE(found);
    TEST_ASSERT_EQUAL_STRING(dir, out);
}

/* Vérifie qu'un dossier d'environnement sans anglais n'est pas retenu. */
static void langdir_find_ignores_an_environment_directory_without_the_base_language(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "fr.lang", "NONAME=x\n");
    GEDVIEW_SETENV("GEDVIEW_LANG_DIR", dir);
    char out[PATH_MAX + 8] = "";

    // When
    int found = langdir_find(out, sizeof out);

    // Then
    TEST_ASSERT_TRUE(!found || strcmp(out, dir) != 0);
}

/* Vérifie que la recherche retombe sur le dossier lang du projet. */
static void langdir_find_falls_back_to_the_lang_directory_of_the_project(void) {
    // Given
    GEDVIEW_UNSETENV("GEDVIEW_LANG_DIR");
    char out[PATH_MAX + 8] = "";

    // When
    int found = langdir_find(out, sizeof out);

    // Then
    TEST_ASSERT_TRUE(found); /* les tests s'exécutent depuis la racine du projet (make test) */
}

/* Vérifie que les codes de langue trouvés sont retournés par ordre alphabétique. */
static void langdir_list_returns_the_language_codes_in_alphabetical_order(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "fr.lang", "");
    fx_write(dir, "en.lang", "");
    fx_write(dir, "de.lang", "");
    char *codes[8];

    // When
    int n = langdir_list(dir, codes, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(3, n);
    TEST_ASSERT_EQUAL_STRING("de", codes[0]);
    TEST_ASSERT_EQUAL_STRING("en", codes[1]);
    TEST_ASSERT_EQUAL_STRING("fr", codes[2]);
    free_codes(codes, n);
}

/* Vérifie que les fichiers sans suffixe .lang ne sont pas listés comme langues. */
static void langdir_list_ignores_files_that_are_not_lang_files(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "en.lang", "");
    fx_write(dir, "readme.txt", "");
    fx_write(dir, "fr.lang.bak", "");
    fx_write(dir, ".lang", "");
    char *codes[8];

    // When
    int n = langdir_list(dir, codes, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(1, n);
    TEST_ASSERT_EQUAL_STRING("en", codes[0]);
    free_codes(codes, n);
}

/* Vérifie que les codes de langue dépassant huit caractères sont ignorés. */
static void langdir_list_ignores_codes_longer_than_eight_characters(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "abcdefgh.lang", "");
    fx_write(dir, "abcdefghi.lang", "");
    char *codes[8];

    // When
    int n = langdir_list(dir, codes, 8);

    // Then
    TEST_ASSERT_EQUAL_INT(1, n);
    TEST_ASSERT_EQUAL_STRING("abcdefgh", codes[0]);
    free_codes(codes, n);
}

/* Vérifie que la liste ne dépasse jamais la capacité fournie par l'appelant. */
static void langdir_list_never_returns_more_codes_than_the_limit(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "de.lang", "");
    fx_write(dir, "en.lang", "");
    fx_write(dir, "fr.lang", "");
    char *codes[2];

    // When
    int n = langdir_list(dir, codes, 2);

    // Then
    TEST_ASSERT_EQUAL_INT(2, n);
    free_codes(codes, n);
}

/* Vérifie qu'un dossier sans fichiers .lang produit une liste vide. */
static void langdir_list_returns_zero_for_a_directory_without_lang_files(void) {
    // Given
    const char *dir = fx_tempdir();
    char *codes[4];

    // When
    int n = langdir_list(dir, codes, 4);

    // Then
    TEST_ASSERT_EQUAL_INT(0, n);
}

/* Vérifie qu'un dossier de langues inexistant ne fournit aucun code. */
static void langdir_list_returns_zero_for_a_missing_directory(void) {
    // Given
    const char *dir = "/nonexistent/lang/dir";
    char *codes[4];

    // When
    int n = langdir_list(dir, codes, 4);

    // Then
    TEST_ASSERT_EQUAL_INT(0, n);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(langdir_find_returns_the_directory_given_by_the_environment);
    RUN_TEST(langdir_find_ignores_an_environment_directory_without_the_base_language);
    RUN_TEST(langdir_find_falls_back_to_the_lang_directory_of_the_project);
    RUN_TEST(langdir_list_returns_the_language_codes_in_alphabetical_order);
    RUN_TEST(langdir_list_ignores_files_that_are_not_lang_files);
    RUN_TEST(langdir_list_ignores_codes_longer_than_eight_characters);
    RUN_TEST(langdir_list_never_returns_more_codes_than_the_limit);
    RUN_TEST(langdir_list_returns_zero_for_a_directory_without_lang_files);
    RUN_TEST(langdir_list_returns_zero_for_a_missing_directory);
    return UNITY_END();
}
