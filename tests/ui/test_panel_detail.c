/* Tests unitaires du dessin du panneau de détail (panel_detail.c) via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"

static const char *TREE = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SEX F\n"
                          "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n";

static void init_test(ScreenCtx *ctx) {
    lang_init("en");
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
    start_color();
    init_pair(SCREEN_PAIR_FRAME, COLOR_CYAN, -1);
    init_pair(SCREEN_PAIR_TITLE, COLOR_GREEN, -1);
    init_pair(SCREEN_PAIR_LINK, COLOR_YELLOW, -1);
    init_pair(SCREEN_PAIR_STATUS, COLOR_WHITE, COLOR_BLUE);
    init_pair(SCREEN_PAIR_SELECTED, COLOR_BLACK, COLOR_CYAN);
    ctx->colors_enabled = 1;
}

static void finish_test(ScreenCtx *ctx) {
    endwin();
    ncurses_stub_reset();
    (void)ctx;
}

static void build_db(Database *db) { fx_database(TREE, db); }

static void build_nav(Nav *nav) {
    nav_init(nav);
    nav->kind = K_INDI;
    nav->sel = 0;
    nav->det_sel = 0;
    nav->det_top = 0;
    nav->focus_detail = 0;
}

static Detail *build_detail(Detail *d, const Database *db, Kind kind, const Node *rec) {
    detail_build(d, db, kind, rec);
    return d;
}

/* Vérifie que draw_detail affiche le titre du panneau de détail. */
static void draw_detail_shows_title(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Details") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche la version du programme. */
static void draw_detail_shows_app_version(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "gedview") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche les lignes de détail d'un individu. */
static void draw_detail_shows_individual_lines(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    int found_name = 0;
    for (int y = 1; y < 10; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && (strstr(line, "NAME") != NULL || strstr(line, "Alice") != NULL)) {
            found_name = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_name);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail avec un detail vide n'affiche que le titre. */
static void draw_detail_on_empty_detail_shows_title_only(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Nav nav;
    build_nav(&nav);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    d.count = 0;
    Database db TL_AUTOCLEAN(db_destroy);
    build_db(&db);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    const char *line = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE(strstr(line, "Details") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que draw_detail affiche un lien XREF valide vers un enregistrement existant. */
static void draw_detail_shows_valid_xref_link(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    const char *TREE2 = "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 FAMS @F1@\n"
                        "0 @F1@ FAM\n1 HUSB @I1@\n1 WIFE @I2@\n"
                        "0 @I2@ INDI\n1 NAME Bob/BRAVO/\n";
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(TREE2, &db);
    Nav nav;
    build_nav(&nav);
    const Node *rec = db.lists[K_INDI].items[0];
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    build_detail(&d, &db, K_INDI, rec);
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then : le XREF @F1@ apparait dans une ligne de détail (lien vers la famille)
    int found_link = 0;
    for (int y = 1; y < d.count && y < 15; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (line && strstr(line, "@F1@") != NULL) {
            found_link = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found_link);

    delwin(win);
    finish_test(&ctx);
}

static const char *CITATION_TREE =
    "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 SOUR @S1@\n2 PAGE 418\n2 QUAY 1\n2 NOTE Note inline\n"
    "0 @S1@ SOUR\n1 TITL Source record\n";

static const char *MULTILINE_TREE =
    "0 @I1@ INDI\n1 NAME Alice/ALPHA/\n1 ADDR 1 rue\n2 CONT Impasse HOUPER\n2 CONT "
    "Bringuezac\n1 PHON 02 69 69 69 69\n";

/* Configure nav pour afficher la première citation de S1 en vue GEDCOM. */
static void build_citation_nav(Nav *nav) {
    nav_init(nav);
    nav->kind = K_SRC;
    nav->sel = 0;
    nav->focus_detail = 2;
    nav->cit_sel = 0;
    nav->detail_gedcom = 1;
}

/* Vérifie que la vue GEDCOM en vue Sources affiche l'entité Source (0 @S..@ SOUR) et non
   la citation inline, même quand le focus est sur le panel Citations. */
static void draw_detail_gedcom_shows_source_record_not_inline_citation(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CITATION_TREE, &db);
    Nav nav;
    build_citation_nav(&nav);
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then : l'entité Source s'affiche, la citation inline (PAGE 418) n'est pas dans le GEDCOM
    int found_source = 0, found_page = 0;
    for (int y = 1; y < 22; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (!line) continue;
        if (strstr(line, "Source record") != NULL) found_source = 1;
        if (strstr(line, "PAGE 418") != NULL) found_page = 1;
    }
    TEST_ASSERT_TRUE(found_source);
    TEST_ASSERT_FALSE(found_page);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que la vue GEDCOM d'un individu affiche son enregistrement et sa citation imbriquée. */
static void draw_detail_gedcom_shows_record_with_nested_citation(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CITATION_TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.sel = 0;
    nav.focus_detail = 0;
    nav.detail_gedcom = 1;
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    int found_name = 0, found_citation = 0, found_page = 0, found_source = 0;
    for (int y = 1; y < 22; y++) {
        const char *line = ncurses_stub_window_line(win, y);
        if (!line) continue;
        if (strstr(line, "NAME Alice/ALPHA/") != NULL) found_name = 1;
        if (strstr(line, "SOUR @S1@") != NULL) found_citation = 1;
        if (strstr(line, "PAGE 418") != NULL) found_page = 1;
        if (strstr(line, "Source record") != NULL) found_source = 1;
    }
    TEST_ASSERT_TRUE(found_name);
    TEST_ASSERT_TRUE(found_citation);
    TEST_ASSERT_TRUE(found_page);
    TEST_ASSERT_FALSE(found_source);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que les lignes de CONT s'affichent sur des lignes séparées sans écraser les suivantes. */
static void draw_detail_gedcom_shows_cont_lines_on_separate_rows(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(MULTILINE_TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.sel = 0;
    nav.focus_detail = 0;
    nav.detail_gedcom = 1;
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    const char *addr = ncurses_stub_window_line(win, 3);
    const char *cont1 = ncurses_stub_window_line(win, 4);
    const char *cont2 = ncurses_stub_window_line(win, 5);
    const char *next = ncurses_stub_window_line(win, 6);
    TEST_ASSERT_NOT_NULL(addr);
    TEST_ASSERT_NOT_NULL(cont1);
    TEST_ASSERT_NOT_NULL(cont2);
    TEST_ASSERT_NOT_NULL(next);
    TEST_ASSERT_TRUE(strstr(addr, "1 ADDR 1 rue") != NULL);
    TEST_ASSERT_TRUE(strstr(addr, "Impasse") == NULL);
    TEST_ASSERT_TRUE(strstr(cont1, "Impasse HOUPER") != NULL);
    TEST_ASSERT_TRUE(strstr(cont1, "Bringuezac") == NULL);
    TEST_ASSERT_TRUE(strstr(cont2, "Bringuezac") != NULL);
    TEST_ASSERT_TRUE(strstr(next, "PHON") != NULL);

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie que le panneau GEDCOM applique l'indentation courante aux niveaux > 0. */
static void draw_detail_gedcom_uses_current_indent(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database(CITATION_TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.kind = K_INDI;
    nav.sel = 0;
    nav.focus_detail = 0;
    nav.detail_gedcom = 1;
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When : indent = 2, le niveau 1 est décalé de 2 colonnes
    nav.gedcom_indent = 2;
    draw_detail(&ctx, &nav, &d, &db);

    // Then : "NAME Alice/ALPHA/" est de niveau 1, colonne 1 + 1*2 = 3 pour le niveau
    const char *line = ncurses_stub_window_line(win, 2);
    const char *name = line ? strstr(line, "1 NAME Alice/ALPHA/") : NULL;
    TEST_ASSERT_NOT_NULL(name);
    TEST_ASSERT_EQUAL_INT(3, (int)(name - line));

    // When : indent = 0, le niveau 1 revient à la colonne 1
    nav.gedcom_indent = 0;
    werase(win);
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    line = ncurses_stub_window_line(win, 2);
    name = line ? strstr(line, "1 NAME Alice/ALPHA/") : NULL;
    TEST_ASSERT_NOT_NULL(name);
    TEST_ASSERT_EQUAL_INT(1, (int)(name - line));

    delwin(win);
    finish_test(&ctx);
}

/* Vérifie qu'une vue GEDCOM sans enregistrement affiche seulement le titre. */
static void draw_detail_gedcom_without_record_shows_title_only(void) {
    // Given
    ScreenCtx ctx = {0};
    init_test(&ctx);
    Database db TL_AUTOCLEAN(db_destroy);
    fx_database("0 @I1@ INDI\n1 NAME Alice/ALPHA/\n", &db);
    Nav nav;
    nav_init(&nav);
    nav.kind = K_SRC;
    nav.sel = 0;
    nav.focus_detail = 2;
    nav.cit_sel = 0;
    nav.detail_gedcom = 1;
    Detail d TL_AUTOCLEAN(detail_destroy) = {0};
    WINDOW *win = newwin(24, 80, 0, 0);
    ctx.detail_win = win;

    // When
    draw_detail(&ctx, &nav, &d, &db);

    // Then
    const char *title = ncurses_stub_window_line(win, 0);
    TEST_ASSERT_NOT_NULL(title);
    TEST_ASSERT_TRUE(strstr(title, "GEDCOM") != NULL);
    const char *first = ncurses_stub_window_line(win, 1);
    TEST_ASSERT_TRUE(first == NULL || first[0] == '\0');

    delwin(win);
    finish_test(&ctx);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(draw_detail_shows_title);
    RUN_TEST(draw_detail_shows_app_version);
    RUN_TEST(draw_detail_shows_individual_lines);
    RUN_TEST(draw_detail_on_empty_detail_shows_title_only);
    RUN_TEST(draw_detail_shows_valid_xref_link);
    RUN_TEST(draw_detail_gedcom_shows_source_record_not_inline_citation);
    RUN_TEST(draw_detail_gedcom_shows_record_with_nested_citation);
    RUN_TEST(draw_detail_gedcom_shows_cont_lines_on_separate_rows);
    RUN_TEST(draw_detail_gedcom_uses_current_indent);
    RUN_TEST(draw_detail_gedcom_without_record_shows_title_only);
    return UNITY_END();
}
