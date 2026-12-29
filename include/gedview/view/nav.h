#ifndef NAV_H
#define NAV_H

/* État indépendant de l'écran pour les vues, sélections, recherches et retours arrière. */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/core/records.h"
#include "gedview/view/detail.h"
#include "gedview/view/pedigree.h"

/* Sous-modules SRP : chaque responsabilité de nav a son propre header. */
#include "gedview/view/nav_history.h"
#include "gedview/view/nav_move.h"
#include "gedview/view/nav_search.h"
#include "gedview/view/nav_activate.h"

typedef struct NavHistoryEntry NavHistoryEntry;

/* Listes que l'on peut ouvrir par-dessus l'arbre d'ascendance. */
typedef enum { NAV_MENU_NONE, NAV_MENU_CHILDREN, NAV_MENU_RELATIVES } NavMenu;

/* État de navigation, indépendant de l'affichage. */
/* Nombre maximal d'octets du terme de recherche stocké dans Nav. */
#define NAV_SEARCH_LEN 256
/* Nombre maximal de champs de filtre éditables dans le panneau filtre (vue Individus). */
#define NAV_FILTER_MAX 16
/* Nombre maximal d'octets du tag ou de la valeur d'un champ de filtre. */
#define NAV_FILTER_LEN 64

typedef struct {
    char tag[NAV_FILTER_LEN];   /* tag GEDCOM à filtrer (ex: NAME, SEX, NOTE) */
    char value[NAV_FILTER_LEN]; /* sous-chaîne recherchée (vide = champ inactif) */
} FilterField;

typedef struct Nav {
    Kind kind;                   /* liste affichée */
    int sel, top;                /* sélection et première ligne visible de la liste */
    int det_sel, det_top;        /* idem pour le panneau de détail (source, quand kind == K_SRC) */
    int focus_detail;            /* 0 = liste, 1 = panneau de détail, 2 = citations (kind == K_SRC) */
    int cit_sel, cit_top;        /* sélection et défilement de la liste des citations (kind == K_SRC) */
    int tree;                    /* 1 si l'arbre d'ascendance remplace la liste et le détail (treenav) */
    int tree_sel;                /* numéro de la case sélectionnée de l'arbre (1 = individu) */
    Pedigree *pedigree;          /* arbre d'ascendance mis en cache de l'individu courant (alloué) */
    int pedigree_valid;          /* 1 si le pedigree est à jour pour l'individu courant */
    int menu;                    /* liste ouverte par-dessus l'arbre : NavMenu */
    int menu_sel;                /* entrée sélectionnée dans cette liste */
    char search[NAV_SEARCH_LEN]; /* dernier terme de recherche */
    int filter_panel;            /* 1 si le panneau de filtre est affiché (vue Individus uniquement) */
    int filter_applied;          /* 1 si le filtre est actuellement appliqué */
    FilterField filter[NAV_FILTER_MAX]; /* champs de filtre éditables (tag, valeur) */
    int filter_count;                   /* nombre de champs définis */
    int filter_field_sel;  /* champ sélectionné (0..filter_count-1) ou filter_count = bouton Filtrer */
    int filter_edit_value; /* 0 = on édite le tag, 1 = on édite la valeur */
    int detail_gedcom;     /* 1 si le panneau de détail affiche la vue GEDCOM brute */
    int gedcom_indent;     /* largeur d'indentation par niveau en vue GEDCOM */
    const Node *gedcom_record; /* enregistrement courant pour la vue GEDCOM */
    int saved_sel[K_COUNT], saved_top[K_COUNT];         /* positions des listes inactives */
    int saved_cit_sel[K_COUNT], saved_cit_top[K_COUNT]; /* positions des citations inactives */
    NavHistoryEntry *history;
    size_t history_count, history_cap;
} Nav;

/* Initialise toutes les sélections et l'historique à l'état de départ. */
void nav_init(Nav *nav);
/* Libère l'historique possédé par nav ; accepte un état déjà vide. */
void nav_destroy(Nav *nav);
/* Retourne le nombre d'enregistrements de la vue active. */
int nav_count(const Nav *nav, const Database *db);
/* Retourne l'enregistrement sélectionné, ou NULL si la vue est vide. */
const Node *nav_current(const Nav *nav, const Database *db);

/* Retourne l'élément d'index i dans la liste filtrée (ou NULL si absent ou hors limites). */
const Node *nav_nth(const Nav *nav, const Database *db, int i);

/* Remplit out avec les index bruts des éléments filtrés, dans l'ordre de la liste brute.
   Retourne le nombre d'éléments écrits, au plus max. */
int nav_filtered_raw_indices(const Nav *nav, const Database *db, int *out, int max);

/* Retourne la citation sélectionnée (focus == 2, kind == K_SRC), ou NULL si aucune. */
const Node *nav_cit_current(const Nav *nav, const Database *db);

/* Retourne le nombre de citations de la source actuellement sélectionnée (kind == K_SRC). */
int nav_cit_count(const Nav *nav, const Database *db);

/* Retourne l'enregistrement sélectionné dans la liste de kind, même si une autre vue est affichée, ou NULL si
 * vide. */
const Node *nav_record(const Nav *nav, const Database *db, Kind kind);
/* Sélectionne dans la liste de kind l'enregistrement d'XREF xref, sans historique ; retourne 0 s'il est
 * absent. */
int nav_restore_record(Nav *nav, const Database *db, Kind kind, const char *xref);
/* Affiche la liste de kind, sans historique. */
void nav_restore_view(Nav *nav, Kind kind);
/* Bascule le panneau auquel s'appliquent les déplacements. */
void nav_toggle_focus(Nav *nav);

/* Retourne le pedigree de l'individu courant, reconstruit si nécessaire (cache dans Nav). */
Pedigree *nav_pedigree(Nav *nav, const Database *db);

/* Retourne vrai si rec correspond au critère de filtre courant (sous-chaîne case-insensitive
   sur les champs texte de l'individu, à n'importe quelle profondeur). Le champ SPOUSE (spécial,
   non-GEDCOM) résout le nom du conjoint via FAMS → FAM → HUSB/WIFE → INDI → NAME.
   Le filtre ne s'applique que sur la vue Individus quand le panneau de filtre est visible. */
int nav_filter_matches(const Nav *nav, const Database *db, const Node *rec);

/* Définit si le panneau de filtre est affiché (vue Individus uniquement).
   Construit un champ par tag enfant direct du premier individu de la liste. */
void nav_filter_toggle(Nav *nav, const Database *db);
/* Ferme le panneau de filtre. */
void nav_filter_close(Nav *nav);
/* Efface le filtre (valeurs et application). */
void nav_filter_clear(Nav *nav);
/* Passe au champ de filtre suivant (ou revient au premier). */
void nav_filter_next_field(Nav *nav);
/* Revient au champ de filtre précédent. */
void nav_filter_prev_field(Nav *nav);
/* Bascule entre l'édition du tag et l'édition de la valeur du champ courant. */
void nav_filter_toggle_edit(Nav *nav);
/* Applique le filtre courant (AND entre les champs, case-insensitive, n'importe quelle profondeur). */
void nav_filter_apply(Nav *nav);
/* Ajoute un caractère au champ édité (tag ou valeur). c == 8/127 = backspace. */
void nav_filter_input(Nav *nav, int c);

#endif
