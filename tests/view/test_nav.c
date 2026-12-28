/* Tests unitaires des accesseurs et de la restauration de vue (nav). */
#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/nav.h"

#include <string.h>

#include "gedview/core/alloc.h"

/* Handler de test qui enregistre l'opération ayant échoué. */
static const char *nav_last_failed_op = NULL;

static void nav_test_alloc_fail_handler(const char *operation) { nav_last_failed_op = operation; }

static void nav_reset_handler(void) {
    nav_last_failed_op = NULL;
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Individus triés : Alice (I1, F), Bob (I2, M), Carol (I3, F). Une famille F1, une source S1. */
static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SEX F\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 SEX M\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 SEX F\n"
                          "0 @F1@ FAM\n1 HUSB @I2@\n1 WIFE @I1@\n"
                          "0 @S1@ SOUR\n1 TITL Registre\n";

/* --- nav_init / nav_current / nav_count --- */

/* Vérifie que l'état initial affiche la liste des individus en haut. */
static void nav_init_starts_on_the_individuals_list_at_the_top(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);

    // When
    nav_init(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_INDI, nav.kind);
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* Vérifie que nav_count reflète la taille de la liste de la vue active. */
static void nav_count_is_the_size_of_the_displayed_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    int individuals = nav_count(&nav, &db);
    nav_set_kind(&nav, K_FAM);
    int families = nav_count(&nav, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(3, individuals);
    TEST_ASSERT_EQUAL_INT(1, families);
}

/* Vérifie que nav_current retourne l'enregistrement sélectionné. */
static void nav_current_returns_the_selected_record(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    const Node *cur = nav_current(&nav, &db);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I2@", cur->xref);
}

/* Vérifie que nav_current retourne NULL lorsque la liste active est vide. */
static void nav_current_returns_null_when_the_list_is_empty(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_NOTE);

    // When
    const Node *cur = nav_current(&nav, &db);

    // Then
    TEST_ASSERT_NULL(cur);
}

/* Vérifie qu'une sélection hors limites est ramenée au dernier élément. */
static void nav_current_clamps_a_selection_beyond_the_end_of_the_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 99;

    // When
    const Node *cur = nav_current(&nav, &db);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I3@", cur->xref);
}

/* --- nav_toggle_focus --- */

/* Vérifie que chaque bascule de focus alterne entre liste et détail. */
static void nav_toggle_focus_alternates_between_list_and_detail(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_toggle_focus(&nav);
    int after_first = nav.focus_detail;
    nav_toggle_focus(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(1, after_first);
    TEST_ASSERT_EQUAL_INT(0, nav.focus_detail);
}

/* --- nav_record --- */

/* Vérifie que pour la vue active nav_record retourne l'enregistrement sélectionné. */
static void nav_record_uses_the_selection_for_the_current_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    const Node *rec = nav_record(&nav, &db, K_INDI);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I2@", rec->xref);
}

/* Vérifie que pour une liste inactive nav_record utilise la sélection mémorisée. */
static void nav_record_uses_the_saved_selection_for_an_inactive_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 2;
    nav_set_kind(&nav, K_FAM);

    // When
    const Node *rec = nav_record(&nav, &db, K_INDI);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I3@", rec->xref);
}

/* Vérifie que nav_record retourne NULL pour une liste vide. */
static void nav_record_returns_null_for_an_empty_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    const Node *rec = nav_record(&nav, &db, K_NOTE);

    // Then
    TEST_ASSERT_NULL(rec);
}

/* Vérifie qu'une sélection hors limites est ramenée au dernier enregistrement. */
static void nav_record_clamps_an_out_of_range_selection(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 99;

    // When
    const Node *rec = nav_record(&nav, &db, K_INDI);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I3@", rec->xref);
}

/* --- nav_restore_record --- */

/* Vérifie que la restauration dans la vue active sélectionne l'enregistrement sans historique. */
static void nav_restore_record_selects_the_record_in_the_current_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    int found = nav_restore_record(&nav, &db, K_INDI, "@I3@");

    // Then
    TEST_ASSERT_EQUAL_INT(1, found);
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
}

/* Vérifie que la restauration dans une liste inactive met à jour sa sélection mémorisée sans changer de vue.
 */
static void nav_restore_record_updates_the_saved_selection_of_an_inactive_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_FAM);

    // When
    int found = nav_restore_record(&nav, &db, K_INDI, "@I2@");

    // Then
    TEST_ASSERT_EQUAL_INT(1, found);
    TEST_ASSERT_EQUAL_INT(K_FAM, nav.kind);
    TEST_ASSERT_EQUAL_STRING("@I2@", nav_record(&nav, &db, K_INDI)->xref);
}

