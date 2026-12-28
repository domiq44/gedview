/* Tests unitaires du parsing des arguments de la ligne de commande. */
#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/core/args.h"

#include <string.h>

/* Vérifie qu'un appel sans option extrait le chemin GEDCOM. */
static void gedview_parse_args_extracts_the_gedcom_path(void) {
    // Given
    char *argv[] = {"gedview", "file.ged", NULL};
    const char *forced = "x";
    const char *path = NULL;

    // When
    int rc = gedview_parse_args(2, argv, &forced, &path);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_NULL(forced);
    TEST_ASSERT_EQUAL_STRING("file.ged", path);
}

/* Vérifie que l'option -l extrait le code de langue et le chemin. */
static void gedview_parse_args_handles_the_language_option(void) {
    // Given
    char *argv[] = {"gedview", "-l", "fr", "file.ged", NULL};
    const char *forced = NULL;
    const char *path = NULL;

    // When
    int rc = gedview_parse_args(4, argv, &forced, &path);

    // Then
    TEST_ASSERT_EQUAL_INT(0, rc);
    TEST_ASSERT_EQUAL_STRING("fr", forced);
    TEST_ASSERT_EQUAL_STRING("file.ged", path);
}

/* Vérifie qu'un nombre d'arguments incorrect est rejeté. */
static void gedview_parse_args_rejects_wrong_argument_count(void) {
    // Given
    char *argv[] = {"gedview", NULL};
    const char *forced = NULL;
    const char *path = "unchanged";

    // When
    int rc = gedview_parse_args(1, argv, &forced, &path);

    // Then
    TEST_ASSERT_EQUAL_INT(1, rc);
    TEST_ASSERT_NULL(path);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(gedview_parse_args_extracts_the_gedcom_path);
    RUN_TEST(gedview_parse_args_handles_the_language_option);
    RUN_TEST(gedview_parse_args_rejects_wrong_argument_count);
    return UNITY_END();
}
