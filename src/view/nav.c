/* État de navigation, accesseurs et restauration de vue. */
#include "gedview/view/nav.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gedview/core/database.h"
#include "gedview/core/records.h"
#include "gedview/core/alloc.h"
#include "gedview/view/nav_history.h"

/* Initialise Nav à la vue par défaut avec toutes les positions nulles. */
void nav_init(Nav *nav) {
    memset(nav, 0, sizeof *nav);
    nav->gedcom_indent = 2;
}

/* Libère le tableau d'historique détenu par Nav et le pedigree mis en cache. */
void nav_destroy(Nav *nav) {
    gedview_free(nav->pedigree);
    nav->pedigree = NULL;
    nav->pedigree_valid = 0;
    free(nav->history);
    nav->history = NULL;
    nav->history_count = nav->history_cap = 0;
}

/* Lit le prochain codepoint UTF-8 à *p et avance *p. Retourne 0 à la fin de la chaîne.
   Gère les séquences de 1 à 4 octets (RFC 3629). Les octets d'encodage invalides ou une
   suite tronquée sont skippés un octet à la fois pour ne pas rester bloqué. */
static int utf8_next(const char **p) {
    unsigned char b0 = (unsigned char)**p;
    if (!b0) return 0;
    if (b0 < 0x80) {
        (*p)++;
        return b0;
    }
    unsigned int cp;
    size_t len;
    if ((b0 & 0xE0) == 0xC0) {
        len = 2;
        cp = b0 & 0x1Fu;
    } else if ((b0 & 0xF0) == 0xE0) {
        len = 3;
        cp = b0 & 0x0Fu;
    } else if ((b0 & 0xF8) == 0xF0) {
        len = 4;
        cp = b0 & 0x07u;
    } else {
        /* Octet de continuation ou tête invalide : on skip un octet. */
        (*p)++;
        return b0;
    }
    for (size_t i = 1; i < len; i++) {
        unsigned char b = (unsigned char)(*p)[i];
        if ((b & 0xC0) != 0x80) {
            /* Suite invalide ou chaîne tronquée : on avance d'un octet et on le renvoie. */
            (*p)++;
            return b0;
        }
        cp = (cp << 6) | (b & 0x3Fu);
    }
    *p += len;
    return (int)cp;
}

/* Normalise un codepoint : minuscule et enlève les accents latins. Retourne le codepoint normalisé. */
static int norm_cp(int cp) {
    /* Latins accentués (majuscules et minuscules) -> lettre de base minuscule. */
    static const struct {
        int from;
        int to;
    } acc[] = {
        {0xC0, 'a'}, {0xC1, 'a'}, {0xC2, 'a'}, {0xC3, 'a'}, {0xC4, 'a'}, {0xC5, 'a'}, {0xC6, 'a'},
        {0xC7, 'c'}, {0xC8, 'e'}, {0xC9, 'e'}, {0xCA, 'e'}, {0xCB, 'e'}, {0xCC, 'i'}, {0xCD, 'i'},
        {0xCE, 'i'}, {0xCF, 'i'}, {0xD0, 'd'}, {0xD1, 'n'}, {0xD2, 'o'}, {0xD3, 'o'}, {0xD4, 'o'},
        {0xD5, 'o'}, {0xD6, 'o'}, {0xD8, 'o'}, {0xD9, 'u'}, {0xDA, 'u'}, {0xDB, 'u'}, {0xDC, 'u'},
        {0xDD, 'y'}, {0xDE, 't'}, {0xDF, 's'}, {0xE0, 'a'}, {0xE1, 'a'}, {0xE2, 'a'}, {0xE3, 'a'},
        {0xE4, 'a'}, {0xE5, 'a'}, {0xE6, 'a'}, {0xE7, 'c'}, {0xE8, 'e'}, {0xE9, 'e'}, {0xEA, 'e'},
        {0xEB, 'e'}, {0xEC, 'i'}, {0xED, 'i'}, {0xEE, 'i'}, {0xEF, 'i'}, {0xF0, 'd'}, {0xF1, 'n'},
        {0xF2, 'o'}, {0xF3, 'o'}, {0xF4, 'o'}, {0xF5, 'o'}, {0xF6, 'o'}, {0xF8, 'o'}, {0xF9, 'u'},
        {0xFA, 'u'}, {0xFB, 'u'}, {0xFC, 'u'}, {0xFD, 'y'}, {0xFE, 't'}, {0xFF, 'y'},
    };
    for (size_t i = 0; i < sizeof acc / sizeof acc[0]; i++)
        if (cp == acc[i].from) return acc[i].to;
    if (cp >= 'A' && cp <= 'Z') return cp + ('a' - 'A');
    return cp;
}

