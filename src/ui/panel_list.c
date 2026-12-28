/* Dessin de la liste active (panneau gauche). */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/alloc.h"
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

    /* Largeur disponible pour le titre : largeur fenêtre, moins bordures et marge gauche. */
    int avail = w - 4;
    if (avail < 1) avail = 1;
    char title[256];
    snprintf(title, sizeof title, T(kind_title_id(nav->kind)), sel, total);
    char clipped[256];
    int cols = 0;
    const char *p = title;
    size_t used = 0;
    while (*p && cols < avail) {
        unsigned char b0 = (unsigned char)*p;
        int len = 1, cp = b0;
        if (b0 < 0x80 || (b0 & 0xC0) == 0x80) {
            /* len = 1; cp = b0; */
        } else if ((b0 & 0xE0) == 0xC0) {
            len = 2;
            cp = ((b0 & 0x1F) << 6) | ((unsigned char)p[1] & 0x3F);
        } else if ((b0 & 0xF0) == 0xE0) {
            len = 3;
            cp = ((b0 & 0x0F) << 12) | (((unsigned char)p[1] & 0x3F) << 6) | ((unsigned char)p[2] & 0x3F);
        } else if ((b0 & 0xF8) == 0xF0) {
            len = 4;
            cp = ((b0 & 0x07) << 18) | (((unsigned char)p[1] & 0x3F) << 12) |
                 (((unsigned char)p[2] & 0x3F) << 6) | ((unsigned char)p[3] & 0x3F);
        }
        int cw = (cp < 0x20 || cp == 0x7F) ? 1 : (cp < 0x1100 ? 1 : 2);
        if (cols + cw > avail) break;
        if (used + (size_t)len >= sizeof clipped) break;
        memcpy(clipped + used, p, (size_t)len);
        used += (size_t)len;
        cols += cw;
        p += len;
    }
    clipped[used] = '\0';
    screen_add_utf8_str(ctx->list_win, 0, 2, clipped);
    if (nav->filter_applied && (nav->kind == K_INDI || nav->kind == K_FAM)) {
        int cy, cx;
        getyx(ctx->list_win, cy, cx);
        if (cx + (int)strlen(T(S_LIST_FILTERED)) <= w - 2)
            screen_add_utf8_str(ctx->list_win, cy, cx, T(S_LIST_FILTERED));
    }
    /* Indicateur de page : page courante / nombre de pages. */
    int rows = h - 2;
    if (rows > 0 && total > rows) {
        int page = (nav->sel / rows) + 1;
        int pages = (total + rows - 1) / rows;
        char pagebuf[32];
        snprintf(pagebuf, sizeof pagebuf, T(S_LIST_PAGE), page, pages);
        int cy, cx;
        getyx(ctx->list_win, cy, cx);
        if (cx + (int)strlen(pagebuf) <= w - 2) screen_add_utf8_str(ctx->list_win, cy, cx, pagebuf);
    }
    if (nav->focus_detail == 0 && !nav->filter_panel) {
        int cy, cx;
        getyx(ctx->list_win, cy, cx);
        if (cx + 2 <= w - 2) screen_add_utf8_str(ctx->list_win, cy, cx, " »");
    }
    if (ctx->colors_enabled) wattroff(ctx->list_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);

    int count = nav_count(nav, db);
    int *raw = NULL;
    if (nav->filter_applied && (nav->kind == K_INDI || nav->kind == K_FAM)) {
        raw = gedview_malloc((size_t)count * sizeof *raw);
        if (raw) nav_filtered_raw_indices(nav, db, raw, count);
    }
    for (int i = 0; i < rows && nav->top + i < count; i++) {
        char name[256];
        const Node *rec;
        if (raw)
            rec = db->lists[nav->kind].items[raw[nav->top + i]];
        else
            rec = nav_nth(nav, db, nav->top + i);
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
        int name_cols = w - 4;
        if (name_cols > 0) {
            char name_clipped[256];
            int ncols = 0;
            const char *np = name;
            size_t nu = 0;
            while (*np && ncols < name_cols) {
                unsigned char b0 = (unsigned char)*np;
                int len = 1, cp = b0;
                if (b0 < 0x80 || (b0 & 0xC0) == 0x80) {
                    /* len = 1; cp = b0; */
                } else if ((b0 & 0xE0) == 0xC0) {
                    len = 2;
                    cp = ((b0 & 0x1F) << 6) | ((unsigned char)np[1] & 0x3F);
                } else if ((b0 & 0xF0) == 0xE0) {
                    len = 3;
                    cp = ((b0 & 0x0F) << 12) | (((unsigned char)np[1] & 0x3F) << 6) |
                         ((unsigned char)np[2] & 0x3F);
                } else if ((b0 & 0xF8) == 0xF0) {
                    len = 4;
                    cp = ((b0 & 0x07) << 18) | (((unsigned char)np[1] & 0x3F) << 12) |
                         (((unsigned char)np[2] & 0x3F) << 6) | ((unsigned char)np[3] & 0x3F);
                }
                int cw = (cp < 0x20 || cp == 0x7F) ? 1 : (cp < 0x1100 ? 1 : 2);
                if (ncols + cw > name_cols) break;
                if (nu + (size_t)len >= sizeof name_clipped) break;
                memcpy(name_clipped + nu, np, (size_t)len);
                nu += (size_t)len;
                ncols += cw;
                np += len;
            }
            name_clipped[nu] = '\0';
            screen_add_utf8_str(ctx->list_win, i + 1, 1, name_clipped);
        }
        if (selected) wattrset(ctx->list_win, A_NORMAL);
    }
    gedview_free(raw);
}
