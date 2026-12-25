/* Invite de recherche en bas du terminal. */
#include "gedview/ui/screen.h"

#include <string.h>

#include "gedview/i18n/i18n.h"

/* Saisit au plus sz-1 octets dans buf ; retourne 1 sur Entrée, 0 sur annulation ou arguments invalides. */
int screen_prompt(const ScreenCtx *ctx, char *buf, size_t sz) {
    if (!buf || !sz || LINES < 2) return 0;
    size_t len = 0;
    buf[0] = 0;
    for (;;) {
        if (ctx->colors_enabled) attron(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        move(LINES - 1, 0);
        clrtoeol();
        printw(T(S_SEARCH), buf);
        if (ctx->colors_enabled) attroff(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        refresh();
        int c = getch();
        if (c == 27) return 0;
        if (c == '\n' || c == KEY_ENTER) return 1;
        if ((c == KEY_BACKSPACE || c == 127 || c == 8) && len) {
            len--;
            while (len && ((unsigned char)buf[len] & 0xC0) == 0x80)
                len--;
            buf[len] = 0;
        } else if (c >= 32 && c < 256 && len + 1 < sz) {
            buf[len++] = (char)c;
            buf[len] = 0;
        }
    }
}