/* Retourne vrai si needle est une sous-chaîne de haystack, indépendamment de la casse et des
   accents latins (UTF-8). needle vide -> 1. */
static int contains_ci(const char *haystack, const char *needle) {
    if (!haystack || !needle || !needle[0]) return 1;
    for (const char *p = haystack; *p;) {
        const char *a = p, *b = needle;
        int ok = 1;
        while (*a && *b) {
            const char *a0 = a, *b0 = b;
            int ca = utf8_next(&a0);
            int cb = utf8_next(&b0);
            if (norm_cp(ca) != norm_cp(cb)) {
                ok = 0;
                break;
            }
            a = a0;
            b = b0;
        }
        if (ok && !*b) return 1;
        utf8_next(&p);
    }
    return 0;
}

/* Retourne vrai si rec a un sous-nœud (à n'importe quelle profondeur) portant tag et dont la
   valeur contient needle (case-insensitive). */
static int node_tag_contains_ci(const Node *node, const char *tag, const char *needle) {
    if (!node || !tag || !needle) return 0;
    if (!strcmp(node->tag, tag) && node->value && contains_ci(node->value, needle)) return 1;
    for (const Node *c = node->child; c; c = c->next)
        if (node_tag_contains_ci(c, tag, needle)) return 1;
    return 0;
}

/* Extrait l'identifiant d'une valeur de xref GEDCOM (@F999@ -> @F999@, inchangé).
   Retourne 1 si c'est un xref, 0 sinon. */
static int extract_xref(const char *value, char *out, size_t out_size) {
    if (!value || value[0] != '@') return 0;
    const char *end = strrchr(value, '@');
    if (!end || end == value) return 0;
    size_t len = (size_t)(end - value + 1);
    if (len > out_size) return 0;
    memcpy(out, value, len);
    out[len] = '\0';
    return 1;
}

/* Retourne vrai si l'un des conjoints de rec (via FAMS → FAM → HUSB/WIFE → INDI → NAME)
   a un nom contenant needle (case-insensitive). S'exclut soi-même. */
static int spouse_name_contains_ci(const Database *db, const Node *rec, const char *needle) {
    if (!db || !rec || !needle || !needle[0]) return 0;
    for (const Node *fams = rec->child; fams; fams = fams->next) {
        if (strcmp(fams->tag, "FAMS") != 0 || !fams->value) continue;
        char xref[256];
        if (!extract_xref(fams->value, xref, sizeof xref)) continue;
        const Node *fam = db_find(db, xref);
        if (!fam) continue;
        for (const Node *sp = fam->child; sp; sp = sp->next) {
            if (strcmp(sp->tag, "HUSB") != 0 && strcmp(sp->tag, "WIFE") != 0) continue;
            if (!sp->value) continue;
            char sxref[256];
            if (!extract_xref(sp->value, sxref, sizeof sxref)) continue;
            const Node *spouse = db_find(db, sxref);
            if (!spouse || spouse == rec) continue; /* s'exclut soi-même */
            for (const Node *name = spouse->child; name; name = name->next) {
                if (strcmp(name->tag, "NAME") == 0 && name->value && contains_ci(name->value, needle))
                    return 1;
            }
        }
    }
    return 0;
}

