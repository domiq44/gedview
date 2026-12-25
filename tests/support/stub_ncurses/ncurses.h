/* Faux en-tête ncurses pour les tests d'interface.
 * Redirige vers le stub ncurses_stub.h afin d'éviter de lier la vraie
 * bibliothèque ncurses dans les tests unitaires (conformément à AGENTS.md).
 * Ce fichier doit être placé en premier dans l'ordre des -I pour les tests ui. */

#ifndef NCURSES_H_STUB
#define NCURSES_H_STUB

#include "../ncurses_stub.h"

#endif /* NCURSES_H_STUB */
