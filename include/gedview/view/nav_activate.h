/* Activation de liens et sélection d'individus. */

#ifndef NAV_ACTIVATE_H
#define NAV_ACTIVATE_H

#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/view/detail.h"

typedef struct Nav Nav;

/* Suit le lien sélectionné, enregistre l'origine dans l'historique ; sans lien, donne le focus au détail. */
void nav_activate(Nav *nav, const Database *db, const Detail *d);

/* Sélectionne l'individu target dans la liste des individus et l'enregistre dans l'historique s'il change ;
   sans effet s'il est absent de la liste. */
void nav_select_individual(Nav *nav, const Database *db, const Node *target);

#endif
