#ifndef PANEL_FILTER_H
#define PANEL_FILTER_H

/* Dessin du panneau de filtre (saisie du critère, vue Individus uniquement). */

#include <stddef.h>

#include "gedview/view/nav.h"

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Dessine le panneau de filtre droit (titre + texte saisi + curseur). */
void draw_filter(const struct ScreenCtx *ctx, const Nav *nav);

#endif