/* Retourne vrai si rec correspond à tous les critères de filtre actifs (AND entre les champs).
   Un champ avec une valeur vide est ignoré. Le champ SPOUSE (spécial, non-GEDCOM) résout le nom
   du conjoint via FAMS → FAM → HUSB/WIFE → INDI → NAME. Le filtre ne s'applique que sur la vue
   Individus quand le panneau de filtre est visible et que le filtre a été appliqué (bouton Filtrer). */
int nav_filter_matches(const Nav *nav, const Database *db, const Node *rec) {
    if (!nav->filter_applied ||
        (nav->kind != K_INDI && nav->kind != K_FAM && nav->kind != K_SRC && nav->kind != K_REPO &&
         nav->kind != K_OBJ && nav->kind != K_NOTE && nav->kind != K_CITA))
        return 1;
    for (int i = 0; i < nav->filter_count; i++) {
        const FilterField *f = &nav->filter[i];
        if (!f->value[0]) continue;
        if (!strcmp(f->tag, "SPOUSE")) {
            if (!spouse_name_contains_ci(db, rec, f->value)) return 0;
        } else if (!strcmp(f->tag, "HUSB_NAME") || !strcmp(f->tag, "WIFE_NAME")) {
            const char *target_tag = !strcmp(f->tag, "HUSB_NAME") ? "HUSB" : "WIFE";
            int found = 0;
            for (const Node *c = rec->child; c; c = c->next) {
                if (strcmp(c->tag, target_tag) != 0 || !c->value) continue;
                char xref[256];
                if (!extract_xref(c->value, xref, sizeof xref)) continue;
                const Node *person = db_find(db, xref);
                if (!person) continue;
                for (const Node *n = person->child; n; n = n->next) {
                    if (strcmp(n->tag, "NAME") == 0 && n->value && contains_ci(n->value, f->value)) {
                        found = 1;
                        break;
                    }
                }
                if (found) break;
            }
            if (!found) return 0;
        } else if (!node_tag_contains_ci(rec, f->tag, f->value)) {
            return 0;
        }
    }
    return 1;
}

/* Retourne l'index dans la liste brute du i-ième élément qui passe le filtre,
   ou -1 s'il n'y en a pas assez. Retourne i tel quel s'il n'y a pas de filtre appliqué. */
int nav_filtered_index(const Nav *nav, const Database *db, int i) {
    if (nav->kind < 0 || nav->kind >= K_COUNT) return -1;
    if (!nav->filter_applied ||
        (nav->kind != K_INDI && nav->kind != K_FAM && nav->kind != K_SRC && nav->kind != K_REPO &&
         nav->kind != K_OBJ && nav->kind != K_NOTE && nav->kind != K_CITA))
        return i;
    const RecordList *list = &db->lists[nav->kind];
    int found = 0;
    for (int j = 0; j < list->count; j++) {
        const Node *rec = list->items[j];
        if (nav_filter_matches(nav, db, rec)) {
            if (found == i) return j;
            found++;
        }
    }
    return -1;
}

/* Remplit out avec les index bruts des éléments filtrés, dans l'ordre de la liste brute.
   Retourne le nombre d'éléments écrits, au plus max. */
int nav_filtered_raw_indices(const Nav *nav, const Database *db, int *out, int max) {
    if (nav->kind < 0 || nav->kind >= K_COUNT) return 0;
    const RecordList *list = &db->lists[nav->kind];
    int count = 0;
    if (!nav->filter_applied ||
        (nav->kind != K_INDI && nav->kind != K_FAM && nav->kind != K_SRC && nav->kind != K_REPO &&
         nav->kind != K_OBJ && nav->kind != K_NOTE && nav->kind != K_CITA)) {
        for (; count < max && count < list->count; count++)
            out[count] = count;
        return count;
    }
    for (int j = 0; j < list->count && count < max; j++)
        if (nav_filter_matches(nav, db, list->items[j])) out[count++] = j;
    return count;
}

