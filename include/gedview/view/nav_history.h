/* Historique borné de navigation et changement de vue. */

#ifndef NAV_HISTORY_H
#define NAV_HISTORY_H

#include "gedview/core/records.h"

typedef struct Nav Nav;

/* Empile l'état courant dans l'historique borné (déclaré dans nav.c, partagé). */
void nav_history_push(Nav *nav);

/* Change de liste en mémorisant sa position et en restaurant celle de la nouvelle vue. */
void nav_switch_kind(Nav *nav, Kind kind);

/* Ajoute l'état à l'historique si nécessaire, active kind et rend le focus à la liste. */
void nav_set_kind(Nav *nav, Kind kind);

/* Restaure l'état le plus récent de l'historique s'il existe. */
void nav_back(Nav *nav);

#endif