/* Vérifie qu'un XREF inconnu retourne 0 et laisse la sélection inchangée. */
static void nav_restore_record_returns_zero_for_an_unknown_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    int found = nav_restore_record(&nav, &db, K_INDI, "@I9@");

    // Then
    TEST_ASSERT_EQUAL_INT(0, found);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'un XREF appartenant à un autre type retourne 0 et laisse la sélection inchangée. */
static void nav_restore_record_returns_zero_for_an_xref_of_another_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    int found = nav_restore_record(&nav, &db, K_INDI, "@F1@");

    // Then
    TEST_ASSERT_EQUAL_INT(0, found);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* --- nav_restore_view --- */

/* Vérifie que nav_restore_view affiche la liste demandée sans toucher à l'historique. */
static void nav_restore_view_switches_the_list_without_history(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_restore_view(&nav, K_SRC);

    // Then
    TEST_ASSERT_EQUAL_INT(K_SRC, nav.kind);
    TEST_ASSERT_EQUAL_INT(0, (int)nav.history_count);
}

/* Vérifie que nav_restore_view referme l'arbre et la liste des enfants. */
static void nav_restore_view_closes_the_tree_and_the_child_menu(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.tree = 1;
    nav.menu = 1;

    // When
    nav_restore_view(&nav, K_FAM);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.tree);
    TEST_ASSERT_EQUAL_INT(0, nav.menu);
}

/* Individus avec des notes pour tester le filtre par tag (I1 : NOTE "hello world",
   I2 : NOTE "Hello", I3 : sans NOTE). */
static const char *TREE_FILTER = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 NOTE hello world\n"
                                 "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 NOTE Hello\n"
                                 "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n";

/* Individus liés par une famille pour tester le filtre SPOUSE (nom du conjoint).
   I1 (Alice ALPHA) est l'épouse de I2 (Jean DUPONT) via F1.
   I2 (Jean DUPONT) est le mari de I1 (Alice ALPHA) via F1. */
static const char *SPOUSE_FILTER = "0 @I1@ INDI\n"
                                   "1 NAME Alice/ALPHA/\n"
                                   "1 FAMS @F1@\n"
                                   "0 @I2@ INDI\n"
                                   "1 NAME Jean/DUPONT/\n"
                                   "1 FAMS @F1@\n"
                                   "0 @F1@ FAM\n"
                                   "1 HUSB @I2@\n"
                                   "1 WIFE @I1@\n";
/* Individu avec un nom accentué pour tester l'insensibilité aux accents. */
static const char *ACCENT_FILTER = "0 @I1@ INDI\n"
                                   "1 NAME José/GARCIA/\n";
static void set_filter_note(Nav *nav, const char *value) {
    nav->filter_panel = 1;
    strncpy(nav->filter[0].tag, "NOTE", sizeof(nav->filter[0].tag) - 1);
    nav->filter[0].tag[sizeof(nav->filter[0].tag) - 1] = '\0';
    strncpy(nav->filter[0].value, value, sizeof(nav->filter[0].value) - 1);
    nav->filter[0].value[sizeof(nav->filter[0].value) - 1] = '\0';
    nav->filter_count = 1;
    nav_filter_apply(nav);
}

/* Vérifie que le filtre matche une sous-chaîne case-insensitive sur le tag NOTE. */
static void nav_filter_matches_case_insensitive_substring(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "HELLO");

    // When
    const Node *i1 = db.lists[K_INDI].items[0];
    const Node *i2 = db.lists[K_INDI].items[1];
    const Node *i3 = db.lists[K_INDI].items[2];

    // Then
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i1));
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i2));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i3));
}

/* Vérifie que contains_ci ne produit pas de faux positif quand le dernier
   caractère du needle diffère de haystack (régression). */
static void nav_filter_matches_does_not_false_positive_on_last_char(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "helx");

    // When
    const Node *i1 = db.lists[K_INDI].items[0];

    // Then
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i1));
}

/* Vérifie que le filtre matche à n'importe quelle profondeur dans les sous-nœuds du tag. */
static void nav_filter_matches_at_any_depth(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "world");

    // When
    const Node *i1 = db.lists[K_INDI].items[0];
    const Node *i2 = db.lists[K_INDI].items[1];
    const Node *i3 = db.lists[K_INDI].items[2];

    // Then
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i1));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i2));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i3));
}

