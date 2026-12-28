/* Tests unitaires de la sélection de langue et des messages traduits. */
#include <stdlib.h>

#include "gedview/i18n/i18n.h"
#include "gedview/ui/platform.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Dossier avec en.lang et fr.lang ; fr n'a pas S_DETAIL ni TAG.DATE (repli sur l'anglais attendu). */
/* Crée un répertoire temporaire contenant les catalogues minimaux anglais et français. */
static const char *two_languages(void) {
    const char *dir = fx_tempdir();
    fx_write(dir, "en.lang", "NONAME=Unnamed\nDETAIL= Details \nTAG.NAME=Name\nTAG.DATE=Date\n");
    fx_write(dir, "fr.lang", "NONAME=Sans nom\nTAG.NAME=Nom\n");
    GEDVIEW_SETENV("GEDVIEW_LANG_DIR", dir);
    return dir;
}

/* Supprime les variables de locale afin d'isoler le choix de langue de l'environnement. */
static void clear_locale_environment(void) {
    GEDVIEW_UNSETENV("LC_ALL");
    GEDVIEW_UNSETENV("LC_MESSAGES");
    GEDVIEW_UNSETENV("LANG");
}

/* Vérifie que T retourne le nom de clé si aucun catalogue ne fournit le message. */
static void t_returns_the_key_name_when_no_language_defines_the_message(void) {
    // Given
    two_languages();

    // When
    lang_init("en");

    // Then
    TEST_ASSERT_EQUAL_STRING("SEARCH", T(S_SEARCH));
}

/* Vérifie que la clé spéciale BLANK produit toujours une chaîne vide. */
static void t_returns_an_empty_string_for_the_blank_message(void) {
    // Given
    two_languages();
    lang_init("en");

    // When
    const char *blank = T(S_BLANK);

    // Then
    TEST_ASSERT_EQUAL_STRING("", blank);
}

/* Vérifie que la langue explicitement imposée est sélectionnée. */
static void lang_init_uses_the_forced_language(void) {
    // Given
    two_languages();

    // When
    lang_init("fr");

    // Then
    TEST_ASSERT_EQUAL_STRING("Sans nom", T(S_NONAME));
}

/* Vérifie qu'un code régional forcé est reconnu par son préfixe de langue. */
static void lang_init_matches_a_forced_locale_code_by_its_language_prefix(void) {
    // Given
    two_languages();

    // When
    lang_init("fr_FR.UTF-8");

    // Then
    TEST_ASSERT_EQUAL_STRING("Sans nom", T(S_NONAME));
}

/* Vérifie qu'une clé absente de la langue choisie utilise sa valeur anglaise. */
static void t_falls_back_to_english_when_the_selected_language_lacks_the_message(void) {
    // Given
    two_languages();

    // When
    lang_init("fr");

    // Then
    TEST_ASSERT_EQUAL_STRING(" Details ", T(S_DETAIL));
}

/* Vérifie que lang_init choisit une langue présente dans les variables d'environnement. */
static void lang_init_reads_the_language_from_the_environment(void) {
    // Given
    two_languages();
    clear_locale_environment();
    GEDVIEW_SETENV("LANG", "fr_FR.UTF-8");

    // When
    lang_init(NULL);

    // Then
    TEST_ASSERT_EQUAL_STRING("Sans nom", T(S_NONAME));
}

/* Vérifie que LC_ALL a priorité sur LANG pour choisir la langue. */
static void lang_init_gives_lc_all_precedence_over_lang(void) {
    // Given
    two_languages();
    clear_locale_environment();
    GEDVIEW_SETENV("LC_ALL", "en_US.UTF-8");
    GEDVIEW_SETENV("LANG", "fr_FR.UTF-8");

    // When
    lang_init(NULL);

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", T(S_NONAME));
}

/* Vérifie qu'une variable de langue définie mais inconnue bloque les suivantes. */
static void lang_init_does_not_look_further_when_the_first_defined_variable_is_unavailable(void) {
    // Given
    two_languages();
    clear_locale_environment();
    GEDVIEW_SETENV("LC_ALL", "de_DE.UTF-8");
    GEDVIEW_SETENV("LANG", "fr_FR.UTF-8");

    // When
    lang_init(NULL);

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", T(S_NONAME));
}

/* Vérifie qu'un code forcé inconnu laisse la sélection retomber sur l'environnement. */
static void lang_init_falls_back_to_the_environment_when_the_forced_language_is_unknown(void) {
    // Given
    two_languages();
    clear_locale_environment();
    GEDVIEW_SETENV("LANG", "fr_FR.UTF-8");

    // When
    lang_init("xx");

    // Then
    TEST_ASSERT_EQUAL_STRING("Sans nom", T(S_NONAME));
}

