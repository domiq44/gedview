#ifndef SCREEN_STATUS_H
#define SCREEN_STATUS_H

/* Barre de statut (aide rapide, heure, chemin Gedcom raccourci ~). */

#include <stddef.h>

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */
struct Nav;      /* forward declaration : défini dans view/nav.h */

/* Dessine la barre de statut en bas de l'écran. Le paramètre tree indique si l'arbre
   d'ascendance est affiché ; nav sert à adapter l'aide selon le contexte (filtre actif). */
void draw_status(const struct ScreenCtx *ctx, int tree, const struct Nav *nav, const char *gedcom_path);

#endif
