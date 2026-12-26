/* Tests unitaires de la recherche dans la liste active (nav_search). */
#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/nav.h"

#include <locale.h>
#include <string.h>

/* Individus triés : Alice (I1), Bob (I2), Carol (I3). Une famille F1, une source S1. */
static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n"
                          "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n"
                          "0 @F1@ FAM\n1 HUSB @I2@\n1 WIFE @I1@\n"
                          "0 @S1@ SOUR\n1 TITL Registre\n";

static const char *REPO_TREE = "0 @I1@ INDI\n1 NAME Amy/ALPHA/\n1 SOUR @S1@\n"
                               "0 @I2@ INDI\n1 NAME Zoe/ZULU/\n1 SOUR @S2@\n"
                               "0 @S1@ SOUR\n1 TITL Alpha source\n1 REPO @R1@\n"
                               "0 @S2@ SOUR\n1 TITL Beta source\n1 REPO @R2@\n"
                               "0 @R1@ REPO\n1 NAME Archives Nord\n0 @R2@ REPO\n1 NAME Mairie\n";

/* Individus dont les notes filtrent I2 et I3 mais pas I1. */
static const char *FILTERED_TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 NOTE alpha\n"
                                   "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n1 NOTE hello\n"
                                   "0 @I3@ INDI\n1 NAME Carol/CHARLIE/\n1 NOTE hello world\n";

/* Applique le filtre NOTE=value sur la liste courante. */
static void apply_note_filter(Nav *nav, const char *value) {
    nav->filter_panel = 1;
    strncpy(nav->filter[0].tag, "NOTE", sizeof nav->filter[0].tag - 1);
    nav->filter[0].tag[sizeof nav->filter[0].tag - 1] = '\0';
    strncpy(nav->filter[0].value, value, sizeof nav->filter[0].value - 1);
    nav->filter[0].value[sizeof nav->filter[0].value - 1] = '\0';
    nav->filter_count = 1;
    nav_filter_apply(nav);
}

/* --- nav_search --- */

/* Vérifie que la recherche sélectionne le prochain libellé contenant le texte demandé. */
static void nav_search_selects_the_next_item_whose_label_contains_the_text(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "brav");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'une recherche dans la vue Individus trouve aussi le XREF d'un individu. */
static void nav_search_matches_an_individual_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "@I3@");

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@I3@", nav_current(&nav, &db)->xref);
}

/* Vérifie qu'une recherche dans la vue Citation trouve le XREF de la source citée. */
static void nav_search_matches_a_citation_source_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Amy/ALPHA/\n1 SOUR @X1@\n"
                "0 @I2@ INDI\n1 NAME Zoe/ZULU/\n1 SOUR @Y2@\n"
                "0 @X1@ SOUR\n1 TITL Alpha source\n0 @Y2@ SOUR\n1 TITL Zulu source\n",
                &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_CITA);

    // When
    nav_search(&nav, &db, "@Y2@");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@Y2@", nav_current(&nav, &db)->value);
}

/* Vérifie que la vue Source trouve une source par le XREF de son dépôt. */
static void nav_search_finds_a_source_by_its_repository_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(REPO_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);

    // When
    nav_search(&nav, &db, "@R2@");

    // Then
    TEST_ASSERT_EQUAL_STRING("@S2@", nav_current(&nav, &db)->xref);
}

/* Vérifie que la vue Source trouve une source par le nom de son dépôt. */
static void nav_search_finds_a_source_by_its_repository_name(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(REPO_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);

    // When
    nav_search(&nav, &db, "mairie");

    // Then
    TEST_ASSERT_EQUAL_STRING("@S2@", nav_current(&nav, &db)->xref);
}

/* Vérifie que la vue Citation trouve une citation par le nom du dépôt de la source citée. */
static void nav_search_finds_a_citation_by_the_repository_name_of_its_source(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(REPO_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_CITA);

    // When
    nav_search(&nav, &db, "mairie");

    // Then
    TEST_ASSERT_EQUAL_STRING("@S2@", nav_current(&nav, &db)->value);
}

/* Vérifie que la vue Citation trouve une citation par le XREF du dépôt de la source citée. */
static void nav_search_finds_a_citation_by_the_repository_xref_of_its_source(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(REPO_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_CITA);

    // When
    nav_search(&nav, &db, "@R2@");

    // Then
    TEST_ASSERT_EQUAL_STRING("@S2@", nav_current(&nav, &db)->value);
}

