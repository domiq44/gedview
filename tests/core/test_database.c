#include "gedview/core/database.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

/* Vérifie que db_build classe chaque enregistrement de niveau zéro dans sa liste. */
static void db_build_groups_level_zero_records_by_kind(void) {
    // Given
    const char *text = "0 HEAD\n0 @I1@ INDI\n0 @I2@ INDI\n0 @F1@ FAM\n0 @S1@ SOUR\n"
                       "0 @R1@ REPO\n0 @M1@ OBJE\n0 @N1@ NOTE\n0 @N2@ NOTE\n0 TRLR\n";
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    fx_database(text, &db);

    // Then
    TEST_ASSERT_EQUAL_INT(2, db.lists[K_INDI].count);
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_FAM].count);
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_SRC].count);
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_REPO].count);
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_OBJ].count);
    TEST_ASSERT_EQUAL_INT(2, db.lists[K_NOTE].count);
}

/* Vérifie que les listes restent vides quand le fichier ne contient aucun enregistrement. */
static void db_build_produces_empty_lists_when_file_has_no_records(void) {
    // Given
    const char *text = "0 HEAD\n0 TRLR\n";
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    fx_database(text, &db);

    // Then
    for (int k = 0; k < K_COUNT; k++)
        TEST_ASSERT_EQUAL_INT(0, db.lists[k].count);
}

/* Vérifie que seules les citations SOUR imbriquées avec XREF sont comptées dans la vue virtuelle. */
static void db_build_collects_nested_source_citations_but_not_source_records_or_inline_text(void) {
    // Given
    Node *root = fx_parse("0 @I1@ INDI\n1 BIRT\n2 SOUR @X1@\n3 PAGE 10\n1 SOUR Inline source\n"
                          "0 @X1@ SOUR\n1 TITL Register\n");
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    db_build(&db, root);

    // Then
    TEST_ASSERT_EQUAL_INT(1, db.lists[K_CITA].count);
    TEST_ASSERT_TRUE(db.lists[K_CITA].items[0] == root->child->child->child);
}

/* Vérifie que les individus sont triés selon leur libellé Nom, Prénom. */
static void db_build_sorts_individuals_by_display_label(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 NAME Zoe/ADAMS/\n0 @I2@ INDI\n1 NAME Alan/BAKER/\n";
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    fx_database(text, &db);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I1@", db.lists[K_INDI].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@I2@", db.lists[K_INDI].items[1]->xref);
}

