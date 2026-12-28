/* Dessin du panneau Citations (sources imbriquées). */
#include "gedview/ui/screen.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/records.h"
#include "gedview/core/alloc.h"
#include "gedview/i18n/i18n.h"
#include "gedview/view/nav.h"

/* Dessine la liste des citations de la source courante dans cit_win, sélection en évidence. */
void draw_citations(const ScreenCtx *ctx, const Database *db, const Nav *nav) {
    int h, w;
    getmaxyx(ctx->cit_win, h, w);
    if (ctx->colors_enabled) wattron(ctx->cit_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    box(ctx->cit_win, 0, 0);
    if (ctx->colors_enabled) wattroff(ctx->cit_win, COLOR_PAIR(SCREEN_PAIR_FRAME));
    if (ctx->colors_enabled) wattron(ctx->cit_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);
    int total = nav_cit_count(nav, db);
    int sel = total > 0 ? nav->cit_sel + 1 : 0;
    screen_print_utf8(ctx->cit_win, 0, 2, T(S_T_CITA), sel, total);
    if (nav->focus_detail == 2) {
        int cy, cx;
        getyx(ctx->cit_win, cy, cx);
        screen_add_utf8_str(ctx->cit_win, cy, cx, " »");
    }
    if (ctx->colors_enabled) wattroff(ctx->cit_win, COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD);

    const Node *source = nav_current(nav, db);
    int count = source ? source_citation_count(db, source->xref) : 0;
    if (count > 0) {
        const Node **cits = (const Node **)gedview_calloc(count, sizeof(Node *));
        source_citations(db, source->xref, cits, count);
        int rows = h - 2;
        for (int i = 0; i < rows && nav->cit_top + i >= 0 && nav->cit_top + i < count; i++) {
            const Node *c = cits[nav->cit_top + i];
            int selected = nav->focus_detail == 2 && nav->cit_top + i == nav->cit_sel;
            char line[256];
            record_label(db, K_CITA, c, line, sizeof line);
            const char *page = NULL;
            for (const Node *child = c->child; child && !page; child = child->next)
                if (!strcmp(child->tag, "PAGE")) page = child->value;
            if (page && *page) {
                size_t used = strlen(line);
                size_t avail = sizeof line - used - 1;
                if (avail > 7) snprintf(line + used, avail, T(S_CITA_PAGE), page);
            }
            if (selected) {
                if (ctx->colors_enabled)
                    wattron(ctx->cit_win, COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD);
                else
                    wattron(ctx->cit_win, A_REVERSE);
            }
            mvwhline(ctx->cit_win, i + 1, 1, ' ', w - 2);
            wmove(ctx->cit_win, i + 1, 1);
            screen_wadd_utf8(ctx->cit_win, line, w - 2);
            if (selected) wattrset(ctx->cit_win, A_NORMAL);
        }
        gedview_free((void *)cits);
    }
}
