#ifndef SCREEN_NOTICE_H
#define SCREEN_NOTICE_H

/* Message modal bloquant centré. */

#include <stddef.h>

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Affiche un message bloquant jusqu'à la prochaine touche ou un redimensionnement. */
void screen_notice(struct ScreenCtx *ctx, const char *message);

#endif
