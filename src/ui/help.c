/* Affiche les messages d'aide du catalogue dans une vue ncurses temporaire. */
#define _XOPEN_SOURCE_EXTENDED 1
#include "gedview/ui/help.h"

#include <ncurses.h>

#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"

/* Indique quelles clés d'aide doivent recevoir le style de titre. */
static int is_heading(int id) {
    return id == S_H_VIEWS || id == S_H_NAV || id == S_H_SEARCHT || id == S_H_MISC;
}

/* Nombre de clés d'aide définies. */
static const int help_ids[] = {
    S_H_TITLE, S_BLANK,   S_H_VIEWS,   S_H_I,         S_H_F,       S_H_S,       S_H_R,    S_H_M,
    S_H_N,     S_H_CITA,  S_H_TREE,    S_H_RELATIVES, S_H_NAV,     S_H_UPDOWN,  S_H_PAGE, S_H_HOME,
    S_H_TAB,   S_H_ENTER, S_H_SEARCHT, S_H_SEARCH,    S_H_SEARCHX, S_H_SEARCHR, S_H_MISC, S_H_HELP,
    S_H_LANG,  S_H_COLOR, S_H_REDRAW,  S_H_FILTER,    S_H_QUIT,    S_H_HISTORY, S_H_BACK,
};

/* Nombre total de lignes d'aide à afficher. */
static size_t help_nb_lines(void) { return sizeof help_ids / sizeof *help_ids; }

/* Dessine l'aide avec un décalage vertical `scroll` (pour le scroll). */
void help_draw(ScreenCtx *ctx, int scroll) {
    (void)ctx;
    size_t n = help_nb_lines();
    int visible = LINES - 2; /* réserve la dernière ligne pour le statut */
    if (visible < 1) visible = 1;
    int max_scroll = (int)n - visible;
    if (max_scroll < 0) max_scroll = 0; // cppcheck-suppress knownConditionTrueFalse
    if (scroll < 0) scroll = 0;
    if (scroll > max_scroll) scroll = max_scroll;

    erase();
    for (int i = 0; i < visible && i + scroll < (int)n; i++) {
        int styled = i + scroll == 0 || is_heading(help_ids[i + scroll]);
        if (styled) attron(A_BOLD | (screen_colors_enabled(ctx) ? COLOR_PAIR(SCREEN_PAIR_TITLE) : 0));
        mvaddnstr(i + 1, 1, T(help_ids[i + scroll]), COLS - 2);
        if (styled) attroff(A_BOLD | (screen_colors_enabled(ctx) ? COLOR_PAIR(SCREEN_PAIR_TITLE) : 0));
    }
    mvprintw(LINES - 1, 1, "Terminal: %d cols x %d rows  Aide: %d/%d", COLS, LINES, scroll + 1, (int)n);
    refresh();
}

/* Dessine la page d'aide, gère le scroll et attend une touche. */
void help_show(ScreenCtx *ctx) {
    int scroll = 0;
    int ch;
    do {
        help_draw(ctx, scroll);
        ch = getch();
        if (ch == KEY_UP && scroll > 0)
            scroll--;
        else if (ch == KEY_DOWN && scroll < (int)help_nb_lines() - (LINES - 2))
            scroll++;
    } while (ch == KEY_UP || ch == KEY_DOWN || ch == KEY_RESIZE);
    screen_invalidate(ctx);
}
