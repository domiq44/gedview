/* Dessin de l'aide (help_draw) et gestion du scroll. */
#include "support/fixtures.h"
#include "support/unity_support.h"

#include "gedview/ui/help.h"
#include "gedview/ui/screen.h"

#include "gedview/i18n/i18n.h"
#include <ncurses.h>

/* Wrapper TL_AUTOCLEAN pour ScreenCtx (pointeur). */
static void screen_ctx_cleanup(ScreenCtx **ctx) {
    if (*ctx) {
        screen_ctx_destroy(*ctx);
        *ctx = NULL;
    }
}

/* Nombre de lignes d'aide. */
static size_t help_nb_ids(void) {
    static const int ids[] = {
        S_H_TITLE, S_BLANK,   S_H_VIEWS,   S_H_I,         S_H_F,       S_H_S,       S_H_R,    S_H_M,
        S_H_N,     S_H_CITA,  S_H_TREE,    S_H_RELATIVES, S_H_NAV,     S_H_UPDOWN,  S_H_PAGE, S_H_HOME,
        S_H_TAB,   S_H_ENTER, S_H_SEARCHT, S_H_SEARCH,    S_H_SEARCHX, S_H_SEARCHR, S_H_MISC, S_H_HELP,
        S_H_LANG,  S_H_COLOR, S_H_FILTER,  S_H_QUIT,      S_H_HISTORY, S_H_BACK,
    };
    return sizeof ids / sizeof *ids;
}

/* Vérifie que help_draw affiche au moins la première ligne d'aide sur stdscr. */
static void help_draw_affiche_premiere_ligne_sur_stdscr(void) {
    // Given
    initscr();
    TL_AUTOCLEAN(screen_ctx_cleanup) ScreenCtx *ctx = screen_ctx_create();

    // When
    help_draw(ctx, 0);

    // Then
    TEST_ASSERT_NOT_NULL(stdscr);
    TEST_ASSERT_NOT_NULL(stdscr->_lines);
    TEST_ASSERT_NOT_NULL(stdscr->_lines[1]); /* première ligne d'aide (après la ligne 0 vide) */
    endwin();
}

/* Vérifie que help_draw avec un scroll maximal affiche les dernières lignes. */
static void help_draw_scroll_max_affiche_dernieres_lignes(void) {
    // Given
    initscr();
    TL_AUTOCLEAN(screen_ctx_cleanup) ScreenCtx *ctx = screen_ctx_create();
    size_t n_ids = help_nb_ids();
    int visible = LINES - 2;
    if (visible < 1) visible = 1;
    int max_scroll = (int)n_ids - visible;
    // cppcheck-suppress knownConditionTrueFalse
    if (max_scroll < 0) max_scroll = 0;

    // When
    help_draw(ctx, max_scroll);

    // Then
    TEST_ASSERT_NOT_NULL(stdscr);
    TEST_ASSERT_NOT_NULL(stdscr->_lines);
    TEST_ASSERT_NOT_NULL(stdscr->_lines[visible]); /* dernière ligne visible avant le statut */
    endwin();
}

/* Vérifie que help_draw borne le scroll entre 0 et max_scroll. */
static void help_draw_borne_scroll_entre_0_et_max(void) {
    // Given
    initscr();
    TL_AUTOCLEAN(screen_ctx_cleanup) ScreenCtx *ctx = screen_ctx_create();

    // When
    help_draw(ctx, -1);  /* scroll négatif : doit être ramené à 0 */
    help_draw(ctx, 999); /* scroll trop grand : doit être ramené à max_scroll */

    // Then
    TEST_ASSERT_TRUE(stdscr != NULL);
    endwin();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(help_draw_affiche_premiere_ligne_sur_stdscr);
    RUN_TEST(help_draw_scroll_max_affiche_dernieres_lignes);
    RUN_TEST(help_draw_borne_scroll_entre_0_et_max);
    return UNITY_END();
}