/* Vérifie que le filtre SPOUSE matche l'individu dont le conjoint porte le nom cherché. */
static void nav_filter_matches_spouse_by_name(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SPOUSE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_panel = 1;
    strncpy(nav.filter[0].tag, "SPOUSE", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "DUPONT", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav.filter_count = 1;
    nav_filter_apply(&nav);

    // When
    const Node *i1 = db.lists[K_INDI].items[0]; /* Alice ALPHA, conjointe de Jean DUPONT */
    const Node *i2 = db.lists[K_INDI].items[1]; /* Jean DUPONT, conjoint de Alice ALPHA */

    // Then
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i1));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i2));
}

/* Vérifie que le filtre SPOUSE matche dans les deux sens (mari ou femme). */
static void nav_filter_matches_spouse_reverse(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(SPOUSE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_panel = 1;
    strncpy(nav.filter[0].tag, "SPOUSE", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "ALPHA", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav.filter_count = 1;
    nav_filter_apply(&nav);

    // When
    const Node *i1 = db.lists[K_INDI].items[0]; /* Alice ALPHA */
    const Node *i2 = db.lists[K_INDI].items[1]; /* Jean DUPONT, conjoint de Alice ALPHA */

    // Then
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, i1));
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i2));
}

/* Vérifie que le filtre est insensible aux accents (JOSE matche José GARCIA). */
static void nav_filter_matches_accent_insensitive(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(ACCENT_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_panel = 1;
    strncpy(nav.filter[0].tag, "NAME", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "JOSE", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav.filter_count = 1;
    nav_filter_apply(&nav);

    // When
    const Node *i1 = db.lists[K_INDI].items[0];

    // Then
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i1));
}

/* Vérifie que le filtre est insensible à la casse et aux accents (jose matche José GARCIA). */
static void nav_filter_matches_case_and_accent_insensitive(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(ACCENT_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_panel = 1;
    strncpy(nav.filter[0].tag, "NAME", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "jose", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav.filter_count = 1;
    nav_filter_apply(&nav);

    // When
    const Node *i1 = db.lists[K_INDI].items[0];

    // Then
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, i1));
}

/* Vérifie que le filtre matche un caractère UTF-8 de 3 octets (euro) et de 4 octets (emoji). */
static void nav_filter_matches_three_and_four_byte_utf8(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME €uro/TRYSTAN/\n"
                "0 @I2@ INDI\n1 NAME Zoe/ALPHA/\n1 NOTE 😀emoji\n",
                &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When : filtre sur le caractère de 3 octets dans le nom
    nav.filter_panel = 1;
    strncpy(nav.filter[0].tag, "NAME", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "uro", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav.filter_count = 1;
    nav_filter_apply(&nav);

    // Trouve les deux individus par leur xref (indépendant de l'ordre de la liste).
    const Node *euro = NULL, *zoe = NULL;
    for (int i = 0; i < db.lists[K_INDI].count; i++) {
        const Node *it = db.lists[K_INDI].items[i];
        if (strcmp(it->xref, "@I1@") == 0)
            euro = it;
        else if (strcmp(it->xref, "@I2@") == 0)
            zoe = it;
    }

    // Then : l'individu au nom €uro matche le filtre TRYSTAN, l'autre non
    TEST_ASSERT_NOT_NULL(euro);
    TEST_ASSERT_NOT_NULL(zoe);
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, euro));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, zoe));

    // When : filtre sur la note contenant l'emoji de 4 octets (sur l'autre individu)
    strncpy(nav.filter[0].tag, "NOTE", sizeof(nav.filter[0].tag) - 1);
    nav.filter[0].tag[sizeof(nav.filter[0].tag) - 1] = '\0';
    strncpy(nav.filter[0].value, "emoji", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';
    nav_filter_apply(&nav);

    // Then : l'individu avec l'emoji matche, l'autre non
    TEST_ASSERT_TRUE(nav_filter_matches(&nav, &db, zoe));
    TEST_ASSERT_FALSE(nav_filter_matches(&nav, &db, euro));
}

/* Vérifie que le filtre reste appliqué après fermeture du panneau (ESC), pour pouvoir naviguer
   dans le résultat filtré. */
static void nav_filter_stays_applied_after_closing_panel(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "hello");

    // When : filtre appliqué (I1 et I2 matchent NOTE "hello"), puis panneau fermé
    TEST_ASSERT_EQUAL_INT(2, nav_count(&nav, &db));
    nav_filter_close(&nav);

    // Then : le filtre reste actif, le compteur est toujours réduit
    TEST_ASSERT_EQUAL_INT(2, nav_count(&nav, &db));
}

