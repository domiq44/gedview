#ifndef SCREEN_PROMPT_H
#define SCREEN_PROMPT_H

/* Invite de recherche en bas du terminal. */

#include <stddef.h>

struct ScreenCtx; /* forward declaration : défini dans ui/screen.h */

/* Saisit au plus sz-1 octets dans buf ; retourne 1 sur Entrée, 0 sur annulation ou arguments invalides. */
int screen_prompt(const struct ScreenCtx *ctx, char *buf, size_t sz);

#endif
