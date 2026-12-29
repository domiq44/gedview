/* Dessin du panneau de détail (lignes avec styles de sélection et de lien). */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/core/version.h"
#include "gedview/i18n/i18n.h"
#include "gedview/view/gedcom.h"

/* Écrit n octets à la position (y, *x) une chaîne avec couleur/gras, puis avance *x. */
static void gedcom_put_n(const ScreenCtx *ctx, int y, int *x, const char *s, int len, int pair, int bold) {
    if (len <= 0) return;
    if (ctx->colors_enabled && (pair != 0 || bold))
        wattron(ctx->detail_win, COLOR_PAIR(pair) | (bold ? A_BOLD : 0));
    mvwaddnstr(ctx->detail_win, y, *x, s, len);
    if (ctx->colors_enabled && (pair != 0 || bold))
        wattroff(ctx->detail_win, COLOR_PAIR(pair) | (bold ? A_BOLD : 0));
    *x += len;
}

/* Écrit une chaîne à la position (y, *x) avec couleur/gras, puis avance *x. */
static void gedcom_put(const ScreenCtx *ctx, int y, int *x, const char *s, int pair, int bold) {
    gedcom_put_n(ctx, y, x, s, s ? (int)strlen(s) : 0, pair, bold);
}

/* Affiche une ligne d'affichage GEDCOM : niveau, xref optionnel, tag et valeur. */
static void gedcom_draw_line(const ScreenCtx *ctx, const GedcomLine *line, int y, int w) {
    int col = line->col;
    int x;
    if (col < 0) col = 0;
    if (col > w - 3) col = w - 3;
    x = col;
    if (!line->continuation) {
        char level[16];
        snprintf(level, sizeof level, "%d", line->node->level);
        gedcom_put(ctx, y, &x, level, SCREEN_PAIR_FRAME, 1);
        gedcom_put(ctx, y, &x, " ", 0, 0);
        if (line->node->xref && line->node->xref[0]) {
            gedcom_put(ctx, y, &x, line->node->xref, SCREEN_PAIR_LINK, 1);
            gedcom_put(ctx, y, &x, " ", 0, 0);
        }
        gedcom_put(ctx, y, &x, line->node->tag, SCREEN_PAIR_TITLE, 1);
        if (line->value_len > 0) gedcom_put(ctx, y, &x, " ", 0, 0);
    } else {
        x = line->value_col;
    }
    /* Une valeur qui est elle-même un XREF (citation : n SOUR @S..@) doit être jaune,
       comme le xref du nœud (0 @S..@ SOUR). */
    if (line->value_len > 0 && gedcom_is_ref(line->value))
        gedcom_put_n(ctx, y, &x, line->value, line->value_len, SCREEN_PAIR_LINK, 0);
    else
        gedcom_put_n(ctx, y, &x, line->value, line->value_len, 0, 0);
}

/* Dessine les lignes de la section GEDCOM visibles dans la fenêtre. */
static void gedcom_draw_section(const ScreenCtx *ctx, const GedcomSection *section, int top, int rows,
                                int w) {
    for (int i = top; i < top + rows && i < section->count; i++)
        gedcom_draw_line(ctx, &section->lines[i], i - top + 1, w);
}

/* Dessine les lignes du détail en appliquant les styles de sélection et de lien. */
void draw_detail(const ScreenCtx *ctx, const Nav *nav, const Detail *d, const Database *db) {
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
    screen_print_utf8(ctx->detail_win, 0, 2, "%s", nav->detail_gedcom ? T(S_GEDCOM) : T(S_DETAIL));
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
    if (nav->detail_gedcom) {
        GedcomSection section = {0};
        if (gedcom_section_build(&section, nav, db) == 0)
            gedcom_draw_section(ctx, &section, nav->det_top, rows, w);
        gedcom_section_destroy(&section);
        return;
    }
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