/* Retourne la taille de la liste sélectionnée dans nav (en tenant compte du filtre appliqué). */
int nav_count(const Nav *nav, const Database *db) {
    if (nav->kind < 0 || nav->kind >= K_COUNT) return 0;
    if (!nav->filter_applied ||
        (nav->kind != K_INDI && nav->kind != K_FAM && nav->kind != K_SRC && nav->kind != K_REPO &&
         nav->kind != K_OBJ && nav->kind != K_NOTE && nav->kind != K_CITA))
        return db->lists[nav->kind].count;
    int count = 0;
    for (int j = 0; j < db->lists[nav->kind].count; j++)
        if (nav_filter_matches(nav, db, db->lists[nav->kind].items[j])) count++;
    return count;
}

/* Retourne l'élément actif, en bornant une sélection trop grande, ou NULL si la liste est vide. */
const Node *nav_current(const Nav *nav, const Database *db) {
    int n = nav_count(nav, db);
    if (!n) return NULL;
    int sel = nav->sel < n ? nav->sel : n - 1;
    int raw = nav_filtered_index(nav, db, sel);
    return raw < 0 ? NULL : db->lists[nav->kind].items[raw];
}

/* Retourne l'élément d'index i dans la liste filtrée (ou NULL si absent ou hors limites). */
const Node *nav_nth(const Nav *nav, const Database *db, int i) {
    int raw = nav_filtered_index(nav, db, i);
    return raw < 0 ? NULL : db->lists[nav->kind].items[raw];
}

/* Retourne la citation sélectionnée dans la liste des citations de la source courante, ou NULL. */
const Node *nav_cit_current(const Nav *nav, const Database *db) {
    if (nav->kind != K_SRC || nav->focus_detail != 2) return NULL;
    const Node *source = nav_current(nav, db);
    if (!source || !source->xref[0]) return NULL;
    int count = source_citation_count(db, source->xref);
    if (count == 0 || nav->cit_sel >= count) return NULL;
    const Node **cits = (const Node **)gedview_calloc(count, sizeof(Node *));
    source_citations(db, source->xref, cits, count);
    const Node *cit = cits[nav->cit_sel];
    gedview_free((void *)cits);
    return cit;
}

/* Retourne le nombre de citations de la source actuellement sélectionnée (kind == K_SRC). */
int nav_cit_count(const Nav *nav, const Database *db) {
    if (nav->kind != K_SRC) return 0;
    const Node *source = nav_current(nav, db);
    if (!source || !source->xref[0]) return 0;
    return source_citation_count(db, source->xref);
}

/* Retourne l'enregistrement sélectionné dans la liste de kind, la position des listes inactives étant
 * sauvegardée. */
const Node *nav_record(const Nav *nav, const Database *db, Kind kind) {
    int n = db->lists[kind].count;
    if (!n) return NULL;
    int index = kind == nav->kind ? nav->sel : nav->saved_sel[kind];
    if (index >= n) index = n - 1;
    if (index < 0) index = 0;
    return db->lists[kind].items[index];
}

/* Retrouve xref dans la liste de kind et en fait la sélection de cette liste. */
int nav_restore_record(Nav *nav, const Database *db, Kind kind, const char *xref) {
    const Node *target = db_find(db, xref);
    const RecordList *list = &db->lists[kind];
    for (int i = 0; target && i < list->count; i++) {
        if (list->items[i] != target) continue;
        if (kind == nav->kind) {
            nav->sel = i;
            nav->det_sel = nav->det_top = 0;
            nav->cit_sel = nav->cit_top = 0;
            nav->focus_detail = 0;
        } else {
            nav->saved_sel[kind] = i;
            nav->saved_top[kind] = 0;
            nav->saved_cit_sel[kind] = 0;
            nav->saved_cit_top[kind] = 0;
        }
        return 1;
    }
    return 0;
}

