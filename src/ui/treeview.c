/* Dessine l'arbre d'ascendance (cases, connecteurs) et la liste des enfants avec ncurses. */
#define _XOPEN_SOURCE_EXTENDED 1
#include "gedview/ui/treeview.h"

#include <stdio.h>
#include <string.h>

#include "gedview/core/alloc.h"
#include "gedview/i18n/i18n.h"
#include "gedview/view/family.h"
#include "gedview/view/pedigree.h"

/* Dimensions d'une case de l'arbre et espace réservé aux connecteurs entre deux générations. */
enum { TREE_BOX_WIDTH = 26, TREE_GAP = 4 };

/* Dessine le cadre de win et son titre. */
static void draw_frame(const ScreenCtx *ctx, WINDOW *win, const char *title) {
    int colors = screen_colors_enabled(ctx);
    int frame = colors ? COLOR_PAIR(SCREEN_PAIR_FRAME) : A_NORMAL;
    int heading = colors ? COLOR_PAIR(SCREEN_PAIR_TITLE) | A_BOLD : A_NORMAL;
    wattrset(win, frame);
    box(win, 0, 0);
    wattrset(win, heading);
    screen_print_utf8(win, 0, 2, "%s", title);
    wattrset(win, A_NORMAL);
}

/* Retourne l'attribut de la ligne sélectionnée, avec repli monochrome. */
static int selected_attrs(const ScreenCtx *ctx) {
    return screen_colors_enabled(ctx) ? COLOR_PAIR(SCREEN_PAIR_SELECTED) | A_BOLD : A_REVERSE;
}

/* Choisit le caractère de tracé d'une cellule du connecteur selon les directions qui la traversent. */
static const char *connector_glyph(int up, int down, int left, int right) {
    static const char *const GLYPHS[16] = {
        [0] = " ",  [1] = "─", /* right */
        [2] = "─",             /* left */
        [3] = "─",             /* left, right */
        [4] = "│",             /* down */
        [5] = "┌",             /* down, right */
        [6] = "┐",             /* down, left */
        [7] = "┬",             /* down, left, right */
        [8] = "│",             /* up */
        [9] = "└",             /* up, right */
        [10] = "┘",            /* up, left */
        [11] = "┴",            /* up, left, right */
        [12] = "│",            /* up, down */
        [13] = "├",            /* up, down, right */
        [14] = "┤",            /* up, down, left */
        [15] = "┼",            /* all */
    };
    return GLYPHS[(up << 3) | (down << 2) | (left << 1) | right];
}

/* Dessine, entre la case n et ses parents visibles, un connecteur horizontal à trois branches. */
static void draw_links(WINDOW *win, const Pedigree *p, int n, int x, int y_origin, int first_row,
                       int last_row) {
    int child_row = y_origin + pedigree_row(p, n);
    int rows[2], count = 0;
    for (int parent = 2 * n; parent <= (2 * n) + 1; parent++)
        if (pedigree_visible(p, parent)) rows[count++] = y_origin + pedigree_row(p, parent);
    if (!count) return;

    int top = child_row, bottom = child_row;
    for (int i = 0; i < count; i++) {
        if (rows[i] < top) top = rows[i];
        if (rows[i] > bottom) bottom = rows[i];
    }
    int stem = x + 1;
    for (int r = top; r <= bottom; r++) {
        if (r < first_row || r > last_row) continue;
        int is_parent = 0;
        for (int i = 0; i < count; i++)
            if (rows[i] == r) is_parent = 1;
        screen_add_utf8_str(win, r, stem, connector_glyph(r > top, r < bottom, r == child_row, is_parent));
        if (r == child_row) screen_add_utf8_str(win, r, x, "─");
        if (is_parent)
            for (int c = stem + 1; c < x + TREE_GAP; c++)
                screen_add_utf8_str(win, r, c, "─");
    }
}

/* Largeur d'affichage (colonnes) d'un point de code : 2 pour le texte pleine largeur/CJK, sinon 1. */
static int utf8_cp_width(int cp) {
    if (cp < 32 || (cp >= 0x7F && cp < 0xA0)) return 0; /* contrôles */
    if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) || (cp >= 0xAC00 && cp <= 0xD7A3) ||
        (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFE10 && cp <= 0xFE1F) || (cp >= 0xFE30 && cp <= 0xFE6F) ||
        (cp >= 0xFF00 && cp <= 0xFF60) || (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F300 && cp <= 0x1FAFF))
        return 2;
    return 1;
}

/* Copie dans dst au plus les caractères UTF-8 de src dont la largeur d'affichage cumulative ne dépasse pas
   max_cols, sans couper une séquence ni un caractère pleine largeur. Retourne dst. */
