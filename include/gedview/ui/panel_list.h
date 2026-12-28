#ifndef PANEL_LIST_H
#define PANEL_LIST_H

/* Dessin de la liste active (panneau gauche). */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/view/nav.h"

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Dessine le panneau de liste gauche (titre, sélection, lignes). */
void draw_list(const struct ScreenCtx *ctx, const Database *db, const Nav *nav);

#endif
