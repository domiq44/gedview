/* Historique borné de navigation et changement de vue. */
#include "gedview/view/nav.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gedview/core/alloc.h"

#define NAV_HISTORY_LIMIT 128

struct NavHistoryEntry {
    Kind kind;
    int sel, top, det_sel, det_top, cit_sel, cit_top, focus_detail;
};

/* Empile une copie de l'état courant, en conservant au plus NAV_HISTORY_LIMIT entrées. */
void nav_history_push(Nav *nav) {
    if (nav->history_count == NAV_HISTORY_LIMIT) {
        memmove(nav->history, nav->history + 1, (NAV_HISTORY_LIMIT - 1) * sizeof *nav->history);
        nav->history_count--;
    }
    if (nav->history_count == nav->history_cap) {
        size_t cap = nav->history_cap ? nav->history_cap * 2 : 8;
        if (cap > NAV_HISTORY_LIMIT) cap = NAV_HISTORY_LIMIT;
        NavHistoryEntry *grown = gedview_realloc(nav->history, cap * sizeof *nav->history);
        if (!grown) return;
        nav->history = grown;
        nav->history_cap = cap;
    }
    nav->history[nav->history_count++] = (NavHistoryEntry){
        nav->kind,    nav->sel,     nav->top,     nav->det_sel,
        nav->det_top, nav->cit_sel, nav->cit_top, nav->focus_detail,
    };
}

/* Change de liste en mémorisant sa position et en restaurant celle de la nouvelle vue. */
void nav_switch_kind(struct Nav *nav, Kind kind) {
    if (kind == nav->kind) return;
    nav->saved_sel[nav->kind] = nav->sel;
    nav->saved_top[nav->kind] = nav->top;
    nav->saved_cit_sel[nav->kind] = nav->cit_sel;
    nav->saved_cit_top[nav->kind] = nav->cit_top;
    nav->kind = kind;
    nav->filter_panel = 0;
    nav->filter_applied = 0;
    nav->filter_count = 0;
    nav->sel = nav->saved_sel[kind];
    nav->top = nav->saved_top[kind];
    nav->cit_sel = nav->saved_cit_sel[kind];
    nav->cit_top = nav->saved_cit_top[kind];
    nav->det_sel = nav->det_top = 0;
}

/* Ajoute l'état à l'historique si nécessaire, active kind et rend le focus à la liste. */
void nav_set_kind(struct Nav *nav, Kind kind) {
    if (kind != nav->kind) {
        nav_history_push(nav);
        nav->filter_panel = 0;
    }
    nav_switch_kind(nav, kind);
    nav->focus_detail = 0;
    nav->cit_sel = nav->cit_top = 0;
    nav->tree = 0;
    nav->menu = 0;
}

/* Restaure l'état le plus récent de l'historique s'il existe. */
void nav_back(Nav *nav) {
    if (!nav->history_count) return;
    NavHistoryEntry previous = nav->history[--nav->history_count];
    if (!nav->history_count) {
        free(nav->history);
        nav->history = NULL;
        nav->history_cap = 0;
    }
    nav->kind = previous.kind;
    nav->sel = previous.sel;
    nav->top = previous.top;
    nav->det_sel = previous.det_sel;
    nav->det_top = previous.det_top;
    nav->cit_sel = previous.cit_sel;
    nav->cit_top = previous.cit_top;
    nav->focus_detail = previous.focus_detail;
    nav->tree_sel = 1;
    if (nav->kind != K_INDI) nav->tree = 0;
    nav->menu = 0;
}
