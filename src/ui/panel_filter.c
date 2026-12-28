/* Dessin du panneau de filtre (titre + champs label/valeur éditables, bouton Filtrer, vue Individus
   uniquement). Une ligne par champ : "label: valeur" avec les deux-points alignés. Le bouton
   "Filtrer" s'affiche en bas ; l'appui sur Entrée applique le filtre. */
#define _XOPEN_SOURCE_EXTENDED 1
#include "gedview/ui/screen.h"

#include <ncurses.h>
#include <string.h>

#include "gedview/i18n/i18n.h"

/* Largeur réservée à la colonne des labels traduits. */
#define FILTER_LABEL_W 14

/* Dessine le panneau de filtre : cadre, titre, une ligne par champ et le bouton Filtrer. */
void draw_filter(const ScreenCtx *ctx, const Nav *nav) {
    int h, w;
    getmaxyx(ctx->filter_win, h, w);
    screen_draw_double_border(ctx->filter_win);
    if (ctx->colors_enabled) wattron(ctx->filter_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
    screen_print_utf8(ctx->filter_win, 0, 2, "%s", T(S_FILTER));
    {
        int cy, cx;
        getyx(ctx->filter_win, cy, cx);
        screen_add_utf8_str(ctx->filter_win, cy, cx, " »");
    }
    if (ctx->colors_enabled) wattroff(ctx->filter_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);

    int line = 1;
    int label_col = 1;
    int sep_col = label_col + FILTER_LABEL_W;
    int val_col = sep_col + 2;
    int max_w = w - 1;

    for (int i = 0; i < nav->filter_count && line < h - 2; i++, line++) {
        const FilterField *f = &nav->filter[i];
        int selected = (i == nav->filter_field_sel && nav->filter_field_sel < nav->filter_count);
        int editing_value = selected && nav->filter_edit_value;

        const char *label = tag_label(f->tag);
        size_t label_len = strlen(label);
        if (label_len > (size_t)FILTER_LABEL_W) label_len = (size_t)FILTER_LABEL_W;

        /* Ligne entière surlignée quand le champ est sélectionné. */
        if (selected) {
            int line_attrs = ctx->colors_enabled ? COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD : A_REVERSE;
            wattron(ctx->filter_win, line_attrs);
            for (int c = label_col; c < max_w; c++)
                mvwprintw(ctx->filter_win, line, c, "%c", ' ');
            wattroff(ctx->filter_win, line_attrs);
        }

        /* Label traduit, justifié à gauche sur FILTER_LABEL_W colonnes. */
        {
            char label_clipped[FILTER_LABEL_W + 1];
            memcpy(label_clipped, label, label_len);
            label_clipped[label_len] = '\0';
            screen_add_utf8_str(ctx->filter_win, line, label_col, label_clipped);
        }
        for (size_t c = label_len; c < (size_t)FILTER_LABEL_W; c++)
            mvwprintw(ctx->filter_win, line, label_col + (int)c, "%c", ' ');

        /* Deux-points alignés sur une colonne fixe. */
        if (sep_col + 1 < max_w) {
            mvwprintw(ctx->filter_win, line, sep_col, "%c", ':');
            mvwprintw(ctx->filter_win, line, sep_col + 1, "%c", ' ');
        }

        /* Valeur, seulement si non vide. */
        size_t val_len = strlen(f->value);
        int val_max = max_w - val_col;
        if ((int)val_len > val_max) val_len = (size_t)val_max;
        if (val_len > 0) {
            char value_clipped[256];
            memcpy(value_clipped, f->value, val_len);
            value_clipped[val_len] = '\0';
            screen_add_utf8_str(ctx->filter_win, line, val_col, value_clipped);
        }

        /* Curseur de saisie en souligné à la fin de la valeur. */
        if (selected && editing_value) {
            int cur_col = val_col + (int)val_len;
            if (cur_col >= max_w) cur_col = max_w - 1;
            wattron(ctx->filter_win, A_UNDERLINE);
            mvwprintw(ctx->filter_win, line, cur_col, "%c", '_');
            wattroff(ctx->filter_win, A_UNDERLINE);
        }
    }

    /* Bouton "Filtrer" sur la dernière ligne disponible. */
    int btn_line = h - 2;
    if (btn_line <= line) btn_line = line + 1;
    int btn_selected = (nav->filter_field_sel == nav->filter_count);
    int btn_attrs = 0;
    if (btn_selected) {
        if (ctx->colors_enabled)
            btn_attrs = COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD;
        else
            btn_attrs = A_REVERSE;
    }
    wattron(ctx->filter_win, btn_attrs);
    screen_print_utf8(ctx->filter_win, btn_line, label_col, "[%s]", T(S_FILTER_BTN));
    if (btn_selected) {
        int cur_col = label_col + 3 + (int)strlen(T(S_FILTER_BTN));
        if (cur_col >= max_w) cur_col = max_w - 1;
        mvwprintw(ctx->filter_win, btn_line, cur_col, "%c", '_');
    }
    wattroff(ctx->filter_win, btn_attrs);
}
