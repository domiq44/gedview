/* Gère l'état ncurses, les fenêtres et orchestre le dessin des panneaux. */
#define _XOPEN_SOURCE_EXTENDED 1
#include "gedview/ui/screen.h"

#include "gedview/ui/treeview.h"

#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gedview/i18n/i18n.h"

#include "gedview/core/alloc.h"
#include "gedview/core/utf8_console.h"

/* Configure les paires de couleurs disponibles et active le mode couleur si possible. */
static void init_colors(ScreenCtx *ctx) {
    ctx->colors_available = 0;
    ctx->colors_enabled = 0;
    if (!has_colors() || start_color() == ERR || COLORS < 8 || COLOR_PAIRS <= SCREEN_PAIR_SELECTED) return;
    short background = use_default_colors() == OK ? -1 : COLOR_BLACK;
    if (init_pair(SCREEN_PAIR_FRAME, COLOR_CYAN, background) == ERR ||
        init_pair(SCREEN_PAIR_TITLE, COLOR_GREEN, background) == ERR ||
        init_pair(SCREEN_PAIR_LINK, COLOR_YELLOW, background) == ERR ||
        init_pair(SCREEN_PAIR_STATUS, COLOR_WHITE, COLOR_BLUE) == ERR ||
        init_pair(SCREEN_PAIR_SELECTED, COLOR_BLACK, COLOR_CYAN) == ERR)
        return;
    ctx->colors_available = 1;
    ctx->colors_enabled = 1;
}

/* Crée et initialise un contexte d'affichage. */
ScreenCtx *screen_ctx_create(void) {
    ScreenCtx *ctx = gedview_calloc(1, sizeof(ScreenCtx));
    if (!ctx) return NULL;
    ctx->invalid = 1;
    ctx->page_rows = 0;
    return ctx;
}

/* Détruit un contexte d'affichage et libère ses fenêtres. */
void screen_ctx_destroy(ScreenCtx *ctx) {
    if (!ctx) return;
    if (ctx->list_win) delwin(ctx->list_win);
    if (ctx->detail_win) delwin(ctx->detail_win);
    if (ctx->filter_win) delwin(ctx->filter_win);
    if (ctx->tree_win) delwin(ctx->tree_win);
    if (ctx->cit_win) delwin(ctx->cit_win);
    gedview_free(ctx);
}

/* Initialise ncurses et active les options de terminal nécessaires à l'application. */
void screen_open(ScreenCtx *ctx) {
    initscr();
    init_colors(ctx);
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    mousemask(BUTTON1_PRESSED, NULL);
    mouseinterval(0);
    ctx->page_rows = LINES > 4 ? LINES - 3 : 1;
}

/* Détruit les fenêtres auxiliaires et remet leurs pointeurs à NULL. */
static void delete_windows(ScreenCtx *ctx) {
    if (ctx->list_win) delwin(ctx->list_win);
    if (ctx->detail_win) delwin(ctx->detail_win);
    if (ctx->filter_win) delwin(ctx->filter_win);
    if (ctx->tree_win) delwin(ctx->tree_win);
    if (ctx->cit_win) delwin(ctx->cit_win);
    ctx->list_win = ctx->detail_win = ctx->filter_win = ctx->tree_win = ctx->cit_win = NULL;
}

/* Libère les fenêtres puis restaure le terminal à son état normal. */
void screen_close(ScreenCtx *ctx) {
    delete_windows(ctx);
    endwin();
}

/* Retourne l'état courant du mode couleur. */
int screen_colors_enabled(const ScreenCtx *ctx) { return ctx->colors_enabled; }

/* Inverse le mode couleur uniquement si l'initialisation a réussi. */
void screen_toggle_colors(ScreenCtx *ctx) {
    if (ctx->colors_available) ctx->colors_enabled = !ctx->colors_enabled;
}

/* Signale que les fenêtres doivent être recréées au prochain dessin. */
void screen_invalidate(ScreenCtx *ctx) { ctx->invalid = 1; }

