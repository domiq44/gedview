/* Dessin du panneau de détail (lignes avec styles de sélection et de lien). */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/records.h"
#include "gedview/core/version.h"
#include "gedview/i18n/i18n.h"

/* Dessine les lignes du détail en appliquant les styles de sélection et de lien. */
void draw_detail(const ScreenCtx *ctx, const Nav *nav, const Detail *d) {
    int h, w;
    getmaxyx(ctx->detail_win, h, w);
    if (nav->focus_detail == 1) {
        screen_draw_double_border(ctx->detail_win);
    } else {
        if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
        box(ctx->detail_win, 0, 0);
        if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    }
    if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
    screen_print_utf8(ctx->detail_win, 0, 2, "%s", T(S_DETAIL));
    if (nav->focus_detail == 1) {
        int cy, cx;
        getyx(ctx->detail_win, cy, cx);
        screen_add_utf8_str(ctx->detail_win, cy, cx, " »");
    }
    if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);

    char tag[64];
    snprintf(tag, sizeof tag, " gedview %s [%s] ", app_version(), lang_current_code());
    int tag_len = (int)strlen(tag);
    if (w >= tag_len + (int)strlen(T(S_DETAIL)) + 6) {
        if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
        screen_add_utf8_str(ctx->detail_win, 0, w - tag_len - 2, tag);
        if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    }

    int rows = h - 2;
    for (int i = 0; i < rows && nav->det_top + i < d->count; i++) {
        const Line *l = &d->lines[nav->det_top + i];
        int attrs = 0;
        int selected = nav->focus_detail && nav->det_top + i == nav->det_sel;
        int is_link = l->link[0] != 0;
        if (nav->det_top + i == 0) attrs |= A_BOLD;
        if (ctx->colors_enabled) {
            /* Une seule paire par ligne : OR-er deux COLOR_PAIR produit un numéro de paire invalide. */
            if (selected)
                attrs |= COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD;
            else if (is_link)
                attrs |= COLOR_PAIR(SCREEN_PAIR_LINK);
            else if (nav->det_top + i == 0)
                attrs |= COLOR_PAIR(SCREEN_PAIR_TITLE);
        } else if (selected) {
            attrs |= A_REVERSE;
        }
        wattron(ctx->detail_win, attrs);
        if (selected) mvwhline(ctx->detail_win, i + 1, 1, ' ', w - 2);
        wmove(ctx->detail_win, i + 1, 1);
        size_t text_len = strlen(l->text);
        if (text_len > (size_t)(w - 2)) text_len = (size_t)(w - 2);
        if (is_link && l->link_start < text_len && l->link_length) {
            size_t link_len = l->link_length;
            if (link_len > text_len - l->link_start) link_len = text_len - l->link_start;
            screen_wadd_utf8(ctx->detail_win, l->text, (int)l->link_start);
            wattron(ctx->detail_win, A_UNDERLINE);
            screen_wadd_utf8(ctx->detail_win, l->text + l->link_start, (int)link_len);
            wattroff(ctx->detail_win, A_UNDERLINE);
            screen_wadd_utf8(ctx->detail_win, l->text + l->link_start + link_len,
                             (int)(text_len - l->link_start - link_len));
        } else {
            screen_wadd_utf8(ctx->detail_win, l->text, (int)text_len);
        }
        wattrset(ctx->detail_win, A_NORMAL);
    }
}
