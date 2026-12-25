#ifndef UI_SESSION_H
#define UI_SESSION_H

/* Orchestration d'une session GedView : chargement du GEDCOM et boucle d'interface ncurses. */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/core/gedcom.h"
#include "gedview/ui/input.h"
#include "gedview/ui/screen.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"

/* Charge le fichier GEDCOM et construit la base ; retourne 0 en cas d'erreur.
 *ignored_lines reçoit le nombre de lignes ignorées par le parseur. */
int session_load(const char *gedcom_path, Node **root_out, Database *db, size_t *ignored_lines_out);

/* Ouvre ncurses, affiche le modal des lignes ignorées si nécessaire, puis exécute la boucle
   jusqu'à la touche de sortie et ferme ncurses. */
int session_run(ScreenCtx *ctx, const Database *db, Nav *nav, Detail *detail, const InputHooks *hooks,
                const char *gedcom_path, size_t ignored_lines);

#endif
