/* Sélection de la section GEDCOM brute et aplatissement des nœuds en lignes. */
#include "gedview/view/gedcom.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/alloc.h"

/* Nombre de lignes d'affichage du nœud : une par saut de ligne de sa valeur, au moins une. */
static int node_line_count(const Node *n) {
    if (!n->value || !n->value[0]) return 1;
    int count = 1;
    for (const char *p = n->value; *p; p++)
        if (*p == '\n') count++;
    return count;
}

/* Compte les lignes d'affichage du sous-arbre n (n et ses descendants, sans ses frères). */
static int count_subtree_lines(const Node *n) {
    if (!n) return 0;
    int count = node_line_count(n);
    for (const Node *c = n->child; c; c = c->next)
        count += count_subtree_lines(c);
    return count;
}

/* Remplit out avec les lignes d'affichage du sous-arbre n dans l'ordre d'affichage. */
static void fill_subtree(const Node *n, GedcomLine *out, int *index, int indent) {
    if (!n) return;
    char level[16];
    snprintf(level, sizeof level, "%d", n->level);
    int col = 1 + (n->level * indent);
    int value_col = col + (int)strlen(level) + 1;
    if (n->xref && n->xref[0]) value_col += (int)strlen(n->xref) + 1;
    value_col += (int)strlen(n->tag);
    if (n->value && n->value[0]) value_col += 1;
    const char *value = n->value ? n->value : "";
    const char *p = value;
    int first = 1;
    for (;;) {
        const char *nl = strchr(p, '\n');
        const char *end = nl ? nl : p + strlen(p);
        out[*index].node = n;
        out[*index].value = p;
        out[*index].value_len = (int)(end - p);
        out[*index].col = first ? col : 0;
        out[*index].value_col = value_col;
        out[*index].continuation = !first;
        (*index)++;
        first = 0;
        if (!nl) break;
        p = nl + 1;
    }
    for (const Node *c = n->child; c; c = c->next)
        fill_subtree(c, out, index, indent);
}

/* Retourne la racine de la section à afficher pour l'état courant : l'enregistrement courant.
   En vue Sources, c'est toujours l'entité Source (0 @S..@ SOUR), jamais la citation inline,
   même quand le focus est sur le panel Citations : changer de citation ne change pas la Source. */
static const Node *section_root(const Nav *nav, const Database *db) { return nav_current(nav, db); }

/* Remplit section avec la sous-section GEDCOM à afficher ; retourne 0 ou -1. */
int gedcom_section_build(GedcomSection *section, const Nav *nav, const Database *db) {
    if (!section) return -1;
    const Node *root = section_root(nav, db);
    if (!root) return -1;
    int count = count_subtree_lines(root);
    section->root = root;
    section->lines = (GedcomLine *)gedview_calloc((size_t)count, sizeof *section->lines);
    if (!section->lines) return -1;
    section->count = count;
    int index = 0;
    fill_subtree(root, section->lines, &index, nav->gedcom_indent);
    return 0;
}

/* Retourne le nombre de lignes d'affichage de la section courante ; 0 sans enregistrement. */
int gedcom_line_count(const Nav *nav, const Database *db) {
    const Node *root = section_root(nav, db);
    return root ? count_subtree_lines(root) : 0;
}

/* Libère les lignes de section et remet la section à zéro. */
void gedcom_section_destroy(GedcomSection *section) {
    if (!section) return;
    gedview_free((void *)section->lines);
    section->lines = NULL;
    section->root = NULL;
    section->count = 0;
}
