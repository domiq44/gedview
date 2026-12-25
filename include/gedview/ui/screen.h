#ifndef SCREEN_H
#define SCREEN_H

/* Interface ncurses : fenêtres, dessin, saisie et adaptation au terminal. */

#include <ncurses.h>
#include <stddef.h>

#include "gedview/core/database.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"
#include "gedview/view/pedigree.h"

enum {
    SCREEN_PAIR_FRAME = 1,
    SCREEN_PAIR_TITLE,
    SCREEN_PAIR_LINK,
    SCREEN_PAIR_STATUS,
    SCREEN_PAIR_SELECTED,
};

/* Contexte d'affichage ncurses : fenêtres, état couleur et invalidation.
 * Un contexte permet d'avoir plusieurs instances d'écran et de tester l'interface
 * sans dépendre de variables globales. */
typedef struct ScreenCtx {
    WINDOW *list_win;
    WINDOW *detail_win;
    WINDOW *filter_win;
    WINDOW *tree_win;
    WINDOW *cit_win;
    int invalid;
    int colors_available;
    int colors_enabled;
    int page_rows;
    int filter_panel; /* dernier état du panneau filtre connu par l'écran (pour recréer le layout) */
    /* Zones cliquables des cases de l'arbre d'ascendance, remplies à chaque dessin par treeview_draw.
     * Déplacé ici (était une variable statique file-scope dans treeview.c) pour lier le contexte
     * d'affichage aux données de clic et permettre plusieurs instances. */
    struct { int y, x, h, w; } tree_hits[PEDIGREE_SLOTS];
} ScreenCtx;

/* Crée et initialise un contexte d'affichage (fenêtres NULL, état par défaut). */
ScreenCtx *screen_ctx_create(void);
/* Détruit un contexte d'affichage et libère ses fenêtres. */
void screen_ctx_destroy(ScreenCtx *ctx);

/* Initialise ncurses, les couleurs et les options de saisie du terminal. */
void screen_open(ScreenCtx *ctx);
/* Ouvre ncurses puis affiche le modal des lignes GEDCOM ignorées, s'il y en a.
   L'ouverture précède toujours le modal : ncurses doit être actif avant refresh/getch. */
void screen_open_notice(ScreenCtx *ctx, size_t ignored_lines);
/* Supprime les fenêtres et restaure le terminal avant de quitter ncurses. */
void screen_close(ScreenCtx *ctx);
/* Indique si l'affichage couleur est actuellement activé. */
// NOLINTNEXTLINE(readability-redundant-declaration)
int screen_colors_enabled(const ScreenCtx *ctx);
/* Inverse l'affichage couleur si le terminal sait gérer les couleurs. */
void screen_toggle_colors(ScreenCtx *ctx);

/* Force la recréation des fenêtres au prochain dessin (redimensionnement, retour de l'aide). */
void screen_invalidate(ScreenCtx *ctx);

/* Dessine les données de navigation courantes dans les fenêtres de liste et de détail.
   Quand kind == K_SRC, le panneau droit est scindé : détail en haut, citations en bas.
   gedcom_path est affiché dans la barre de statut (home raccourci en ~). */
void screen_draw(ScreenCtx *ctx, const Database *db, Nav *nav, const Detail *d, const char *gedcom_path);

/* Attend une touche avec réveil périodique pour l'horloge ; invalide le layout sur KEY_RESIZE. */
int screen_getkey(ScreenCtx *ctx);

/* Dessine une bordure double (Unicode box-drawing) sur la fenêtre win. */
void screen_draw_double_border(WINDOW *win);

/* Écrit une chaîne UTF-8 à (y, x), convertie vers la code page console sous Windows. */
void screen_add_utf8_str(WINDOW *win, int y, int x, const char *utf8);

/* Formate et écrit du texte UTF-8 à (y, x), converti vers la code page console sous Windows. */
void screen_print_utf8(WINDOW *win, int y, int x, const char *fmt, ...) __attribute__((format(printf, 4, 5)));

/* Écrit au plus n caractères d'une chaîne UTF-8 à la position courante du curseur,
 * convertie vers la code page console sous Windows. Équivalent de waddnstr. */
void screen_wadd_utf8(WINDOW *win, const char *utf8, int n);

/* Retourne le nombre de lignes de contenu visibles dans un panneau. */
int screen_page_size(const ScreenCtx *ctx);

/* Sous-headers des panneaux et services d'affichage (SRP : un header par module). */
#include "gedview/ui/panel_list.h"
#include "gedview/ui/panel_detail.h"
#include "gedview/ui/panel_filter.h"
#include "gedview/ui/panel_citations.h"
#include "gedview/ui/screen_status.h"
#include "gedview/ui/screen_prompt.h"
#include "gedview/ui/screen_notice.h"

#endif
