#ifndef TREEVIEW_H
#define TREEVIEW_H

/* Dessin ncurses de l'arbre d'ascendance et de la liste des enfants, et test de clic sur les cases. */

#include <ncurses.h>

#include "gedview/core/database.h"
#include "gedview/view/nav.h"
#include "gedview/ui/screen.h"

/* Dessine dans win l'arbre de l'individu courant, centré, et mémorise les zones cliquables dans ctx. */
void treeview_draw(ScreenCtx *ctx, WINDOW *win, const Database *db, const Nav *nav);

/* Dessine par-dessus l'écran la liste ouverte (enfants ou proches de l'individu courant), l'entrée
   sélectionnée en évidence. */
void treeview_draw_menu(const ScreenCtx *ctx, int cols, int lines, const Database *db, const Nav *nav);

/* Lit le clic de souris en attente et retourne le numéro de la case d'arbre touchée, ou 0.
   `user_data` est le ScreenCtx associé (les zones cliquables y sont mémorisées par treeview_draw). */
int treeview_pick(const void *user_data);

#endif