/* Vérifie que rouvrir le panneau de filtre conserve les valeurs et l'état appliqué. */
static void nav_filter_toggle_preserves_state_on_reopen(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "hello");
    TEST_ASSERT_EQUAL_INT(1, nav.filter_applied);

    // When : fermer puis rouvrir le panneau de filtre
    nav_filter_close(&nav);
    nav_filter_toggle(&nav, &db);

    // Then : les valeurs du filtre et l'état appliqué sont conservés
    TEST_ASSERT_EQUAL_INT(1, nav.filter_panel);
    TEST_ASSERT_EQUAL_INT(1, nav.filter_applied);
    TEST_ASSERT_EQUAL_INT(1, nav.filter_count);
    TEST_ASSERT_EQUAL_STRING("NOTE", nav.filter[0].tag);
    TEST_ASSERT_EQUAL_STRING("hello", nav.filter[0].value);
    TEST_ASSERT_EQUAL_INT(2, nav_count(&nav, &db));
}

/* Vérifie que le filtre réduit le compteur et nav_nth aux éléments correspondants. */
static void nav_count_and_nth_respect_the_filter(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "hello");

    // When
    const Node *r0 = nav_nth(&nav, &db, 0);
    const Node *r1 = nav_nth(&nav, &db, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav_count(&nav, &db));
    TEST_ASSERT_EQUAL_STRING("@I1@", r0->xref);
    TEST_ASSERT_EQUAL_STRING("@I2@", r1->xref);
}

/* Vérifie que nav_nth hors limites retourne NULL avec un filtre. */
static void nav_nth_returns_null_out_of_bounds_with_filter(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE_FILTER, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    set_filter_note(&nav, "hello");

    // When
    const Node *r2 = nav_nth(&nav, &db, 2);

    // Then
    TEST_ASSERT_NULL(r2);
}

/* Vérifie que nav_filter_input ajoute un caractère au tag et supprime le dernier avec backspace. */
static void nav_filter_input_appends_and_backspaces(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_count = 1;
    nav.filter_field_sel = 0;
    nav.filter_edit_value = 0;

    // When
    nav_filter_input(&nav, 'h');
    nav_filter_input(&nav, 'i');
    nav_filter_input(&nav, 8); /* backspace */

    // Then
    TEST_ASSERT_EQUAL_STRING("h", nav.filter[0].tag);
    TEST_ASSERT_EQUAL_INT(0, nav.filter[0].value[0]);
}

/* Vérifie que nav_filter_input accepte les octets UTF-8 (>= 0x80) dans la valeur. */
static void nav_filter_input_accepts_utf8_bytes_in_value(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_count = 1;
    nav.filter_field_sel = 0;
    nav_filter_toggle_edit(&nav);

    // When : 'J', 'o', 's' puis 'é' (UTF-8 : 0xC3 0xA9)
    nav_filter_input(&nav, 'J');
    nav_filter_input(&nav, 'o');
    nav_filter_input(&nav, 's');
    nav_filter_input(&nav, 0xC3);
    nav_filter_input(&nav, 0xA9);

    // Then
    TEST_ASSERT_EQUAL_STRING("Jos\xC3\xA9", nav.filter[0].value);
}

/* Vérifie que nav_filter_input avec backspace supprime les octets de continuation
   pour retirer le dernier caractère UTF-8 complet. */
static void nav_filter_input_backspace_removes_utf8_character(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_count = 1;
    nav.filter_field_sel = 0;
    nav_filter_toggle_edit(&nav);

    // When : "José" puis un backspace pour supprimer 'é' (2 octets UTF-8)
    nav_filter_input(&nav, 'J');
    nav_filter_input(&nav, 'o');
    nav_filter_input(&nav, 's');
    nav_filter_input(&nav, 0xC3);
    nav_filter_input(&nav, 0xA9);
    nav_filter_input(&nav, 8); /* backspace : supprime 0xA9 puis 0xC3 */

    // Then
    TEST_ASSERT_EQUAL_STRING("Jos", nav.filter[0].value);
}

/* Vérifie que nav_filter_input ignore les touches spéciales (> 255) et ne corrompt pas
   le champ édité (régression). */
