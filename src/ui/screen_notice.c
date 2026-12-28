/* Message modal bloquant centré sur l'écran. */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>

#include "gedview/i18n/i18n.h"

/* Ouvre ncurses puis affiche le modal des lignes GEDCOM ignorées, s'il y en a.
   L'ouverture précède toujours le modal : ncurses doit être actif avant refresh/getch. */
void screen_open_notice(ScreenCtx *ctx, size_t ignored_lines) {
    screen_open(ctx);
    if (ignored_lines == 0) return;
    char count[32], message[256];
    snprintf(count, sizeof count, "%zu", ignored_lines);
    snprintf(message, sizeof message, T(S_PARSE_WARNINGS), count);
    screen_notice(ctx, message);
}

/* Affiche un message modal et recommence son placement après un redimensionnement. */
void screen_notice(ScreenCtx *ctx, const char *message) {
    for (;;) {
        erase();
        if (message && LINES > 0 && COLS > 0) {
            size_t len = strlen(message);
            int x = len < (size_t)COLS ? (COLS - (int)len) / 2 : 0;
            wmove(stdscr, LINES / 2, x);
            screen_wadd_utf8(stdscr, message, (int)len);
        }
        refresh();
        if (getch() != KEY_RESIZE) break;
    }
    screen_invalidate(ctx);
}
