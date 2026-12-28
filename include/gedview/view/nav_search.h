/* Recherche d'enregistrement dans la liste active. */

#ifndef NAV_SEARCH_H
#define NAV_SEARCH_H

#include "gedview/core/database.h"

typedef struct Nav Nav;

/* Cherche le prochain élément dont le libellé ou le XREF contient `needle` (insensible à la casse).
   Dans les vues Source et Citation, le XREF et le nom du dépôt (REPO) de la source comptent aussi. */
void nav_search(Nav *nav, const Database *db, const char *needle);

/* Réutilise le dernier terme et sélectionne le prochain résultat, si disponible. */
void nav_search_next(Nav *nav, const Database *db);

#endif