/* Lit une touche avec temporisation pour permettre le rafraîchissement périodique de l'horloge. */
int screen_getkey(ScreenCtx *ctx) {
    timeout(1000); /* réveil chaque seconde pour rafraîchir l'horloge ; getch renvoie alors ERR */
    int c = getch();
    timeout(-1);
    if (c == KEY_RESIZE) screen_invalidate(ctx);
    return c;
}

/* Calcule le nombre de lignes utiles d'un panneau pour le déplacement par page. */
int screen_page_size(const ScreenCtx *ctx) {
    if (ctx && ctx->page_rows > 0) return ctx->page_rows;
    return LINES > 4 ? LINES - 3 : 1;
}

/* Recrée les fenêtres pour la taille courante ou affiche le message de terminal trop petit.
   Quand split est vrai et kind == K_SRC, le panneau droit est scindé en détail (haut) et citations (bas).
   Quand filter est vrai et kind == K_INDI, l'écran se décompose en 3 colonnes : liste, détail, filtre. */
static int layout(ScreenCtx *ctx, int split, int filter) {
    delete_windows(ctx);
    if (LINES < 4 || COLS < 9) {
        erase();
        if (ctx->colors_enabled) attron(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        if (LINES > 0 && COLS > 0) {
            wmove(stdscr, 0, 0);
            screen_wadd_utf8(stdscr, T(S_SMALLSCREEN), COLS);
        }
        if (ctx->colors_enabled) attroff(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        refresh();
        ctx->invalid = 1;
        return 0;
    }
    clear();
    ctx->list_win = newwin(LINES - 1, COLS / 3, 0, 0);
    int right_w = COLS - (COLS / 3);
    int right_x = COLS / 3;
    if (filter && right_w >= 6) {
        /* 3 colonnes : liste | détail | filtre */
        int mid_x = COLS / 3;
        int filter_x = 2 * (COLS / 3);
        int filter_w = COLS - filter_x;
        ctx->detail_win = newwin(LINES - 1, mid_x, 0, mid_x);
        ctx->filter_win = newwin(LINES - 1, filter_w, 0, filter_x);
    } else if (split && LINES - 1 >= 6) {
        int half = (LINES - 1) / 2;
        ctx->detail_win = newwin(half, right_w, 0, right_x);
        ctx->cit_win = newwin(LINES - 1 - half, right_w, half, right_x);
    } else {
        ctx->detail_win = newwin(LINES - 1, right_w, 0, right_x);
    }
    ctx->tree_win = newwin(LINES - 1, COLS, 0, 0);
    if (!ctx->list_win || !ctx->detail_win || !ctx->tree_win || (split && !filter && !ctx->cit_win) ||
        (filter && !ctx->filter_win)) {
        delete_windows(ctx);
        erase();
        if (ctx->colors_enabled) attron(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        wmove(stdscr, 0, 0);
        screen_wadd_utf8(stdscr, T(S_SMALLSCREEN), COLS);
        if (ctx->colors_enabled) attroff(COLOR_PAIR(SCREEN_PAIR_STATUS) | A_BOLD);
        refresh();
        ctx->invalid = 1;
        return 0;
    }
    ctx->invalid = 0;
    ctx->page_rows = LINES > 4 ? LINES - 3 : 1;
    return 1;
}

/* Ajuste cit_top pour garder la citation sélectionnée visible dans cit_win
   (le rows de nav_scroll est celui de la liste/détail, plus grand que cit_win). */
static void adjust_cit_top(ScreenCtx *ctx, const Database *db, Nav *nav) {
    if (ctx->cit_win) {
        int h, w;
        getmaxyx(ctx->cit_win, h, w);
        (void)w;
        int count = nav_cit_count(nav, db);
        if (count > 0) {
            int cit_rows = h - 2;
            if (nav->cit_top < 0) nav->cit_top = 0;
            if (nav->cit_sel < nav->cit_top) nav->cit_top = nav->cit_sel;
            if (nav->cit_sel >= nav->cit_top + cit_rows) nav->cit_top = nav->cit_sel - cit_rows + 1;
            if (nav->cit_top < 0) nav->cit_top = 0;
            int max_top = count > cit_rows ? count - cit_rows : 0;
            if (nav->cit_top > max_top) nav->cit_top = max_top;
        }
    }
}

/* Met à jour les panneaux et compose leurs fenêtres avec ncurses. */
void screen_draw(ScreenCtx *ctx, const Database *db, Nav *nav, const Detail *d, const char *gedcom_path) {
    int split = nav->kind == K_SRC && !nav->tree;
    int filter = nav->filter_panel &&
                 (nav->kind == K_INDI || nav->kind == K_FAM || nav->kind == K_SRC || nav->kind == K_REPO ||
                  nav->kind == K_OBJ || nav->kind == K_NOTE || nav->kind == K_CITA);
    if (ctx->filter_panel != filter) {
        ctx->filter_panel = filter;
        ctx->invalid = 1;
    }
    if (ctx->invalid && !layout(ctx, split, filter)) return;

    adjust_cit_top(ctx, db, nav);

    draw_status(ctx, nav->tree, nav, gedcom_path);
    wnoutrefresh(stdscr); /* avant les fenêtres : après clear(), il les effacerait */
    if (nav->tree) {
        werase(ctx->tree_win);
        treeview_draw(ctx, ctx->tree_win, db, nav);
        wnoutrefresh(ctx->tree_win);
        if (nav->menu) treeview_draw_menu(ctx, COLS, LINES, db, nav);
        doupdate();
        return;
    }
    werase(ctx->list_win);
    werase(ctx->detail_win);
    draw_list(ctx, db, nav);
    draw_detail(ctx, nav, d, gedcom_path);
    wnoutrefresh(ctx->list_win);
    wnoutrefresh(ctx->detail_win);
    if (filter) {
        werase(ctx->filter_win);
        draw_filter(ctx, nav);
        wnoutrefresh(ctx->filter_win);
    } else if (split) {
        werase(ctx->cit_win);
        draw_citations(ctx, db, nav);
        wnoutrefresh(ctx->cit_win);
    }
    doupdate();
}

/* Dessine une bordure double (simulée par box() + attribut gras pour portabilité). */
void screen_draw_double_border(WINDOW *win) {
    int h, w;
    getmaxyx(win, h, w);
    /* Bordure simple avec attribut gras pour indiquer le focus. */
    wattron(win, A_BOLD);
    box(win, 0, 0);
    wattroff(win, A_BOLD);
}

/* Écrit une chaîne UTF-8 à la position (y, x), convertie vers la code page
 * de la console sous Windows pour un affichage correct des accents. */
void screen_add_utf8_str(WINDOW *win, int y, int x, const char *utf8) {
    if (!utf8) return;
    char buf[512];
    int n = gedview_utf8_to_console(utf8, buf, sizeof buf);
    if (n < 0) return;
    mvwaddnstr(win, y, x, buf, n);
}

/* Formate et écrit du texte UTF-8 à (y, x), converti vers la code page
 * de la console sous Windows. Équivalent de mvwprintw avec conversion UTF-8. */
void screen_print_utf8(WINDOW *win, int y, int x, const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    screen_add_utf8_str(win, y, x, buf);
}

/* Écrit au plus n caractères d'une chaîne UTF-8 à la position courante du curseur,
 * convertie vers la code page console sous Windows. Équivalent de waddnstr. */
void screen_wadd_utf8(WINDOW *win, const char *utf8, int n) {
    if (!utf8 || n <= 0) return;
    char tmp[1024];
    if (n > 1023) n = 1023;
    memcpy(tmp, utf8, (size_t)n);
    tmp[n] = 0;
    char buf[1024];
    int converted = gedview_utf8_to_console(tmp, buf, sizeof buf);
    if (converted < 0) return;
    waddnstr(win, buf, converted);
}