static char *truncate_utf8_cols(const char *src, char *dst, size_t dst_sz, int max_cols) {
    size_t used = 0;
    if (dst_sz == 0) return dst;
    const char *p = src;
    int cols = 0;
    while (*p && cols < max_cols) {
        unsigned char b0 = (unsigned char)*p;
        int len, cp;
        if (b0 < 0x80) {
            len = 1;
            cp = b0;
        } else if ((b0 & 0xE0) == 0xC0) {
            len = 2;
            cp = ((b0 & 0x1F) << 6) | ((unsigned char)p[1] & 0x3F);
        } else if ((b0 & 0xF0) == 0xE0) {
            len = 3;
            cp = ((b0 & 0x0F) << 12) | (((unsigned char)p[1] & 0x3F) << 6) | ((unsigned char)p[2] & 0x3F);
        } else if ((b0 & 0xF8) == 0xF0) {
            len = 4;
            cp = ((b0 & 0x07) << 18) | (((unsigned char)p[1] & 0x3F) << 12) |
                 (((unsigned char)p[2] & 0x3F) << 6) | ((unsigned char)p[3] & 0x3F);
        } else { /* octet invalide : le copier seul plutôt que de casser la suite */
            if (used + 1 >= dst_sz) break;
            dst[used++] = *p++;
            dst[used] = 0;
            continue;
        }
        int w = utf8_cp_width(cp);
        if (cols + w > max_cols) break;
        if (used + (size_t)len >= dst_sz) break;
        memcpy(dst + used, p, (size_t)len);
        used += (size_t)len;
        cols += w;
        p += len;
    }
    dst[used] = 0;
    return dst;
}

/* Dessine la case n à (x, y), clippée aux lignes 1..rows, et enregistre sa zone cliquable. */
static void draw_box(ScreenCtx *ctx, WINDOW *win, const Pedigree *p, int n, int x, int y, int box_w, int rows,
                     int selected) {
    const char *text[PEDIGREE_BOX_LINES] = {p->box[n].label, p->box[n].dates};
    char line[128];
    int first_visible = -1, visible = 0;
    for (int i = 0; i < PEDIGREE_BOX_LINES; i++) {
        if (y + i < 1 || y + i > rows) continue;
        if (first_visible < 0) first_visible = y + i;
        visible++;
        wattrset(win, selected ? selected_attrs(ctx) : 0);
        mvwhline(win, y + i, x, ' ', box_w);
        truncate_utf8_cols(text[i], line, sizeof line, box_w);
        screen_add_utf8_str(win, y + i, x, line);
        wattrset(win, A_NORMAL);
    }
    if (visible) {
        ctx->tree_hits[n].y = first_visible;
        ctx->tree_hits[n].x = x;
        ctx->tree_hits[n].h = visible;
        ctx->tree_hits[n].w = box_w;
    }
}

/* Dispose l'arbre pour la largeur w et retourne la ligne de l'écran qui correspond à la ligne 0 de l'arbre.
 */
static int arrange(Pedigree *p, int sel, int w, int h, int *first_gen, int *box_w, int *step) {
    *box_w = w - 2 < TREE_BOX_WIDTH ? w - 2 : TREE_BOX_WIDTH;
    *step = *box_w + TREE_GAP;
    int fit = (w - 2 + TREE_GAP) / *step;
    if (fit < 1) fit = 1;
    *first_gen = pedigree_gen(sel) - fit + 1;
    if (*first_gen < 0) *first_gen = 0;
    /* Seul le sous-arbre de l'ancêtre de la colonne de gauche est disposé : il reste compact. */
    pedigree_layout(p, sel >> (pedigree_gen(sel) - *first_gen), fit);

    int rows = h - 2, total = pedigree_lines(p);
    int scroll = (total - rows) / 2; /* centré si l'arbre tient, sinon centré sur la sélection */
    if (total > rows) {
        scroll = pedigree_row(p, sel) + (PEDIGREE_BOX_LINES / 2) - (rows / 2);
        if (scroll > total - rows) scroll = total - rows;
        if (scroll < 0) scroll = 0;
    }
    return 1 - scroll;
}

/* Dessine le cadre puis chaque case visible avec ses connecteurs. */
void treeview_draw(ScreenCtx *ctx, WINDOW *win, const Database *db, const Nav *nav) {
    int h, w;
    getmaxyx(win, h, w);
    draw_frame(ctx, win, T(S_T_TREE));

    memset(ctx->tree_hits, 0, sizeof ctx->tree_hits);
    Pedigree *p = gedview_malloc(sizeof *p);
    if (!p) return;
    pedigree_build(p, db, nav_current(nav, db));
    int sel = nav->tree_sel >= 1 && nav->tree_sel < PEDIGREE_SLOTS && p->box[nav->tree_sel].indi
                  ? nav->tree_sel
                  : 1;

    int first_gen, box_w, step;
    int y_origin = arrange(p, sel, w, h, &first_gen, &box_w, &step);
    for (int n = 1; n < PEDIGREE_SLOTS; n++) {
        if (!pedigree_visible(p, n)) continue;
        int x = 1 + ((pedigree_gen(n) - first_gen) * step);
        draw_links(win, p, n, x + box_w, y_origin, 1, h - 2);
        draw_box(ctx, win, p, n, x, y_origin + pedigree_row(p, n), box_w, h - 2, n == sel);
    }
    gedview_free(p);
}

