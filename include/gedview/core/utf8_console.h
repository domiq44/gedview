#ifndef GEDVIEW_UTF8_CONSOLE_H
#define GEDVIEW_UTF8_CONSOLE_H

#include <stddef.h>

/* Convertit une chaîne UTF-8 vers la code page de la console (Windows) ou la
 * laisse telle quelle (Unix). Retourne le nombre d'octets écrits (sans le \0)
 * ou une valeur négative en cas d'erreur. `out` doit pouvoir contenir
 * au moins autant d'octets que l'entrée UTF-8. */
int gedview_utf8_to_console(const char *utf8, char *out, size_t out_sz);

#endif /* GEDVIEW_UTF8_CONSOLE_H */
