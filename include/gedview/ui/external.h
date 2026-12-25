#ifndef EXTERNAL_H
#define EXTERNAL_H

/* Ouverture contrôlée des liens réseau et médias depuis la vue de détail. */

#include <stddef.h>

#include "gedview/view/detail.h"

/* Fonction de lancement externe (par défaut xdg-open via fork/exec). */
typedef void (*external_launch_fn)(const char *target);

/* Remplace la fonction de lancement utilisée par external_open.
 * Retourne l'ancienne fonction. Utile pour les tests afin d'intercepter
 * le lancement sans exécuter de processus externe. */
external_launch_fn external_set_launch_fn(external_launch_fn fn);

/* Lance xdg-open pour une URL HTTP(S) ou un média autorisé, résolu depuis gedcom_path. */
void external_open(const char *target, LineLinkKind kind, const char *gedcom_path);

/* Lance directement une cible déjà résolue (implémentation par défaut de lancement). */
void external_launch_target(const char *target);

#endif
