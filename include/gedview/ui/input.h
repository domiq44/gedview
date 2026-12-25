#ifndef INPUT_H
#define INPUT_H

/* Adaptation des touches clavier aux actions de navigation et aux services d'interface injectés. */

#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"

/* Services d'interface injectés pour séparer le routage des touches de ncurses et faciliter les tests.
 * `user_data` est transmis à chaque fonction de rappel, permettant de porter un contexte (par exemple
 * un ScreenCtx) sans variable globale. */
typedef struct {
    void *user_data;                                      /* contexte transmis aux callbacks */
    int (*page_size)(void *user_data);                    /* lignes visibles dans un panneau */
    int (*prompt)(void *user_data, char *buf, size_t sz); /* saisie d'un texte ; 1 si validé, 0 si annulé */
    void (*help)(void *user_data);                        /* affiche l'aide */
    void (*open_external)(void *user_data, const char *target, LineLinkKind kind,
                          const char *gedcom_path); /* ouvre une URL ou un média autorisé */
    const char *gedcom_path;                        /* chemin utilisé pour résoudre les médias relatifs */
    void (*toggle_colors)(void *user_data);         /* inverse l'affichage couleur si disponible */
    void (*redraw)(void *user_data);                /* force un redessin complet de l'écran */
    int (*mouse_pick)(
        void *user_data); /* numéro de la case de l'arbre sous le clic de souris en attente, 0 si aucune */
} InputHooks;

/* Applique l'action associée à key ; retourne 0 pour demander la fermeture, 1 pour poursuivre. */
int input_handle_key(int key, const Database *db, Nav *nav, const Detail *d, const InputHooks *hooks);

#endif
