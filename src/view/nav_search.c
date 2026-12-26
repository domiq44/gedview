/* Recherche d'enregistrement dans la liste active. */
#include "gedview/view/nav.h"

#include <stdio.h>
#include <string.h>
#include <locale.h>
#include <strings.h>
#include <wchar.h>
#include <wctype.h>

#include "gedview/core/alloc.h"
#include "gedview/core/database.h"
#include "gedview/core/records.h"
#include "gedview/view/label.h"

/* Recherche needle dans text sans casse, en Unicode si les deux chaînes sont convertibles.
   Les buffers large sont alloués dynamiquement (taille = longueur octet + 1), ce qui est
   toujours suffisant car chaque caractère large provient d'au moins un octet UTF-8. */
static int contains_case_insensitive(const char *text, const char *needle, size_t byte_len) {
#ifdef _WIN32
    /* Sur Windows, forcer la locale UTF-8 pour que mbsrtowcs fonctionne avec les accents. */
    if (!setlocale(LC_CTYPE, ".UTF-8")) setlocale(LC_CTYPE, "");
#endif
    size_t text_cap = strlen(text) + 1;
    size_t needle_cap = strlen(needle) + 1;
    wchar_t *wide_text = gedview_malloc(text_cap * sizeof *wide_text);
    wchar_t *wide_needle = gedview_malloc(needle_cap * sizeof *wide_needle);
    if (!wide_text || !wide_needle) {
        gedview_free(wide_text);
        gedview_free(wide_needle);
        /* OOM : repli sur la comparaison octet par octet. */
        for (const char *q = text; *q; q++)
            if (!strncasecmp(q, needle, byte_len)) return 1;
        return 0;
    }
    const char *text_src = text, *needle_src = needle;
    mbstate_t state_text = {0}, state_needle = {0};
    size_t text_len = mbsrtowcs(wide_text, &text_src, text_cap, &state_text);
    size_t needle_len = mbsrtowcs(wide_needle, &needle_src, needle_cap, &state_needle);
    int result = 0;
    if (text_len != (size_t)-1 && needle_len != (size_t)-1) {
        for (size_t i = 0; i + needle_len <= text_len; i++) {
            size_t j = 0;
            while (j < needle_len && towlower(wide_text[i + j]) == towlower(wide_needle[j]))
                j++;
            if (j == needle_len) {
                result = 1;
                break;
            }
        }
    } else {
        /* Conversion échouée (UTF-8 invalide) : repli octet par octet. */
        for (const char *q = text; *q; q++)
            if (!strncasecmp(q, needle, byte_len)) {
                result = 1;
                break;
            }
    }
    gedview_free(wide_text);
    gedview_free(wide_needle);
    return result;
}

/* Cherche needle dans les références REPO et les libellés des dépôts d'une source. */
static int matches_repository(const Database *db, const Node *source, const char *needle, size_t len) {
    if (!source) return 0;
    for (const Node *c = source->child; c; c = c->next) {
        if (strcmp(c->tag, "REPO") != 0) continue;
        if (contains_case_insensitive(c->value, needle, len)) return 1;
        const Node *repo = db_find(db, c->value);
        if (!repo) continue;
        char label[256];
        display_label(db, K_REPO, repo, label, sizeof label);
        if (contains_case_insensitive(label, needle, len)) return 1;
    }
    return 0;
}

/* Cherche needle dans l'enregistrement : libellé, XREF et dépôt pour les sources/citations. */
static int record_matches(const Nav *nav, const Database *db, const Node *record, const char *needle,
                          size_t len) {
    char name[256];
    display_label(db, nav->kind, record, name, sizeof name);
    const char *xref = nav->kind == K_CITA ? record->value : record->xref;
    const Node *source = nav->kind == K_SRC    ? record
                         : nav->kind == K_CITA ? db_find(db, record->value)
                                               : NULL;
    return contains_case_insensitive(name, needle, len) ||
           (xref && contains_case_insensitive(xref, needle, len)) ||
           matches_repository(db, source, needle, len);
}

/* Parcourt la liste filtrée après la sélection courante et mémorise un résultat trouvé. */
static void search_from_current(Nav *nav, const Database *db, const char *needle) {
    size_t len = strlen(needle);
    int n = nav_count(nav, db);
    if (!len || !n) return;
    int *raw = gedview_calloc((size_t)n, sizeof *raw);
    if (!raw) return; /* OOM : on ne change pas la sélection plutôt que d'en choisir une au hasard */
    int count = nav_filtered_raw_indices(nav, db, raw, n);
    if (count != n) {
        gedview_free(raw);
        return;
    }
    int current = nav->sel;
    if (current < 0 || current >= n) current = n - 1;
    int start = (current + 1) % n;
    for (int k = 0; k < n - 1; k++) {
        int filtered = (start + k) % n;
        const Node *record = db->lists[nav->kind].items[raw[filtered]];
        if (!record_matches(nav, db, record, needle, len)) continue;
        if (filtered != current) nav_history_push(nav);
        nav->sel = filtered;
        nav->det_sel = nav->det_top = 0;
        nav->cit_sel = nav->cit_top = 0;
        nav->focus_detail = 0;
        gedview_free(raw);
        return;
    }
    gedview_free(raw);
}

/* Enregistre needle comme recherche courante puis sélectionne le prochain résultat. */
void nav_search(Nav *nav, const Database *db, const char *needle) {
    snprintf(nav->search, sizeof nav->search, "%s", needle);
    nav_search_next(nav, db);
}

/* Réutilise le terme de recherche enregistré et avance jusqu'au prochain résultat. */
void nav_search_next(Nav *nav, const Database *db) {
    if (*nav->search) search_from_current(nav, db, nav->search);
}