/* Vérifie que les familles sont triées selon le libellé de leurs conjoints. */
static void db_build_sorts_families_by_display_label(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 NAME Jean/ZULU/\n0 @I2@ INDI\n1 NAME Alice/ALPHA/\n"
                       "0 @I3@ INDI\n1 NAME Bob/BRAVO/\n"
                       "0 @F2@ FAM\n1 HUSB @I1@\n1 WIFE @I2@\n"
                       "0 @F1@ FAM\n1 HUSB @I3@\n1 WIFE @I2@\n";
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    fx_database(text, &db);

    // Then
    TEST_ASSERT_EQUAL_STRING("@F1@", db.lists[K_FAM].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@F2@", db.lists[K_FAM].items[1]->xref);
}

/* Vérifie que sources, dépôts, médias, notes et citations suivent tous l'ordre de leur libellé. */
static void db_build_sorts_other_views_by_display_label(void) {
    // Given
    const char *text = "0 @I2@ INDI\n1 NAME Zoe/ZULU/\n1 SOUR @S2@\n"
                       "0 @I1@ INDI\n1 NAME Amy/ALPHA/\n1 SOUR @S1@\n"
                       "0 @S2@ SOUR\n1 TITL Zebra Source\n0 @S1@ SOUR\n1 TITL Alpha Source\n"
                       "0 @R2@ REPO\n1 NAME Zebra Repository\n0 @R1@ REPO\n1 NAME Alpha Repository\n"
                       "0 @M2@ OBJE\n1 TITL Zebra Media\n0 @M1@ OBJE\n1 TITL Alpha Media\n"
                       "0 @N2@ NOTE Zebra Note\n0 @N1@ NOTE Alpha Note\n";
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    fx_database(text, &db);

    // Then
    TEST_ASSERT_EQUAL_STRING("@S1@", db.lists[K_SRC].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@R1@", db.lists[K_REPO].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@M1@", db.lists[K_OBJ].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@N1@", db.lists[K_NOTE].items[0]->xref);
    TEST_ASSERT_EQUAL_STRING("@I1@", db.lists[K_CITA].items[0]->parent->xref);
}

/* Vérifie que db_find retrouve un enregistrement connu quel que soit son type. */
static void db_find_returns_the_record_whatever_its_kind(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n0 @S1@ SOUR\n0 @N1@ NOTE\n", &db);

    // When
    const Node *source = db_find(&db, "@S1@");

    // Then
    TEST_ASSERT_NOT_NULL(source);
    TEST_ASSERT_EQUAL_STRING("SOUR", source->tag);
}

/* Vérifie qu'un identifiant absent de l'index XREF retourne NULL. */
static void db_find_returns_null_for_an_unknown_xref(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n", &db);

    // When
    const Node *node = db_find(&db, "@X9@");

    // Then
    TEST_ASSERT_NULL(node);
}

/* Vérifie qu'un XREF de type non pris en charge n'est pas retourné par db_find. */
static void db_find_returns_null_for_an_unsupported_record_type(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @U1@ _CUSTOM\n", &db);

    // When
    const Node *node = db_find(&db, "@U1@");

    // Then
    TEST_ASSERT_NULL(node);
}

/* Vérifie que db_build rejette les XREF dupliqués, même entre types pris en charge. */
static void db_find_does_not_resolve_a_duplicate_xref_ambiguously(void) {
    // Given
    Node *root = fx_parse("0 @X1@ INDI\n0 @X1@ SOUR\n");
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    int built = db_build(&db, root);
    const Node *node = db_find(&db, "@X1@");

    // Then
    TEST_ASSERT_EQUAL_INT(DB_BUILD_DUPLICATE_XREF, built);
    TEST_ASSERT_NULL(node);
}

/* Vérifie qu'un XREF d'enregistrement non pris en charge ne bloque pas la construction ni n'occulte un
   enregistrement supporté. */
static void db_build_ignores_xrefs_of_unsupported_records(void) {
    // Given
    Node *root = fx_parse("0 @X1@ _CUSTOM\n0 @X1@ INDI\n1 NAME Ada/LOVELACE/\n");
    Database db TL_AUTOCLEAN(db_destroy);

    // When
    int built = db_build(&db, root);
    const Node *node = db_find(&db, "@X1@");

    // Then
    TEST_ASSERT_EQUAL_INT(DB_BUILD_OK, built);
    TEST_ASSERT_NOT_NULL(node);
    TEST_ASSERT_EQUAL_STRING("INDI", node->tag);
}

/* Vérifie que db_destroy libère et remet à zéro tous les index de la base. */
static void db_destroy_resets_the_database(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Ada/LOVELACE/\n", &db);

    // When
    db_destroy(&db);

    // Then
    TEST_ASSERT_NULL(db.lists[K_INDI].items);
    TEST_ASSERT_EQUAL_INT(0, db.lists[K_INDI].count);
    TEST_ASSERT_NULL(db.xref_index);
    TEST_ASSERT_EQUAL_INT(0, (int)db.xref_count);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(db_build_groups_level_zero_records_by_kind);
    RUN_TEST(db_build_produces_empty_lists_when_file_has_no_records);
    RUN_TEST(db_build_collects_nested_source_citations_but_not_source_records_or_inline_text);
    RUN_TEST(db_build_sorts_individuals_by_display_label);
    RUN_TEST(db_build_sorts_families_by_display_label);
    RUN_TEST(db_build_sorts_other_views_by_display_label);
    RUN_TEST(db_find_returns_the_record_whatever_its_kind);
    RUN_TEST(db_find_returns_null_for_an_unknown_xref);
    RUN_TEST(db_find_returns_null_for_an_unsupported_record_type);
    RUN_TEST(db_find_does_not_resolve_a_duplicate_xref_ambiguously);
    RUN_TEST(db_destroy_resets_the_database);
    return UNITY_END();
}
