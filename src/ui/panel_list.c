/* Dessin de la liste active (panneau gauche). */
#include "gedview/ui/screen.h"

#include <stdio.h>

#include "gedview/core/records.h"
#include "gedview/i18n/i18n.h"
#include "gedview/view/kindview.h"
#include "gedview/view/label.h"

/* Dessine la liste active, sa sélection et son titre dans le panneau gauche. */
void draw_list(const ScreenCtx *ctx, const Database *db, const Nav *nav) {
    int h, w;
    getmaxyx(ctx->list_win, h, w);
    if (nav->focus_detail == 0 && !nav->filter_panel) {
        screen_draw_double_border(ctx->list_win);
    } else {
        if (ctx->colors_enabled) wattron(ctx->list_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
        box(ctx->list_win, 0, 0);
        if (ctx->colors_enabled) wattroff(ctx->list_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    }
    int total = nav_count(nav, db);
    int sel = total > 0 ? nav->sel + 1 : 0;
    if (ctx->colors_enabled) wattron(ctx->list_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
    screen_print_utf8(ctx->list_win, 0, 2, T(kind_title_id(nav->kind)), sel, total);
    if (nav->filter_applied && (nav->kind == K_INDI || nav->kind == K_FAM)) {
        int cy, cx;
        getyx(ctx->list_win, cy, cx);
        screen_add_utf8_str(ctx->list_win, cy, cx, T(S_LIST_FILTERED));
    }
    /* Indicateur de page : page courante / nombre de pages. */
    int rows = h - 2;
    if (rows > 0 && total > rows) {
        int page = (nav->sel / rows) + 1;
        int pages = (total + rows - 1) / rows;
        char pagebuf[32];
        snprintf(pagebuf, sizeof pagebuf, " p.%d/%d", page, pages);
        waddstr(ctx->list_win, pagebuf);
    }
    if (nav->focus_detail == 0 && !nav->filter_panel) {
        int cy, cx;
        getyx(ctx->list_win, cy, cx);
        screen_add_utf8_str(ctx->list_win, cy, cx, " »");
    }
    if (ctx->colors_enabled) wattroff(ctx->list_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);

    int count = nav_count(nav, db);
    for (int i = 0; i < rows && nav->top + i < count; i++) {
        char name[256];
        const Node *rec = nav_nth(nav, db, nav->top + i);
        if (!rec) break;
        display_label(db, nav->kind, rec, name, sizeof name);
        int selected = nav->top + i == nav->sel;
        if (selected) {
            if (ctx->colors_enabled)
                wattron(ctx->list_win,
                        COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD | (nav->focus_detail ? A_UNDERLINE : 0));
            else
                wattron(ctx->list_win, nav->focus_detail ? A_UNDERLINE : A_REVERSE);
        }
        mvwhline(ctx->list_win, i + 1, 1, ' ', w - 2);
        screen_add_utf8_str(ctx->list_win, i + 1, 1, name);
        if (selected) wattrset(ctx->list_win, A_NORMAL);
    }
}
