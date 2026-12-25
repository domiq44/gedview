#ifndef PANEL_CITATIONS_H
#define PANEL_CITATIONS_H

/* Dessin du panneau Citations (sources imbriquées, PAGE). */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/view/nav.h"

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Dessine le panneau Citations (split du panneau droit quand kind == K_SRC). */
void draw_citations(const struct ScreenCtx *ctx, const Database *db, const Nav *nav);

#endif
