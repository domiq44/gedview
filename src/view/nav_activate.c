/* Activation de liens et sélection d'individus. */
#include "gedview/view/nav.h"

#include <string.h>

#include "gedview/core/database.h"
#include "gedview/core/records.h"
#include "gedview/core/alloc.h"

/* Résout xref, ouvre la vue de sa cible et enregistre l'état d'origine si elle existe. */
static void follow(Nav *nav, const Database *db, const char *xref) {
    const Node *target = db_find(db, xref);
    int kind = target ? kind_from_tag(target->tag) : -1;
    if (kind < 0) return;
    const RecordList *list = &db->lists[kind];
    int index = -1;
    for (int i = 0; i < list->count; i++)
        if (list->items[i] == target) {
            index = i;
            break;
        }
    if (index < 0) return;

    /* Si un filtre est appliqué, nav->sel est un index dans la liste filtrée :
       convertir l'index brut en index filtré. */
    int sel = index;
    if (nav->filter_applied && (kind == K_INDI || kind == K_FAM || kind == K_SRC)) {
        int pos = -1, found = 0;
        for (int i = 0; i < list->count; i++) {
            if (nav_filter_matches(nav, db, list->items[i])) {
                if (i == index) pos = found;
                found++;
            }
        }
        if (pos >= 0)
            sel = pos;
        else
            nav->filter_applied = 0; /* cible hors filtre : on désactive le filtre */
    }

    nav_history_push(nav);
    nav_switch_kind(nav, (Kind)kind);
    nav->sel = sel;
    nav->det_sel = nav->det_top = 0;
}

/* Active le lien de détail sélectionné ou, sinon, transfère le focus au détail. */
void nav_activate(Nav *nav, const Database *db, const Detail *d) {
    if (nav->focus_detail == 2 && nav->kind == K_SRC) {
        /* Sur la liste des citations : bascule vers la vue Citations et sélectionne la citation. */
        const Node *source = nav_current(nav, db);
        int count = source_citation_count(db, source->xref);
        if (count > 0 && nav->cit_sel < count) {
            const Node **citations = (const Node **)gedview_calloc(count, sizeof(Node *));
            source_citations(db, source->xref, citations, count);
            const Node *target = citations[nav->cit_sel];
            nav_set_kind(nav, K_CITA);
            /* Trouve l'index de la citation dans la liste K_CITA. */
            for (int i = 0; i < db->lists[K_CITA].count; i++) {
                if (db->lists[K_CITA].items[i] == target) {
                    nav->sel = i;
                    nav->det_sel = nav->det_top = 0;
                    nav->focus_detail = 0;
                    break;
                }
            }
            gedview_free((void *)citations);
        }
        return;
    }
    if (nav->focus_detail && nav->det_sel < d->count && d->lines[nav->det_sel].link[0] &&
        d->lines[nav->det_sel].link_kind == LINE_LINK_RECORD) {
        follow(nav, db, d->lines[nav->det_sel].link);
    } else {
        nav->focus_detail = 1;
    }
}

/* Sélectionne target dans la liste des individus ; l'historique n'est alimenté que si la sélection change. */
void nav_select_individual(Nav *nav, const Database *db, const Node *target) {
    const RecordList *list = &db->lists[K_INDI];
    for (int i = 0; i < list->count; i++) {
        if (list->items[i] != target) continue;
        int sel = i;
        if (nav->filter_applied) {
            int pos = -1, found = 0;
            for (int j = 0; j < list->count; j++) {
                if (nav_filter_matches(nav, db, list->items[j])) {
                    if (j == i) pos = found;
                    found++;
                }
            }
            if (pos >= 0)
                sel = pos;
            else
                nav->filter_applied = 0;
        }
        if (sel != nav->sel) nav_history_push(nav);
        nav->sel = sel;
        nav->det_sel = nav->det_top = 0;
        nav->cit_sel = nav->cit_top = 0;
        nav->focus_detail = 0;
        return;
    }
}