/* Vérifie que l'anglais est choisi lorsqu'aucune préférence de langue n'existe. */
static void lang_init_defaults_to_english_without_any_locale_information(void) {
    // Given
    two_languages();
    clear_locale_environment();

    // When
    lang_init(NULL);

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", T(S_NONAME));
}

/* Vérifie qu'une nouvelle initialisation ne conserve pas les anciens catalogues. */
static void lang_init_called_again_forgets_the_previous_catalogs(void) {
    // Given
    const char *first = fx_tempdir();
    fx_write(first, "en.lang", "NONAME=One\nDETAIL=Old\n");
    GEDVIEW_SETENV("GEDVIEW_LANG_DIR", first);
    lang_init("en");
    const char *second = fx_tempdir();
    fx_write(second, "en.lang", "NONAME=Two\n");
    GEDVIEW_SETENV("GEDVIEW_LANG_DIR", second);

    // When
    lang_init("en");

    // Then
    TEST_ASSERT_EQUAL_STRING("Two", T(S_NONAME));
    TEST_ASSERT_EQUAL_STRING("DETAIL", T(S_DETAIL));
}

/* Vérifie que lang_cycle passe à la langue suivante disponible. */
static void lang_cycle_selects_the_next_language(void) {
    // Given
    two_languages();
    lang_init("en");

    // When
    lang_cycle();

    // Then
    TEST_ASSERT_EQUAL_STRING("Sans nom", T(S_NONAME));
}

/* Vérifie que lang_cycle revient à la première langue après la dernière. */
static void lang_cycle_wraps_around_to_the_first_language(void) {
    // Given
    two_languages();
    lang_init("fr");

    // When
    lang_cycle();

    // Then
    TEST_ASSERT_EQUAL_STRING("Unnamed", T(S_NONAME));
}

/* Vérifie que lang_current_code retourne le code de la langue sélectionnée. */
static void lang_current_code_returns_the_selected_language_code(void) {
    // Given
    two_languages();

    // When
    lang_init("fr");

    // Then
    TEST_ASSERT_EQUAL_STRING("fr", lang_current_code());
}

/* Vérifie que lang_current_code retourne "en" par défaut quand aucune préférence n'est définie. */
static void lang_current_code_returns_english_by_default(void) {
    // Given
    two_languages();
    clear_locale_environment();

    // When
    lang_init(NULL);

    // Then
    TEST_ASSERT_EQUAL_STRING("en", lang_current_code());
}

/* Vérifie que tag_label retourne le libellé de la langue active. */
static void tag_label_uses_the_selected_language(void) {
    // Given
    two_languages();
    lang_init("fr");

    // When
    const char *label = tag_label("NAME");

    // Then
    TEST_ASSERT_EQUAL_STRING("Nom", label);
}

/* Vérifie qu'un libellé de tag absent dans la langue active retombe sur l'anglais. */
static void tag_label_falls_back_to_english_when_the_selected_language_lacks_the_tag(void) {
    // Given
    two_languages();
    lang_init("fr");

    // When
    const char *label = tag_label("DATE");

    // Then
    TEST_ASSERT_EQUAL_STRING("Date", label);
}

/* Vérifie qu'un tag inconnu de tous les catalogues est retourné tel quel. */
static void tag_label_returns_the_tag_itself_when_no_language_knows_it(void) {
    // Given
    two_languages();
    lang_init("fr");

    // When
    const char *label = tag_label("ZZZZ");

    // Then
    TEST_ASSERT_EQUAL_STRING("ZZZZ", label);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(t_returns_the_key_name_when_no_language_defines_the_message);
    RUN_TEST(t_returns_an_empty_string_for_the_blank_message);
    RUN_TEST(lang_init_uses_the_forced_language);
    RUN_TEST(lang_init_matches_a_forced_locale_code_by_its_language_prefix);
    RUN_TEST(t_falls_back_to_english_when_the_selected_language_lacks_the_message);
    RUN_TEST(lang_init_reads_the_language_from_the_environment);
    RUN_TEST(lang_init_gives_lc_all_precedence_over_lang);
    RUN_TEST(lang_init_does_not_look_further_when_the_first_defined_variable_is_unavailable);
    RUN_TEST(lang_init_falls_back_to_the_environment_when_the_forced_language_is_unknown);
    RUN_TEST(lang_init_defaults_to_english_without_any_locale_information);
    RUN_TEST(lang_init_called_again_forgets_the_previous_catalogs);
    RUN_TEST(lang_cycle_selects_the_next_language);
    RUN_TEST(lang_cycle_wraps_around_to_the_first_language);
    RUN_TEST(lang_current_code_returns_the_selected_language_code);
    RUN_TEST(lang_current_code_returns_english_by_default);
    RUN_TEST(tag_label_uses_the_selected_language);
    RUN_TEST(tag_label_falls_back_to_english_when_the_selected_language_lacks_the_tag);
    RUN_TEST(tag_label_returns_the_tag_itself_when_no_language_knows_it);
    return UNITY_END();
}
