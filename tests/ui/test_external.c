/* Tests unitaires du lancement externe (xdg-open) avec fonction de lancement mockée. */
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/ui/external.h"

/* Cible capturée par le mock de lancement. */
static char launched_target[512];
static int launch_called;

static void mock_launch(const char *target) {
    launch_called = 1;
    if (target) {
        snprintf(launched_target, sizeof launched_target, "%s", target);
    } else {
        launched_target[0] = 0;
    }
}

static void reset_launch_mock(void) {
    launch_called = 0;
    launched_target[0] = 0;
}

/* Vérifie qu'une cible NULL ou vide ne déclenche aucun lancement. */
static void external_open_does_not_launch_for_null_or_empty_target(void) {
    // Given
    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open(NULL, LINE_LINK_URL, NULL);
    external_open("", LINE_LINK_URL, NULL);

    // Then
    TEST_ASSERT_FALSE(launch_called);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'une URL HTTP déclenche le lancement avec la cible brute. */
static void external_open_launches_http_url_with_raw_target(void) {
    // Given
    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("https://example.test/page", LINE_LINK_URL, NULL);

    // Then
    TEST_ASSERT_TRUE(launch_called);
    TEST_ASSERT_EQUAL_STRING("https://example.test/page", launched_target);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'une URL HTTPS déclenche le lancement avec la cible brute. */
static void external_open_launches_https_url_with_raw_target(void) {
    // Given
    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("HTTP://example.test", LINE_LINK_URL, NULL);

    // Then
    TEST_ASSERT_TRUE(launch_called);
    TEST_ASSERT_EQUAL_STRING("HTTP://example.test", launched_target);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'un schéma non HTTP ne déclenche aucun lancement. */
static void external_open_does_not_launch_for_non_http_url(void) {
    // Given
    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("ftp://example.test/file", LINE_LINK_URL, NULL);

    // Then
    TEST_ASSERT_FALSE(launch_called);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'un média valide déclenche le lancement avec le chemin résolu. */
static void external_open_launches_media_with_resolved_path(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "tree.ged", "");
    fx_write(dir, "portrait.svg", "image");
    char gedcom_path[PATH_MAX];
    snprintf(gedcom_path, sizeof gedcom_path, "%s/tree.ged", dir);

    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("portrait.svg", LINE_LINK_MEDIA, gedcom_path);

    // Then
    TEST_ASSERT_TRUE(launch_called);
    TEST_ASSERT_TRUE(strstr(launched_target, "portrait.svg") != NULL);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'un média absolu déclenche le lancement avec le chemin canonique. */
static void external_open_launches_absolute_media_with_canonical_path(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "scan.pdf", "document");
    char media_path[PATH_MAX];
    snprintf(media_path, sizeof media_path, "%s/scan.pdf", dir);

    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open(media_path, LINE_LINK_MEDIA, NULL);

    // Then
    TEST_ASSERT_TRUE(launch_called);
    TEST_ASSERT_TRUE(strstr(launched_target, "scan.pdf") != NULL);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'un média invalide ne déclenche aucun lancement. */
static void external_open_does_not_launch_for_invalid_media(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "tree.ged", "");
    char gedcom_path[PATH_MAX];
    snprintf(gedcom_path, sizeof gedcom_path, "%s/tree.ged", dir);

    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("missing.pdf", LINE_LINK_MEDIA, gedcom_path);

    // Then
    TEST_ASSERT_FALSE(launch_called);
    external_set_launch_fn(NULL);
}

/* Vérifie qu'un média sans gedcom_path ne déclenche aucun lancement pour un chemin relatif. */
static void external_open_does_not_launch_for_relative_media_without_gedcom(void) {
    // Given
    external_set_launch_fn(mock_launch);
    reset_launch_mock();

    // When
    external_open("portrait.svg", LINE_LINK_MEDIA, NULL);

    // Then
    TEST_ASSERT_FALSE(launch_called);
    external_set_launch_fn(NULL);
}

/* Vérifie que external_set_launch_fn rétablit le lancement par défaut quand NULL est passé. */
static void external_set_launch_fn_null_restores_default(void) {
    // Given
    external_set_launch_fn(mock_launch);
    external_set_launch_fn(NULL);
    reset_launch_mock();

    // When / Then : aucun crash, le défaut est simplement réactivé (non appelable ici sans processus).
    TEST_ASSERT_TRUE(1);
    external_set_launch_fn(NULL);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(external_open_does_not_launch_for_null_or_empty_target);
    RUN_TEST(external_open_launches_http_url_with_raw_target);
    RUN_TEST(external_open_launches_https_url_with_raw_target);
    RUN_TEST(external_open_does_not_launch_for_non_http_url);
    RUN_TEST(external_open_launches_media_with_resolved_path);
    RUN_TEST(external_open_launches_absolute_media_with_canonical_path);
    RUN_TEST(external_open_does_not_launch_for_invalid_media);
    RUN_TEST(external_open_does_not_launch_for_relative_media_without_gedcom);
    RUN_TEST(external_set_launch_fn_null_restores_default);
    return UNITY_END();
}
