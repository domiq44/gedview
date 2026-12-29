/* Dessin du panneau de détail (lignes avec styles de sélection et de lien). */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "gedview/core/records.h"
#include "gedview/core/gedcom.h"
#include "gedview/core/version.h"
#include "gedview/i18n/i18n.h"

/* Parcourt récursivement un nœud GEDCOM et affiche ses lignes indentées. */
static void gedcom_draw_node(const ScreenCtx *ctx, const Nav *nav, const Node *n, int *line, int top,
                             int rows, int w) {
    if (!n) return;
    if (*line >= top && *line < top + rows) {
        int col = n->level * nav->gedcom_indent;
        if (col < 0) col = 0;
        if (col > w - 3) col = w - 3;
        if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
        mvwprintw(ctx->detail_win, (*line - top) + 1, 1 + col, "%d", n->level);
        waddstr(ctx->detail_win, " ");
        if (n->xref && n->xref[0]) { waddstr(ctx->detail_win, n->xref); waddstr(ctx->detail_win, " "); }
        if (n->tag) waddstr(ctx->detail_win, n->tag);
        if (n->value && n->value[0]) { waddstr(ctx->detail_win, " "); waddstr(ctx->detail_win, n->value); }
        if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    }
    (*line)++;
    gedcom_draw_node(ctx, nav, n->child, line, top, rows, w);
    gedcom_draw_node(ctx, nav, n->next, line, top, rows, w);
}

/* Dessine les lignes du détail en appliquant les styles de sélection et de lien. */
void draw_detail(const ScreenCtx *ctx, const Nav *nav, const Detail *d, const char *gedcom_path) {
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
        int line = 0;
        if (gedcom_path && nav->gedcom_record && nav->gedcom_record->xref) {
            FILE *f = fopen(gedcom_path, "r");
            if (f) {
                /* lit tout le fichier */
                fseek(f, 0, SEEK_END);
                long sz = ftell(f);
                fseek(f, 0, SEEK_SET);
                char *buf = malloc(sz + 1);
                if (buf) {
                    fread(buf, 1, sz, f);
                    buf[sz] = 0;
                    /* trouve le début de l'enregistrement */
                    const char *tag = "INDI";
                    switch (nav->kind) {
                    case K_FAM: tag = "FAM"; break;
                    case K_SRC: tag = "SOUR"; break;
                    case K_REPO: tag = "REPO"; break;
                    case K_OBJ: tag = "OBJE"; break;
                    case K_NOTE: tag = "NOTE"; break;
                    default: tag = "INDI"; break;
                    }
                    char needle[128];
                    const char *xr = (nav->gedcom_record->xref && nav->gedcom_record->xref[0]) ? nav->gedcom_record->xref : nav->gedcom_record->value;
                    /* si la valeur est @S..@, l'utiliser */
                    if (xr && xr[0] != '@') xr = nav->gedcom_record->value;
                    snprintf(needle, sizeof needle, "0 %s ", xr);
                    char *p = strstr(buf, needle);
                    if (p) {
                        /* recule au début de ligne */
                        while (p > buf && p[-1] != '\n') p--;
                        char *q = p;
                        /* avance jusqu'au prochain "\n0 " ou fin */
                        while (*q) {
                            if (q > p && q[0] == '\n' && q[1] == '0' && q[2] == ' ') break;
                            q++;
                        }
                        /* affiche ligne par ligne */
                        char *cur = p;
                        while (cur < q) {
                            char *nl = strchr(cur, '\n');
                            size_t len = nl ? (size_t)(nl - cur) : strlen(cur);
                            if (line >= nav->det_top && line < nav->det_top + rows) {
                                int col = 0;
                                /* indentation selon niveau */
                                if (cur[0] >= '0' && cur[0] <= '9') {
                                    int lvl = cur[0] - '0';
                                    col = lvl * nav->gedcom_indent;
                                    if (col > w - 3) col = w - 3;
                                }
                                char tmp[512];
                                if (len >= sizeof tmp) len = sizeof tmp - 1;
                                memcpy(tmp, cur, len);
                                tmp[len] = 0;
                                mvwprintw(ctx->detail_win, (line - nav->det_top) + 1, 1 + col, "%s", "");
                                /* coloration syntaxique simple */
                                char *t = tmp;
                                /* niveau */
                                if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME) | A_BOLD);
                                while (*t && *t != ' ') { char _b[2]={*t++,0}; waddstr(ctx->detail_win,_b); };
                                if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_FRAME) | A_BOLD);
                                if (*t == ' ') { waddstr(ctx->detail_win, " "); t++; }
                                /* xref éventuel */
                                if (*t == '@') {
                                    if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_LINK) | A_BOLD);
                                    while (*t && *t != ' ') { char _b[2]={*t++,0}; waddstr(ctx->detail_win,_b); };
                                    if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_LINK) | A_BOLD);
                                    if (*t == ' ') { waddstr(ctx->detail_win, " "); t++; }
                                }
                                /* tag */
                                if (ctx->colors_enabled) wattron(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
                                while (*t && *t != ' ') { char _b[2]={*t++,0}; waddstr(ctx->detail_win,_b); };
                                if (ctx->colors_enabled) wattroff(ctx->detail_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
                                /* valeur */
                                if (*t) {
                                    waddstr(ctx->detail_win, t);
                                }
                            }
                            line++;
                            if (!nl) break;
                            cur = nl + 1;
                        }
                    }
                    free(buf);
                }
                fclose(f);
            }
        }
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
