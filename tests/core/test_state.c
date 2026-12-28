/* Tests unitaires de la mémoire entre sessions : chargement et sauvegarde des slots d'état. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "gedview/core/state.h"
#include "gedview/ui/platform.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Dirige l'état vers un sous-dossier neuf (non créé) du dossier temporaire et retourne son chemin. */
static const char *fresh_state_dir(void) {
    static char dir[512];
    snprintf(dir, sizeof dir, "%s/a/b/state", fx_tempdir());
    GEDVIEW_SETENV("GEDVIEW_STATE_DIR", dir);
    return dir;
}

/* Crée un fichier GEDCOM vide dans un dossier temporaire et retourne son chemin. */
static const char *gedcom_file(const char *name) {
    static char path[512];
    const char *dir = fx_tempdir();
    fx_write(dir, name, "0 HEAD\n");
    snprintf(path, sizeof path, "%s/%s", dir, name);
    return path;
}

/* Vérifie qu'une valeur enregistrée est relue, y compris dans des dossiers créés à la volée. */
static void state_save_then_load_returns_the_saved_value_and_creates_directories(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    const StateEntry entries[] = {{"INDI", "@I195@"}, {"FAM", "@F3@"}};
    char value[64];

    // When
    int saved = state_save(ged, entries, 2);
    int loaded = state_load(ged, "FAM", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(1, saved);
    TEST_ASSERT_EQUAL_INT(1, loaded);
    TEST_ASSERT_EQUAL_STRING("@F3@", value);
}

/* Vérifie qu'un slot jamais enregistré, ou une mémoire absente, ne renvoie rien. */
static void state_load_returns_zero_when_nothing_is_saved(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    char value[64] = "unchanged";

    // When
    int without_file = state_load(ged, "INDI", value, sizeof value);
    state_save(ged, &(StateEntry){"FAM", "@F1@"}, 1);
    int without_slot = state_load(ged, "INDI", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(0, without_file);
    TEST_ASSERT_EQUAL_INT(0, without_slot);
    TEST_ASSERT_EQUAL_STRING("unchanged", value);
}

/* Vérifie qu'une nouvelle sauvegarde remplace entièrement les anciennes valeurs du même fichier. */
static void state_save_replaces_the_previous_values_of_the_same_file(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    state_save(ged, (StateEntry[]){{"INDI", "@I1@"}, {"FAM", "@F1@"}}, 2);
    char value[64];

    // When
    state_save(ged, &(StateEntry){"INDI", "@I2@"}, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, state_load(ged, "INDI", value, sizeof value));
    TEST_ASSERT_EQUAL_STRING("@I2@", value);
    TEST_ASSERT_EQUAL_INT(0, state_load(ged, "FAM", value, sizeof value));
}

/* Vérifie que deux fichiers GEDCOM ont chacun leur mémoire. */
static void state_keeps_separate_values_for_each_gedcom_file(void) {
    // Given
    fresh_state_dir();
    const char *first = gedcom_file("one.ged");
    char first_copy[512];
    snprintf(first_copy, sizeof first_copy, "%s", first);
    const char *second = gedcom_file("two.ged");
    state_save(first_copy, &(StateEntry){"INDI", "@I1@"}, 1);
    state_save(second, &(StateEntry){"INDI", "@I2@"}, 1);
    char value[64];

    // When
    int loaded = state_load(first_copy, "INDI", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(1, loaded);
    TEST_ASSERT_EQUAL_STRING("@I1@", value);
}

/* Vérifie qu'un chemin équivalent (avec « ./ ») retrouve la même mémoire. */
static void state_identifies_a_file_by_its_canonical_path(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    char alias[600];
    snprintf(alias, sizeof alias, "%.*s/./a.ged", (int)(strrchr(ged, '/') - ged), ged);
    state_save(ged, &(StateEntry){"INDI", "@I7@"}, 1);
    char value[64];

    // When
    int loaded = state_load(alias, "INDI", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(1, loaded);
    TEST_ASSERT_EQUAL_STRING("@I7@", value);
}

/* Vérifie qu'un tampon trop petit fait échouer la lecture sans le modifier. */
static void state_load_fails_when_the_buffer_is_too_small(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    state_save(ged, &(StateEntry){"INDI", "@I195@"}, 1);
    char value[4] = "ok";

    // When
    int loaded = state_load(ged, "INDI", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(0, loaded);
    TEST_ASSERT_EQUAL_STRING("ok", value);
}

/* Vérifie qu'un slot ou une valeur vide ou contenant tabulation/saut de ligne est refusé sans rien écrire. */
static void state_save_rejects_invalid_fields(void) {
    // Given
    fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    const StateEntry bad[] = {
        {"", "@I1@"}, {"INDI", ""}, {"IN\tDI", "@I1@"}, {"INDI", "@I\n1@"}, {NULL, "@I1@"},
    };
    char value[64];

    for (int i = 0; i < 5; i++) {
        // When
        int saved = state_save(ged, &bad[i], 1);

        // Then
        TEST_ASSERT_EQUAL_INT(0, saved);
        TEST_ASSERT_EQUAL_INT(0, state_load(ged, "INDI", value, sizeof value));
    }
}

/* Vérifie que les lignes mal formées du fichier d'état sont ignorées sans gêner les valeurs valides. */
static void state_ignores_malformed_lines(void) {
    // Given
    const char *dir = fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    state_save(ged, &(StateEntry){"FAM", "@F1@"}, 1);
    char file[600], content[1024] = "garbage\nINDI\t\t/x\n\tvalue\t/x\n";
    snprintf(file, sizeof file, "%s/last-person", dir);
    FILE *f = fopen(file, "r");
    TEST_ASSERT_NOT_NULL(f);
    size_t used = strlen(content);
    used += fread(content + used, 1, sizeof content - used - 1, f);
    content[used] = 0;
    fclose(f);
    f = fopen(file, "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs(content, f);
    fclose(f);
    char value[64];

    // When
    int kept = state_load(ged, "FAM", value, sizeof value);
    state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, kept);
    TEST_ASSERT_EQUAL_INT(1, state_load(ged, "INDI", value, sizeof value));
}

/* Vérifie que state_save conserve les lignes malformées du fichier d'état (régression). */
static void state_save_preserves_malformed_lines(void) {
    // Given
    const char *dir = fresh_state_dir();
    const char *ged = gedcom_file("a.ged");
    state_save(ged, &(StateEntry){"FAM", "@F1@"}, 1);
    char file[600];
    snprintf(file, sizeof file, "%s/last-person", dir);
    FILE *f = fopen(file, "a");
    TEST_ASSERT_NOT_NULL(f);
    fputs("garbage\n", f);
    fclose(f);

    // When
    state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);

    // Then
    f = fopen(file, "r");
    TEST_ASSERT_NOT_NULL(f);
    char buf[1024];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    buf[n] = '\0';
    fclose(f);
    TEST_ASSERT_NOT_NULL(strstr(buf, "garbage"));
}

/* Vérifie qu'en l'absence de GEDVIEW_STATE_DIR le dossier est $XDG_STATE_HOME/gedview. */
static void state_falls_back_to_xdg_state_home(void) {
    // Given
    GEDVIEW_UNSETENV("GEDVIEW_STATE_DIR");
    char xdg[512];
    snprintf(xdg, sizeof xdg, "%s/xdg", fx_tempdir());
    GEDVIEW_SETENV("XDG_STATE_HOME", xdg);
    const char *ged = gedcom_file("a.ged");
    char value[64], file[600];
    snprintf(file, sizeof file, "%s/gedview/last-person", xdg);

    // When
    int saved = state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, saved);
    TEST_ASSERT_EQUAL_INT(1, state_load(ged, "INDI", value, sizeof value));
    TEST_ASSERT_EQUAL_INT(0, remove(file));
    GEDVIEW_UNSETENV("XDG_STATE_HOME");
}

/* Vérifie qu'en dernier recours le dossier est ~/.local/state/gedview. */
static void state_falls_back_to_the_home_directory(void) {
    // Given
    GEDVIEW_UNSETENV("GEDVIEW_STATE_DIR");
    GEDVIEW_UNSETENV("XDG_STATE_HOME");
    char home[512];
    snprintf(home, sizeof home, "%s/home", fx_tempdir());
    GEDVIEW_SETENV("HOME", home);
    const char *ged = gedcom_file("a.ged");
    char value[64];

    // When
    int saved = state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(1, saved);
    TEST_ASSERT_EQUAL_INT(1, state_load(ged, "INDI", value, sizeof value));
}

/* Vérifie qu'aucune mémorisation n'est possible sans variable permettant de trouver un dossier. */
static void state_fails_without_any_usable_directory_variable(void) {
    // Given
    GEDVIEW_UNSETENV("GEDVIEW_STATE_DIR");
    GEDVIEW_UNSETENV("XDG_STATE_HOME");
    GEDVIEW_UNSETENV("HOME");
    const char *ged = gedcom_file("a.ged");
    char value[64];

    // When
    int saved = state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);
    int loaded = state_load(ged, "INDI", value, sizeof value);

    // Then
    TEST_ASSERT_EQUAL_INT(0, saved);
    TEST_ASSERT_EQUAL_INT(0, loaded);
}

/* Vérifie qu'un dossier d'état non créable (un fichier le bloque) fait échouer la sauvegarde. */
static void state_save_fails_when_the_directory_cannot_be_created(void) {
    // Given
    const char *dir = fx_tempdir();
    fx_write(dir, "blocker", "x");
    char blocked[600];
    snprintf(blocked, sizeof blocked, "%s/blocker/state", dir);
    GEDVIEW_SETENV("GEDVIEW_STATE_DIR", blocked);
    const char *ged = gedcom_file("a.ged");

    // When
    int saved = state_save(ged, &(StateEntry){"INDI", "@I1@"}, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(0, saved);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(state_save_then_load_returns_the_saved_value_and_creates_directories);
    RUN_TEST(state_load_returns_zero_when_nothing_is_saved);
    RUN_TEST(state_save_replaces_the_previous_values_of_the_same_file);
    RUN_TEST(state_keeps_separate_values_for_each_gedcom_file);
    RUN_TEST(state_identifies_a_file_by_its_canonical_path);
    RUN_TEST(state_load_fails_when_the_buffer_is_too_small);
    RUN_TEST(state_save_rejects_invalid_fields);
    RUN_TEST(state_ignores_malformed_lines);
    RUN_TEST(state_save_preserves_malformed_lines);
    RUN_TEST(state_falls_back_to_xdg_state_home);
    RUN_TEST(state_falls_back_to_the_home_directory);
    RUN_TEST(state_fails_without_any_usable_directory_variable);
    RUN_TEST(state_save_fails_when_the_directory_cannot_be_created);
    return UNITY_END();
}
