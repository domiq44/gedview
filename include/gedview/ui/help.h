#ifndef HELP_H
#define HELP_H

/* Affichage ncurses de l'aide traduite et gestion du retour à l'écran principal. */

#include <stddef.h>

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Dessine l'aide avec un décalage vertical `scroll` (pour le scroll). Testable via le stub ncurses. */
void help_draw(struct ScreenCtx *ctx, int scroll);

/* Affiche l'aide jusqu'à une touche ; recrée les fenêtres principales après un redimensionnement. */
void help_show(struct ScreenCtx *ctx);

#endif
