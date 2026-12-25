/* Déplacement et défilement de la sélection dans les vues. */

#ifndef NAV_MOVE_H
#define NAV_MOVE_H

#include "gedview/core/database.h"
#include "gedview/view/detail.h"

typedef struct Nav Nav;

/* Déplace et borne la sélection active ; les déplacements de liste modifient l'historique. */
void nav_move(Nav *nav, const Database *db, const Detail *d, int delta);

/* Borne la sélection du détail et ajuste les deux fenêtres de défilement à rows lignes. */
void nav_scroll(Nav *nav, const Database *db, const Detail *d, int rows);

#endif
