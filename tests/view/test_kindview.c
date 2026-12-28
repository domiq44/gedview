#include "gedview/i18n/i18n.h"
#include "support/unity_support.h"
#include "gedview/view/kindview.h"

/* Vérifie que chaque touche de vue est associée au bon type d'enregistrement. */
static void kind_from_key_maps_each_view_key_to_its_kind(void) {
    // Given
    const int keys[] = {'i', 'f', 's', 'r', 'm', 'n', 'c'};
    const Kind kinds[] = {K_INDI, K_FAM, K_SRC, K_REPO, K_OBJ, K_NOTE, K_CITA};

    for (int i = 0; i < 7; i++) {
        // When
        int kind = kind_from_key(keys[i]);

        // Then
        TEST_ASSERT_EQUAL_INT(kinds[i], kind);
    }
}

/* Vérifie que 'F' majuscule n'est pas la vue famille mais 'f' minuscule l'est. */
static void kind_from_key_is_case_sensitive(void) {
    // Given
    const int upper = 'F';
    const int lower = 'f';

    // When
    int upper_kind = kind_from_key(upper);
    int lower_kind = kind_from_key(lower);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, upper_kind);
    TEST_ASSERT_EQUAL_INT(K_FAM, lower_kind);
}

/* Vérifie qu'une touche sans vue associée produit le code -1. */
static void kind_from_key_returns_minus_one_for_keys_without_a_view(void) {
    // Given
    const int keys[] = {'x', 'q', 'v', ' ', 0};

    for (int i = 0; i < 5; i++) {
        // When
        int kind = kind_from_key(keys[i]);

        // Then
        TEST_ASSERT_EQUAL_INT(-1, kind);
    }
}

/* Vérifie que les codes spéciaux ncurses hors ASCII ne sélectionnent aucune vue. */
static void kind_from_key_returns_minus_one_for_special_keys_beyond_ascii(void) {
    // Given
    const int key = 0x103; /* KEY_UP et autres codes ncurses */

    // When
    int kind = kind_from_key(key);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, kind);
}

/* Vérifie qu'un code de touche négatif est rejeté sans accès hors limites. */
static void kind_from_key_returns_minus_one_for_a_negative_key(void) {
    // Given
    const int key = -1; /* ERR */

    // When
    int kind = kind_from_key(key);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, kind);
}

/* Vérifie que chaque type de liste possède son propre identifiant de titre. */
static void kind_title_id_gives_each_kind_its_own_title(void) {
    // Given
    const Kind kinds[] = {K_INDI, K_FAM, K_SRC, K_REPO, K_OBJ, K_NOTE, K_CITA};
    const int titles[] = {S_T_INDI, S_T_FAM, S_T_SRC, S_T_REPO, S_T_OBJ, S_T_NOTE, S_T_CITA};

    for (int i = 0; i < 7; i++) {
        // When
        int id = kind_title_id(kinds[i]);

        // Then
        TEST_ASSERT_EQUAL_INT(titles[i], id);
    }
}

/* Vérifie que chaque slot retrouve le type dont il provient. */
static void kind_slot_round_trips_through_kind_from_slot(void) {
    // Given
    const Kind kinds[] = {K_INDI, K_FAM, K_SRC, K_REPO, K_OBJ, K_NOTE};
    const char *slots[] = {"INDI", "FAM", "SOUR", "REPO", "OBJE", "NOTE"};

    for (int i = 0; i < 6; i++) {
        // When
        const char *slot = kind_slot(kinds[i]);
        int kind = kind_from_slot(slot);

        // Then
        TEST_ASSERT_EQUAL_STRING(slots[i], slot);
        TEST_ASSERT_EQUAL_INT(kinds[i], kind);
    }
}

/* Vérifie que les citations n'ont pas de slot. */
static void kind_slot_is_null_for_citations(void) {
    // Given
    const Kind kind = K_CITA;

    // When
    const char *slot = kind_slot(kind);

    // Then
    TEST_ASSERT_NULL(slot);
}

/* Vérifie qu'un nom de slot inconnu produit le code -1. */
static void kind_from_slot_returns_minus_one_for_an_unknown_slot(void) {
    // Given
    const char *slots[] = {"", "indi", "CITA", "VIEW"};

    for (int i = 0; i < 4; i++) {
        // When
        int kind = kind_from_slot(slots[i]);

        // Then
        TEST_ASSERT_EQUAL_INT(-1, kind);
    }
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(kind_from_key_maps_each_view_key_to_its_kind);
    RUN_TEST(kind_from_key_is_case_sensitive);
    RUN_TEST(kind_from_key_returns_minus_one_for_keys_without_a_view);
    RUN_TEST(kind_from_key_returns_minus_one_for_special_keys_beyond_ascii);
    RUN_TEST(kind_from_key_returns_minus_one_for_a_negative_key);
    RUN_TEST(kind_title_id_gives_each_kind_its_own_title);
    RUN_TEST(kind_slot_round_trips_through_kind_from_slot);
    RUN_TEST(kind_slot_is_null_for_citations);
    RUN_TEST(kind_from_slot_returns_minus_one_for_an_unknown_slot);
    return UNITY_END();
}
