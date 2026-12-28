/* Tests unitaires de la version du programme injectée par le build. */
#include <stddef.h>

#include "gedview/core/version.h"
#include "support/unity_support.h"

/* Vérifie que la version fournie par le build n'est jamais une chaîne vide. */
static void app_version_is_never_empty(void) {
    // Given
    // (version injectée par CMake ou valeur de repli "dev")

    // When
    const char *version = app_version();

    // Then
    TEST_ASSERT_NOT_NULL(version);
    TEST_ASSERT_TRUE(version[0] != '\0');
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(app_version_is_never_empty);
    return UNITY_END();
}