/* Affiche la liste de kind sans modifier l'historique. */
void nav_restore_view(Nav *nav, Kind kind) {
    nav_switch_kind(nav, kind);
    nav->focus_detail = 0;
    nav->cit_sel = nav->cit_top = 0;
    nav->tree = 0;
    nav->menu = 0;
}

/* Bascule le focus clavier : liste → détail → citations (si K_SRC) → liste. */
void nav_toggle_focus(Nav *nav) {
    if (nav->kind == K_SRC) {
        nav->focus_detail = (nav->focus_detail + 1) % 3;
    } else {
        nav->focus_detail = !nav->focus_detail;
    }
}

/* Retourne vrai si tag est déjà présent parmi les champs de filtre. */
static int filter_tag_present(const Nav *nav, const char *tag) {
    for (int i = 0; i < nav->filter_count; i++)
        if (!strcmp(nav->filter[i].tag, tag)) return 1;
    return 0;
}

/* Construit un champ de filtre par tag enfant direct de rec (tags uniques, ordre d'apparition). */
void nav_filter_build_fields_from_record(Nav *nav, const Node *rec) {
    if (!rec) return;
    for (const Node *c = rec->child; c; c = c->next) {
        if (nav->filter_count >= NAV_FILTER_MAX) return;
        if (!filter_tag_present(nav, c->tag)) {
            snprintf(nav->filter[nav->filter_count].tag, sizeof(nav->filter[nav->filter_count].tag), "%s",
                     c->tag);
            nav->filter[nav->filter_count].value[0] = '\0';
            nav->filter_count++;
        }
    }
}

/* Affiche ou masque le panneau de filtre (vue Individus uniquement).
   Quand il apparaît, conserve les champs et valeurs existants (filtre brouillon ou appliqué).
   Si le panneau était jamais utilisé (filter_count == 0), construit un champ par tag enfant
   direct du premier individu de la liste, avec le curseur sur la valeur du premier champ. */
void nav_filter_toggle(Nav *nav, const Database *db) {
    if (nav->kind != K_INDI && nav->kind != K_FAM && nav->kind != K_SRC && nav->kind != K_REPO &&
        nav->kind != K_OBJ && nav->kind != K_NOTE && nav->kind != K_CITA)
        return;
    nav->filter_panel = !nav->filter_panel;
    if (nav->filter_panel && nav->filter_count == 0) {
        nav->sel = nav->top = 0;
        nav->filter_field_sel = 0;
        nav->filter_edit_value = 1;
        if (db && db->lists[nav->kind].count > 0) {
            nav_filter_build_fields_from_record(nav, db->lists[nav->kind].items[0]);
            if (nav->filter_count == 0) {
                /* Aucun enfant : un champ NAME par défaut. */
                nav->filter_count = 1;
                snprintf(nav->filter[0].tag, sizeof(nav->filter[0].tag), "NAME");
                nav->filter[0].value[0] = '\0';
            }
        }
        /* Champs spéciaux pour les familles : filtrer par le nom de l'époux/épouse. */
        if (nav->kind == K_FAM) {
            if (nav->filter_count < NAV_FILTER_MAX && !filter_tag_present(nav, "HUSB_NAME")) {
                size_t idx = (size_t)nav->filter_count;
                snprintf(nav->filter[idx].tag, sizeof(nav->filter[idx].tag), "HUSB_NAME");
                nav->filter[idx].value[0] = '\0';
                nav->filter_count++;
            }
            if (nav->filter_count < NAV_FILTER_MAX && !filter_tag_present(nav, "WIFE_NAME")) {
                size_t idx = (size_t)nav->filter_count;
                snprintf(nav->filter[idx].tag, sizeof(nav->filter[idx].tag), "WIFE_NAME");
                nav->filter[idx].value[0] = '\0';
                nav->filter_count++;
            }
        }
        /* Champ spécial SPOUSE : uniquement pour les individus. */
        if (nav->kind == K_INDI && nav->filter_count < NAV_FILTER_MAX && !filter_tag_present(nav, "SPOUSE")) {
            size_t idx = (size_t)nav->filter_count;
            snprintf(nav->filter[idx].tag, sizeof(nav->filter[idx].tag), "SPOUSE");
            nav->filter[idx].value[0] = '\0';
            nav->filter_count++;
        }
    }
}

