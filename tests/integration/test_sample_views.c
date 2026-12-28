/* Tests d'intégration : parcours bout en bout sur gedcom-test.ged pour les vues Source, Dépôt, Média, Note.
 */
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"
#include "gedview/core/records.h"

#define SAMPLE "gedcom-test.ged"

static Node *load_sample(Database *db) {
    if (access(SAMPLE, F_OK) != 0) tl_fail(__FILE__, __LINE__, "%s introuvable", SAMPLE);
    Node *root = gedcom_parse(SAMPLE);
    if (!root) tl_fail(__FILE__, __LINE__, "impossible de lire %s", SAMPLE);
    fx_track_root(root);
    if (db_build(db, root) != DB_BUILD_OK) tl_fail(__FILE__, __LINE__, "XREF dupliqué dans %s", SAMPLE);
    return root;
}

static int has_link(const Detail *d, const char *xref) {
    for (int i = 0; i < d->count; i++)
        if (!strcmp(d->lines[i].link, xref)) return 1;
    return 0;
}

static int has_external_link(const Detail *d, LineLinkKind kind, const char *target) {
    for (int i = 0; i < d->count; i++)
        if (d->lines[i].link_kind == kind && !strcmp(d->lines[i].link, target)) return 1;
    return 0;
}

/* Vérifie qu'un détail de source contient un lien vers son dépôt. */
static void a_source_detail_links_to_its_repository(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const Node *source = db_find(&db, "@S1@");

    // When
    detail_build(&d, &db, K_SRC, source);

    // Then
    TEST_ASSERT_TRUE(has_link(&d, "@R1@"));
    detail_destroy(&d);
}

/* Vérifie qu'une source a des citations dans la base. */
static void a_source_has_citations_in_the_database(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    const Node *source = db_find(&db, "@S2@");

    // When
    int count = source_citation_count(&db, source->xref);

    // Then
    TEST_ASSERT_TRUE(count > 0);
}

/* Vérifie qu'un détail de dépôt s'affiche sans erreur. */
static void a_repository_detail_renders_without_crash(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const Node *repo = db_find(&db, "@R1@");

    // When
    detail_build(&d, &db, K_REPO, repo);

    // Then
    TEST_ASSERT_TRUE(d.count >= 2);
    detail_destroy(&d);
}

/* Vérifie qu'un détail de note expose ses liens externes et sa source. */
static void a_note_detail_links_to_its_source_and_external_urls(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const Node *note = db_find(&db, "@N1@");

    // When
    detail_build(&d, &db, K_NOTE, note);

    // Then
    TEST_ASSERT_TRUE(has_external_link(&d, LINE_LINK_URL, "https://example.com/gedview-note"));
    TEST_ASSERT_TRUE(has_external_link(&d, LINE_LINK_URL, "http://example.org/gedview-note.png"));
    TEST_ASSERT_TRUE(has_link(&d, "@S2@"));
    detail_destroy(&d);
}

/* Vérifie qu'un détail de média expose ses fichiers comme liens média. */
static void a_media_detail_exposes_its_files_as_media_links(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    const Node *media = db_find(&db, "@M1@");

    // When
    detail_build(&d, &db, K_OBJ, media);

    // Then
    TEST_ASSERT_TRUE(has_external_link(&d, LINE_LINK_MEDIA, "media/portrait-famille.svg"));
    TEST_ASSERT_TRUE(has_external_link(&d, LINE_LINK_MEDIA, "media/acte-naissance.pdf"));
    detail_destroy(&d);
}

/* Vérifie le suivi d'un lien de source vers son dépôt puis le retour. */
static void browsing_from_a_source_to_its_repository_and_back_works_end_to_end(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_SRC);
    const Node *source = db_find(&db, "@S1@");
    nav_restore_record(&nav, &db, K_SRC, source->xref);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    detail_build(&d, &db, K_SRC, nav_current(&nav, &db));
    const Node *repo = db_find(&db, "@R1@");
    int link_line = -1;
    for (int i = 0; i < d.count; i++) {
        if (d.lines[i].link_kind == LINE_LINK_RECORD && d.lines[i].link[0] &&
            db_find(&db, d.lines[i].link) == repo) {
            link_line = i;
            break;
        }
    }
    TEST_ASSERT_TRUE(link_line >= 0);

    // When
    nav.focus_detail = 1;
    nav.det_sel = link_line;
    nav_activate(&nav, &db, &d);
    int kind_after_follow = nav.kind;
    const Node *selected_repo = nav_current(&nav, &db);
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_REPO, kind_after_follow);
    TEST_ASSERT_TRUE(selected_repo == repo);
    TEST_ASSERT_EQUAL_INT(K_SRC, nav.kind);
    TEST_ASSERT_TRUE(nav_current(&nav, &db) == source);
    detail_destroy(&d);
    nav_destroy(&nav);
}

/* Vérifie le suivi d'un lien de note vers sa source puis le retour. */
static void browsing_from_a_note_to_its_source_and_back_works_end_to_end(void) {
    // Given
    Database db TL_AUTOCLEAN(db_destroy);
    load_sample(&db);
    Nav nav TL_AUTOCLEAN(nav_destroy);
    nav_init(&nav);
    nav_set_kind(&nav, K_NOTE);
    const Node *note = db_find(&db, "@N1@");
    nav_restore_record(&nav, &db, K_NOTE, note->xref);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    detail_build(&d, &db, K_NOTE, nav_current(&nav, &db));
    const Node *source = db_find(&db, "@S2@");
    int link_line = -1;
    for (int i = 0; i < d.count; i++) {
        if (d.lines[i].link_kind == LINE_LINK_RECORD && d.lines[i].link[0] &&
            db_find(&db, d.lines[i].link) == source) {
            link_line = i;
            break;
        }
    }
    TEST_ASSERT_TRUE(link_line >= 0);

    // When
    nav.focus_detail = 1;
    nav.det_sel = link_line;
    nav_activate(&nav, &db, &d);
    int kind_after_follow = nav.kind;
    const Node *selected_source = nav_current(&nav, &db);
    nav_back(&nav);

    // Then
    TEST_ASSERT_EQUAL_INT(K_SRC, kind_after_follow);
    TEST_ASSERT_TRUE(selected_source == source);
    TEST_ASSERT_EQUAL_INT(K_NOTE, nav.kind);
    TEST_ASSERT_TRUE(nav_current(&nav, &db) == note);
    detail_destroy(&d);
    nav_destroy(&nav);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(a_source_detail_links_to_its_repository);
    RUN_TEST(a_source_has_citations_in_the_database);
    RUN_TEST(a_repository_detail_renders_without_crash);
    RUN_TEST(a_note_detail_links_to_its_source_and_external_urls);
    RUN_TEST(a_media_detail_exposes_its_files_as_media_links);
    RUN_TEST(browsing_from_a_source_to_its_repository_and_back_works_end_to_end);
    RUN_TEST(browsing_from_a_note_to_its_source_and_back_works_end_to_end);
    return UNITY_END();
}
