#ifndef PANEL_DETAIL_H
#define PANEL_DETAIL_H

/* Dessin du panneau de détail (lignes, styles de sélection/lien, version). */

#include <stddef.h>

#include "gedview/view/detail.h"
#include "gedview/view/nav.h"

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Dessine le panneau de détail droit. */
void draw_detail(const struct ScreenCtx *ctx, const Nav *nav, const Detail *d, const char *gedcom_path);

#endif
