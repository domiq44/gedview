#ifndef GEDCOM_VIEW_H
#define GEDCOM_VIEW_H

/* Vue GEDCOM brute : sélection de la section et aplatissement des nœuds en lignes. */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/view/nav.h"

/* Ligne d'affichage GEDCOM : un nœud et un segment de sa valeur ; les sauts de ligne de
   CONT/CONC deviennent des lignes d'affichage successives. Les pointeurs empruntent
   l'arbre GEDCOM ; seules les lignes sont possédées. */
typedef struct {
    const Node *node;   /* nœud source de la ligne */
    const char *value;  /* début du segment de valeur dans node->value */
    int value_len;      /* longueur du segment en octets (0 si la ligne est vide) */
    int col;            /* colonne de début du niveau (0 pour une ligne de suite) */
    int value_col;      /* colonne de début de la valeur */
    int continuation;   /* 1 si la ligne poursuit la valeur du nœud */
} GedcomLine;

/* Section GEDCOM affichée : racine et lignes d'affichage dans l'ordre. */
typedef struct {
    const Node *root;    /* nœud racine : citation inline ou enregistrement courant */
    GedcomLine *lines;   /* racine puis descendants, valeurs aplaties */
    int count;
} GedcomSection;

/* Remplit section avec la sous-section GEDCOM à afficher : la citation sélectionnée
   en vue Citations (avec ses sous-lignes) ou l'enregistrement courant. Retourne 0
   en cas de succès, -1 si aucun enregistrement ou si l'allocation échoue ; la section
   reste alors vide ou partielle et doit être libérée avec gedcom_section_destroy. */
int gedcom_section_build(GedcomSection *section, const Nav *nav, const Database *db);

/* Nombre de lignes d'affichage de la section courante, sans allocation ; 0 sans
   enregistrement. Utilisé pour le défilement de la vue GEDCOM. */
int gedcom_line_count(const Nav *nav, const Database *db);

/* Libère les lignes de section et remet la section à zéro ; accepte une section vide. */
void gedcom_section_destroy(GedcomSection *section);

#endif /* GEDCOM_VIEW_H */