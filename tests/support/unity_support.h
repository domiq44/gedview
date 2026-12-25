/* En-tête de support des tests Unity : déclaration de TL_AUTOCLEAN et tl_fail. */
#ifndef UNITY_SUPPORT_H
#define UNITY_SUPPORT_H

#include <unity.h>

/* Attribut GCC de nettoyage automatique (hors Unity) : libère les objets
 * déclarés dans un test à la sortie de sa portée, ce qui garde le lanceur
 * propre sous LeakSanitizer sans modifier les scénarios. */
#define TL_AUTOCLEAN(fn) __attribute__((cleanup(fn)))

/* Signale un échec de test avec un message formaté (pont vers l'échec Unity). */
void tl_fail(const char *file, int line, const char *fmt, ...)
    __attribute__((noreturn, format(printf, 3, 4)));

#endif