/* Ligne d'une liste : texte et indicateur d'intitulé de groupe (non sélectionnable). */
typedef struct {
    char text[168];
    int heading;
} PopupLine;

/* Ajoute la ligne d'un individu : libellé puis dates, décalés de indent espaces. */
static void add_person_line(PopupLine *lines, int *count, const Database *db, const Node *indi, int indent) {
    char label[96], dates[48];
    person_summary(db, indi, label, sizeof label, dates, sizeof dates);
    snprintf(lines[*count].text, sizeof lines[*count].text, "%*s%s  %s", indent, "", label, dates);
    lines[(*count)++].heading = 0;
}

/* Construit les lignes de la liste ouverte, avec des intitulés de groupe pour les proches ; retourne leur
   nombre et place dans *selected l'indice de la ligne de l'entrée sélectionnée. */
static int build_menu_lines(PopupLine *lines, const Database *db, const Nav *nav, int *selected) {
    static const int HEADINGS[REL_COUNT] = {
        S_REL_PARENTS, S_REL_SIBLINGS, S_REL_HALF_SIBLINGS, S_REL_SPOUSES, S_REL_CHILDREN,
    };
    const Node *current = nav_current(nav, db);
    int count = 0, entry = 0;
    *selected = 0;
    if (nav->menu == NAV_MENU_CHILDREN) {
        const Node *children[FAMILY_MAX_CHILDREN];
        int n = person_children(db, current, children, FAMILY_MAX_CHILDREN);
        for (; entry < n; entry++) {
            if (entry == nav->menu_sel) *selected = count;
            add_person_line(lines, &count, db, children[entry], 0);
        }
        return count;
    }
    Relative relatives[FAMILY_MAX_RELATIVES];
    int n = person_relatives(db, current, relatives, FAMILY_MAX_RELATIVES);
    for (; entry < n; entry++) {
        if (entry == 0 || relatives[entry].relation != relatives[entry - 1].relation) {
            snprintf(lines[count].text, sizeof lines[count].text, "%s",
                     T(HEADINGS[relatives[entry].relation]));
            lines[count++].heading = 1;
        }
        if (entry == nav->menu_sel) *selected = count;
        add_person_line(lines, &count, db, relatives[entry].indi, 2);
    }
    return count;
}

/* Dessine dans une fenêtre centrée la liste ouverte (enfants ou proches), défilante autour de la sélection.
 */
void treeview_draw_menu(const ScreenCtx *ctx, int cols, int lines, const Database *db, const Nav *nav) {
    PopupLine *lines_buf = gedview_malloc((FAMILY_MAX_RELATIVES + REL_COUNT) * sizeof *lines_buf);
    if (!lines_buf) return;
    int sel, count = build_menu_lines(lines_buf, db, nav, &sel);
    int w = cols - 2 < 64 ? cols - 2 : 64;
    int rows = count < lines - 5 ? count : lines - 5;
    if (count < 1 || rows < 1 || w < 10) {
        gedview_free(lines_buf);
        return;
    }
    int h = rows + 2;
    WINDOW *menu = newwin(h, w, (lines - 1 - h) / 2, (cols - w) / 2);
    if (!menu) {
        gedview_free(lines_buf);
        return;
    }

    int first = sel < rows ? 0 : sel - rows + 1;
    draw_frame(ctx, menu, T(nav->menu == NAV_MENU_CHILDREN ? S_T_CHILDREN : S_T_RELATIVES));
    for (int i = 0; i < rows; i++) {
        const PopupLine *line = &lines_buf[first + i];
        int heading = line->heading;
        wattrset(menu, first + i == sel ? selected_attrs(ctx) : (heading ? (int)A_BOLD : 0));
        mvwhline(menu, i + 1, 1, ' ', w - 2);
        mvwaddnstr(menu, i + 1, 1, line->text, w - 2);
        wattrset(menu, A_NORMAL);
    }
    wnoutrefresh(menu);
    delwin(menu);
    gedview_free(lines_buf);
}

/* Retourne la case dont la zone contient le clic gauche en attente. */
int treeview_pick(const void *user_data) {
    const ScreenCtx *ctx = user_data;
    MEVENT event;
    if (getmouse(&event) != OK || !(event.bstate & BUTTON1_PRESSED)) return 0;
    for (int n = 1; n < PEDIGREE_SLOTS; n++)
        if (ctx->tree_hits[n].h && event.y >= ctx->tree_hits[n].y &&
            event.y < ctx->tree_hits[n].y + ctx->tree_hits[n].h && event.x >= ctx->tree_hits[n].x &&
            event.x < ctx->tree_hits[n].x + ctx->tree_hits[n].w)
            return n;
    return 0;
}