static void nav_filter_input_ignores_special_keys(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_count = 1;
    nav.filter_field_sel = 0;
    nav_filter_toggle_edit(&nav);
    nav_filter_input(&nav, 'a');

    // When
    nav_filter_input(&nav, 410); /* KEY_RESIZE typique */

    // Then
    TEST_ASSERT_EQUAL_STRING("a", nav.filter[0].value);
}

/* Vérifie que nav_filter_input édite la valeur quand filter_edit_value est actif. */
static void nav_filter_input_edits_value_when_selected(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_count = 1;
    nav.filter_field_sel = 0;
    nav_filter_toggle_edit(&nav);

    // When
    nav_filter_input(&nav, 'M');

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.filter[0].tag[0]);
    TEST_ASSERT_EQUAL_STRING("M", nav.filter[0].value);
}

/* Vérifie que nav_set_kind ferme le panneau de filtre quand la vue change. */
static void nav_set_kind_closes_the_filter_panel(void) {
    // Given
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.filter_panel = 1;
    nav.filter_count = 1;
    nav.filter[0].tag[0] = '\0';
    nav.filter[0].value[0] = '\0';
    strncpy(nav.filter[0].value, "x", sizeof(nav.filter[0].value) - 1);
    nav.filter[0].value[sizeof(nav.filter[0].value) - 1] = '\0';

    // When
    nav_set_kind(&nav, K_FAM);

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.filter_panel);
}

/* Vérifie que nav_pedigree retourne NULL en cas d'échec d'allocation. */
static void nav_pedigree_returns_null_on_allocation_failure(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    nav_reset_handler();
    gedview_set_alloc_handler(nav_test_alloc_fail_handler);
    gedview_alloc_set_fail_next(1);

    // When
    Pedigree *p = nav_pedigree(&nav, &db);

    // Then
    TEST_ASSERT_NULL(p);

    nav_reset_handler();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_init_starts_on_the_individuals_list_at_the_top);
    RUN_TEST(nav_count_is_the_size_of_the_displayed_list);
    RUN_TEST(nav_current_returns_the_selected_record);
    RUN_TEST(nav_current_returns_null_when_the_list_is_empty);
    RUN_TEST(nav_current_clamps_a_selection_beyond_the_end_of_the_list);
    RUN_TEST(nav_toggle_focus_alternates_between_list_and_detail);
    RUN_TEST(nav_record_uses_the_selection_for_the_current_kind);
    RUN_TEST(nav_record_uses_the_saved_selection_for_an_inactive_kind);
    RUN_TEST(nav_record_returns_null_for_an_empty_list);
    RUN_TEST(nav_record_clamps_an_out_of_range_selection);
    RUN_TEST(nav_restore_record_selects_the_record_in_the_current_kind);
    RUN_TEST(nav_restore_record_updates_the_saved_selection_of_an_inactive_kind);
    RUN_TEST(nav_restore_record_returns_zero_for_an_unknown_xref);
    RUN_TEST(nav_restore_record_returns_zero_for_an_xref_of_another_kind);
    RUN_TEST(nav_restore_view_switches_the_list_without_history);
    RUN_TEST(nav_restore_view_closes_the_tree_and_the_child_menu);
    RUN_TEST(nav_filter_matches_case_insensitive_substring);
    RUN_TEST(nav_filter_matches_does_not_false_positive_on_last_char);
    RUN_TEST(nav_filter_matches_at_any_depth);
    RUN_TEST(nav_filter_matches_spouse_by_name);
    RUN_TEST(nav_filter_matches_spouse_reverse);
    RUN_TEST(nav_filter_matches_accent_insensitive);
    RUN_TEST(nav_filter_matches_case_and_accent_insensitive);
    RUN_TEST(nav_filter_matches_three_and_four_byte_utf8);
    RUN_TEST(nav_filter_stays_applied_after_closing_panel);
    RUN_TEST(nav_filter_toggle_preserves_state_on_reopen);
    RUN_TEST(nav_count_and_nth_respect_the_filter);
    RUN_TEST(nav_nth_returns_null_out_of_bounds_with_filter);
    RUN_TEST(nav_filter_input_appends_and_backspaces);
    RUN_TEST(nav_filter_input_edits_value_when_selected);
    RUN_TEST(nav_filter_input_accepts_utf8_bytes_in_value);
    RUN_TEST(nav_filter_input_backspace_removes_utf8_character);
    RUN_TEST(nav_filter_input_ignores_special_keys);
    RUN_TEST(nav_set_kind_closes_the_filter_panel);
    RUN_TEST(nav_pedigree_returns_null_on_allocation_failure);
    return UNITY_END();
}
