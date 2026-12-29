/* Déplacement et défilement de la sélection dans les vues. */
#include "gedview/view/nav.h"
#include "gedview/view/gedcom.h"

#include <string.h>

#include "gedview/core/records.h"

/* Retourne le nombre de citations de la source donnée. */
static int cit_count(const Database *db, const Node *source) {
    if (!source || !source->xref[0]) return 0;
    int count = 0;
    for (int i = 0; i < db->lists[K_CITA].count; i++) {
        const Node *citation = db->lists[K_CITA].items[i];
        if (!strcmp(citation->value, source->xref)) count++;
    }
    return count;
}

/* Ajuste top pour rendre sel visible dans une fenêtre de rows lignes. */
static void keep_visible(int sel, int *top, int rows) {
    if (sel < *top) *top = sel;
    if (sel >= *top + rows) *top = sel - rows + 1;
}

/* Déplace la sélection active, la borne à la vue courante et mémorise les déplacements de liste. */
void nav_move(Nav *nav, const Database *db, const Detail *d, int delta) {
    if (nav->focus_detail == 2 && nav->kind == K_SRC) {
        int *sel = &nav->cit_sel;
        int max = cit_count(db, nav_current(nav, db));
        int next = *sel + delta;
        if (next >= max) next = max - 1;
        if (next < 0) next = 0;
        if (next != *sel) nav_history_push(nav);
        *sel = next;
        return;
    }
    int *sel = nav->focus_detail ? &nav->det_sel : &nav->sel;
    int max =
        nav->focus_detail ? (nav->detail_gedcom ? gedcom_line_count(nav, db) : d->count) : nav_count(nav, db);
    int next = *sel + delta;
    if (next >= max) next = max - 1;
    if (next < 0) next = 0;
    if (!nav->focus_detail && next != *sel) nav_history_push(nav);
    *sel = next;
    if (!nav->focus_detail) nav->det_sel = nav->det_top = 0;
}

/* Borne la sélection du détail puis garde les sélections visibles dans les deux panneaux. */
void nav_scroll(Nav *nav, const Database *db, const Detail *d, int rows) {
    int det_max = (nav->focus_detail == 1 && nav->detail_gedcom) ? gedcom_line_count(nav, db) : d->count;
    if (nav->det_sel >= det_max) nav->det_sel = det_max > 0 ? det_max - 1 : 0;
    if (nav->det_sel < 0) nav->det_sel = 0;
    keep_visible(nav->sel, &nav->top, rows);
    keep_visible(nav->det_sel, &nav->det_top, rows);

    if (nav->focus_detail == 2 && nav->kind == K_SRC) {
        const Node *source = nav_current(nav, db);
        int max = cit_count(db, source);
        if (nav->cit_sel >= max) nav->cit_sel = max > 0 ? max - 1 : 0;
        if (nav->cit_sel < 0) nav->cit_sel = 0;
        keep_visible(nav->cit_sel, &nav->cit_top, rows);
    }
}
