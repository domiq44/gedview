/* Barre de statut : aide rapide, heure, chemin du fichier GEDCOM. */
#include "gedview/ui/screen.h"

#include "gedview/ui/platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "gedview/i18n/i18n.h"
#include "gedview/view/nav.h"

/* Largeur minimale du terminal pour afficher les secondes dans l'horloge. */
enum { CLOCK_SECONDS_MIN_COLS = 100 };

/* Remplace le préfixe $HOME par ~ pour préserver la confidentialité du chemin. */
static void abbreviate_home(const char *path, char *out, size_t out_sz) {
    const char *home = GEDVIEW_GET_HOME();
    size_t home_len = home ? strlen(home) : 0;
    if (home_len > 0 && !strncmp(path, home, home_len) &&
        (path[home_len] == '/' || path[home_len] == '\\' || path[home_len] == '\0')) {
        snprintf(out, out_sz, "~%s", path + home_len);
    } else {
        snprintf(out, out_sz, "%s", path);
    }
}

/* Dessine l'aide rapide, l'heure et le chemin du fichier GEDCOM dans la barre inférieure. */
void draw_status(const ScreenCtx *ctx, int tree, const Nav *nav, const char *gedcom_path) {
    char clock[32] = "";
    time_t now = time(NULL);
    const struct tm *tm = localtime(&now);
    const char *format = COLS >= CLOCK_SECONDS_MIN_COLS ? " %Y-%m-%d %H:%M:%S " : " %Y-%m-%d %H:%M ";
    if (tm && !strftime(clock, sizeof clock, format, tm)) clock[0] = 0;
    int clock_len = (int)strlen(clock);
    if (clock_len >= COLS) clock_len = 0;

    if (ctx->colors_enabled) attron(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
    mvhline(LINES - 1, 0, ' ', COLS);

    /* Texte d'aide rapide : contextuel selon l'état (arbre, panneau de filtre, filtre actif). */
    int status_id;
    if (tree) {
        status_id = S_STATUS_TREE;
    } else if (nav && nav->filter_applied) {
        status_id = S_STATUS_FILTER;
    } else {
        status_id = S_STATUS;
    }
    const char *status = T(status_id);
    int status_len = (int)strlen(status);
    int x = status_len < COLS - clock_len ? status_len : COLS - clock_len;
    wmove(stdscr, LINES - 1, 0);
    screen_wadd_utf8(stdscr, status, x);

    /* Chemin du fichier GEDCOM (home raccourci en ~), séparé par " | ". */
    if (gedcom_path && *gedcom_path && x < COLS - clock_len) {
        char abbr[256];
        abbreviate_home(gedcom_path, abbr, sizeof abbr);
        int sep = 3; /* " | " */
        int avail = COLS - clock_len - x - sep;
        if (avail > 1) {
            wmove(stdscr, LINES - 1, x);
            screen_wadd_utf8(stdscr, " | ", 3);
            x += sep;
            int path_avail = COLS - clock_len - x;
            if (path_avail > 0) {
                wmove(stdscr, LINES - 1, x);
                screen_wadd_utf8(stdscr, abbr, path_avail);
            }
        }
    }

    if (clock_len) screen_add_utf8_str(stdscr, LINES - 1, COLS - clock_len, clock);
    if (ctx->colors_enabled) attroff(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
}