/* Ferme le panneau de filtre. */
void nav_filter_close(Nav *nav) { nav->filter_panel = 0; }

/* Efface le filtre : vide toutes les valeurs des champs et désactive le filtre. */
void nav_filter_clear(Nav *nav) {
    for (int i = 0; i < nav->filter_count; i++) {
        nav->filter[i].value[0] = '\0';
    }
    nav->filter_applied = 0;
    nav->filter_panel = 0;
}

/* Passe au champ de filtre suivant (ou au bouton Filtrer). */
void nav_filter_next_field(Nav *nav) {
    if (nav->filter_field_sel < nav->filter_count) {
        nav->filter_field_sel++;
        nav->filter_edit_value = 1;
    } else {
        nav->filter_field_sel = 0;
        nav->filter_edit_value = 1;
    }
}

/* Revient au champ de filtre précédent. */
void nav_filter_prev_field(Nav *nav) {
    if (nav->filter_field_sel > 0) {
        nav->filter_field_sel--;
        nav->filter_edit_value = 1;
    } else {
        nav->filter_field_sel = nav->filter_count;
        nav->filter_edit_value = 0;
    }
}

/* Bascule entre l'édition du tag et l'édition de la valeur du champ courant. */
void nav_filter_toggle_edit(Nav *nav) {
    if (nav->filter_field_sel < nav->filter_count) nav->filter_edit_value = !nav->filter_edit_value;
}

/* Applique le filtre courant (AND entre les champs, case-insensitive, n'importe quelle profondeur). */
void nav_filter_apply(Nav *nav) {
    nav->filter_applied = 1;
    nav->sel = nav->top = 0;
}

/* Ajoute un octet au champ édité (tag ou valeur). c == 8/127 = backspace.
 * Les octets UTF-8 (>= 0x80) sont laissés passer ; le backspace recule sur les
 * octets de continuation (10xxxxxx) pour supprimer le dernier caractère complet. */
void nav_filter_input(Nav *nav, int c) {
    if (nav->filter_field_sel < 0 || nav->filter_field_sel >= nav->filter_count)
        return; /* sur le bouton Filtrer : pas de saisie */
    size_t idx = (size_t)nav->filter_field_sel;
    char *target = nav->filter_edit_value ? nav->filter[idx].value : nav->filter[idx].tag;
    size_t len = strlen(target);
    if (c == 8 || c == 127) {
        if (len > 0) {
            while (len > 0 && (unsigned char)target[len - 1] >= 0x80 &&
                   (unsigned char)target[len - 1] <= 0xBF)
                len--;
            len--;
            target[len] = '\0';
        }
    } else if (c >= 32 && c <= 255 && len + 1 < sizeof(nav->filter[0].tag)) {
        target[len] = (char)c;
        target[len + 1] = '\0';
    }
}

/* Retourne le pedigree de l'individu courant, reconstruit si l'individu a changé.
   Le cache évite de récréer l'arbre complet à chaque déplacement dans treenav. */
Pedigree *nav_pedigree(Nav *nav, const Database *db) {
    if (!nav->pedigree) {
        nav->pedigree = gedview_malloc(sizeof(Pedigree));
        if (!nav->pedigree) return NULL;
        nav->pedigree_valid = 0;
    }
    const Node *root = nav_current(nav, db);
    if (!nav->pedigree_valid || !root || nav->pedigree->box[1].indi != root) {
        pedigree_build(nav->pedigree, db, root);
        nav->pedigree_valid = 1;
    }
    return nav->pedigree;
}