/* Vérifie que la vue Individus ignore les dépôts : seule la vue Source ou Citation les cherche. */
static void nav_search_does_not_use_repositories_in_the_individual_view(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(REPO_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "mairie");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie que la recherche ne distingue pas les majuscules des minuscules. */
static void nav_search_ignores_case(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "CHARLIE");

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
}

/* Vérifie que la recherche ignore la casse des caractères accentués en UTF-8. */
static void nav_search_ignores_case_for_utf8_text(void) {
    // Given
    TEST_ASSERT_NOT_NULL(setlocale(LC_CTYPE, "C.UTF-8"));
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Émile/LAMBERT/\n0 @I2@ INDI\n1 NAME Zoe/ALPHA/\n", &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "émile");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'un terme de recherche plus long que l'ancienne limite de 128 octets est accepté. */
static void nav_search_accepts_a_term_longer_than_the_previous_128_byte_limit(void) {
    // Given : un terme de 200 octets, bien au-delà de l'ancienne borne de 128.
    char long_term[NAV_SEARCH_LEN];
    memset(long_term, 'a', sizeof long_term - 1);
    long_term[sizeof long_term - 1] = 0;
    char gedcom[1024];
    snprintf(gedcom, sizeof gedcom, "0 @I1@ INDI\n1 NAME %s/SURNAME/\n0 @I2@ INDI\n1 NAME Bob/BRAVO/\n",
             long_term);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(gedcom, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1; /* commence sur Bob pour forcer le wrap-around vers Alice */

    // When
    nav_search(&nav, &db, long_term);

    // Then : le terme long a été stocké intégralement (pas de troncation à 128 octets)
    // et la sélection est inchangée car aucun nom ne contient ce terme.
    TEST_ASSERT_EQUAL_STRING(long_term, nav.search);
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie que la recherche trouve un enregistrement dont le libellé contient des caractères UTF-8
   de 3/4 octets (€ et emoji), via le chemin mbsrtowcs. */
static void nav_search_finds_record_with_three_and_four_byte_utf8(void) {
    // Given
    TEST_ASSERT_NOT_NULL(setlocale(LC_CTYPE, "C.UTF-8"));
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME €uro😀/TRYSTAN/\n0 @I2@ INDI\n1 NAME Zoe/ALPHA/\n", &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // Trouve les deux individus par leur xref (indépendant de l'ordre de la liste)
    const Node *euro = NULL, *zoe = NULL;
    int zoe_idx = -1;
    for (int i = 0; i < db.lists[K_INDI].count; i++) {
        const Node *it = db.lists[K_INDI].items[i];
        if (strcmp(it->xref, "@I1@") == 0) {
            euro = it;
        } else if (strcmp(it->xref, "@I2@") == 0) {
            zoe = it;
            zoe_idx = i;
        }
    }
    TEST_ASSERT_NOT_NULL(euro);
    TEST_ASSERT_NOT_NULL(zoe);

    // When : place la sélection sur Zoe (pas la cible) puis cherche le nom de l'autre individu
    nav.sel = zoe_idx;
    nav_search(&nav, &db, "€uro");

    // Then : la sélection passe à l'individu €uro (@I1@)
    TEST_ASSERT_EQUAL_STRING("@I1@", nav_current(&nav, &db)->xref);
}

/* Vérifie que la recherche reprend au début après avoir atteint la fin de la liste. */
static void nav_search_wraps_around_to_the_beginning_of_the_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 2;

    // When
    nav_search(&nav, &db, "alice");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie que la recherche commence après l'élément actuellement sélectionné. */
static void nav_search_starts_after_the_current_selection(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 0;

    // When
    nav_search(&nav, &db, "a"); /* Alice (courant), Bob BRAVO, Carol CHARLIE contiennent tous un "a" */

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie que le terme mémorisé avance au résultat suivant puis reboucle sans nouvelle saisie. */
static void nav_search_next_advances_and_wraps_with_the_saved_term(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);

    // When
    nav_search(&nav, &db, "a");
    int first_match = nav.sel;
    nav_search_next(&nav, &db);
    int second_match = nav.sel;
    nav_search_next(&nav, &db);
    int third_match = nav.sel;

    // Then
    TEST_ASSERT_EQUAL_INT(1, first_match);
    TEST_ASSERT_EQUAL_INT(2, second_match);
    TEST_ASSERT_EQUAL_INT(0, third_match);
}

/* Vérifie qu'une recherche sans résultat laisse la sélection inchangée. */
static void nav_search_keeps_the_selection_when_nothing_matches(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_search(&nav, &db, "zzz");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie qu'une chaîne de recherche vide ne change pas la sélection. */
static void nav_search_ignores_an_empty_text(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.sel = 1;

    // When
    nav_search(&nav, &db, "");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
}

/* Vérifie que rechercher dans une liste vide ne modifie pas la navigation. */
static void nav_search_on_an_empty_list_does_nothing(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_NOTE);

    // When
    nav_search(&nav, &db, "x");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie que la recherche porte sur les libellés du type actuellement affiché. */
static void nav_search_searches_the_labels_of_the_displayed_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);

    // When
    nav_search(&nav, &db, "regis");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
}

/* Vérifie qu'un résultat de recherche remet la position du détail à zéro. */
static void nav_search_resets_the_detail_position_on_a_match(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav.det_sel = 3;
    nav.det_top = 2;

    // When
    nav_search(&nav, &db, "carol");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.det_sel);
    TEST_ASSERT_EQUAL_INT(0, nav.det_top);
}

/* Vérifie qu'une recherche dans une liste filtrée ignore les enregistrements exclus. */
static void nav_search_uses_filtered_indices(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(FILTERED_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    apply_note_filter(&nav, "hello");

    // Then : le filtre garde Bob (I2) et Carol (I3), Alice (I1) est exclue
    TEST_ASSERT_EQUAL_INT(2, nav_count(&nav, &db));
    TEST_ASSERT_EQUAL_STRING("@I2@", nav_current(&nav, &db)->xref);

    // When : chercher "carol" sélectionne le deuxième élément filtré
    nav_search(&nav, &db, "carol");

    // Then : le résultat est dans la liste filtrée, pas Alice qui est exclue
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@I3@", nav_current(&nav, &db)->xref);
}

/* Vérifie qu'une recherche dans une liste filtrée boucle entre les éléments filtrés. */
static void nav_search_wraps_within_filtered_list(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(FILTERED_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    apply_note_filter(&nav, "hello");
    nav.sel = 1;

    // Then : Carol (I3) est sélectionné
    TEST_ASSERT_EQUAL_STRING("@I3@", nav_current(&nav, &db)->xref);

    // When : chercher "brav" revient à Bob (I2) en bouclant
    nav_search(&nav, &db, "brav");

    // Then
    TEST_ASSERT_EQUAL_INT(0, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@I2@", nav_current(&nav, &db)->xref);
}

/* Vérifie qu'une recherche sans résultat dans une liste filtrée conserve la sélection. */
static void nav_search_keeps_the_selection_when_nothing_matches_with_filter(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(FILTERED_TREE, &db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    apply_note_filter(&nav, "hello");
    nav.sel = 1;

    // When
    nav_search(&nav, &db, "zzz");

    // Then
    TEST_ASSERT_EQUAL_INT(1, nav.sel);
    TEST_ASSERT_EQUAL_STRING("@I3@", nav_current(&nav, &db)->xref);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_search_selects_the_next_item_whose_label_contains_the_text);
    RUN_TEST(nav_search_matches_an_individual_xref);
    RUN_TEST(nav_search_matches_a_citation_source_xref);
    RUN_TEST(nav_search_finds_a_source_by_its_repository_xref);
    RUN_TEST(nav_search_finds_a_source_by_its_repository_name);
    RUN_TEST(nav_search_finds_a_citation_by_the_repository_name_of_its_source);
    RUN_TEST(nav_search_finds_a_citation_by_the_repository_xref_of_its_source);
    RUN_TEST(nav_search_does_not_use_repositories_in_the_individual_view);
    RUN_TEST(nav_search_ignores_case);
    RUN_TEST(nav_search_ignores_case_for_utf8_text);
    RUN_TEST(nav_search_accepts_a_term_longer_than_the_previous_128_byte_limit);
    RUN_TEST(nav_search_finds_record_with_three_and_four_byte_utf8);
    RUN_TEST(nav_search_wraps_around_to_the_beginning_of_the_list);
    RUN_TEST(nav_search_starts_after_the_current_selection);
    RUN_TEST(nav_search_next_advances_and_wraps_with_the_saved_term);
    RUN_TEST(nav_search_keeps_the_selection_when_nothing_matches);
    RUN_TEST(nav_search_ignores_an_empty_text);
    RUN_TEST(nav_search_on_an_empty_list_does_nothing);
    RUN_TEST(nav_search_searches_the_labels_of_the_displayed_kind);
    RUN_TEST(nav_search_resets_the_detail_position_on_a_match);
    RUN_TEST(nav_search_uses_filtered_indices);
    RUN_TEST(nav_search_wraps_within_filtered_list);
    RUN_TEST(nav_search_keeps_the_selection_when_nothing_matches_with_filter);
    return UNITY_END();
}
