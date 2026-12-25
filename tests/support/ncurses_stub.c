/* Implémentation du stub ncurses pour les tests d'interface. */
#include "ncurses_stub.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Variables globales simulées. */
int COLS = 80;
int LINES = 24;
int COLORS = 8;
int COLOR_PAIRS = 64;

/* Dernière fenêtre créée. */
static WINDOW *last_window = NULL;

/* stdscr simulé. */
static WINDOW *stdscr_stub = NULL;
WINDOW *stdscr = NULL;

/* État du clic souris simulé. */
static int stub_has_click = 0;
static int stub_click_x = 0;
static int stub_click_y = 0;

/* État du clavier simulé. */
#define STUB_GETCH_QUEUE 64
static int stub_getch_queue[STUB_GETCH_QUEUE];
static int stub_getch_head = 0;
static int stub_getch_tail = 0;

/* Nombre de lignes allouées pour le contenu d'une fenêtre. */
#define STUB_MAX_LINES 256

/* Journal ordonné des appels ncurses, pour vérifier l'ordre d'initialisation. */
#define STUB_EVENT_LOG 64
static const char *stub_events[STUB_EVENT_LOG];
static int stub_event_count;

/* Enregistre un appel ncurses dans le journal d'ordre. */
static void log_stub_event(const char *event) {
    if (stub_event_count < STUB_EVENT_LOG) stub_events[stub_event_count++] = event;
}

/* Alloue le tableau de lignes d'une fenêtre si nécessaire. */
static void ensure_lines(WINDOW *win) {
    if (!win->_lines) { win->_lines = calloc(STUB_MAX_LINES, sizeof(char *)); }
}

/* Libère le tableau de lignes d'une fenêtre. */
static void free_lines(WINDOW *win) {
    if (win->_lines) {
        for (int i = 0; i < STUB_MAX_LINES; i++) {
            free(win->_lines[i]);
        }
        free(win->_lines);
        win->_lines = NULL;
    }
}

/* Écrit une chaîne (tronquée à n octets) dans win à la position (y, x). */
static void write_at(WINDOW *win, int y, int x, const char *s, int n) {
    if (!win || y < 0 || y >= STUB_MAX_LINES || x < 0 || !s) return;
    if (n < 0) n = (int)strlen(s);
    size_t slen = strlen(s);
    if (n > (int)slen) n = (int)slen;
    ensure_lines(win);
    size_t cur_len = win->_lines[y] ? strlen(win->_lines[y]) : 0;
    size_t needed = (size_t)(x + n + 1);
    if (needed > cur_len) {
        char *grown = realloc(win->_lines[y], needed);
        if (!grown) return;
        win->_lines[y] = grown;
        /* Remplir les trous avec des espaces. */
        for (size_t i = cur_len; i < (size_t)x; i++)
            win->_lines[y][i] = ' ';
        win->_lines[y][needed - 1] = '\0';
    }
    memcpy(win->_lines[y] + (size_t)x, s, (size_t)n);
}

/* ------------------------------------------------------------------ */
/* Initialisation / terminaison.                                      */
/* ------------------------------------------------------------------ */

int initscr(void) {
    log_stub_event("initscr");
    stdscr_stub = calloc(1, sizeof(WINDOW));
    if (!stdscr_stub) return ERR;
    stdscr_stub->_maxy = LINES;
    stdscr_stub->_maxx = COLS;
    stdscr = stdscr_stub;
    last_window = stdscr;
    return OK;
}

int endwin(void) {
    log_stub_event("endwin");
    free_lines(stdscr_stub);
    free(stdscr_stub);
    stdscr_stub = NULL;
    stdscr = NULL;
    return OK;
}

int refresh(void) {
    log_stub_event("refresh");
    return OK;
}
int doupdate(void) { return OK; }
int erase(void) {
    log_stub_event("erase");
    if (stdscr) free_lines(stdscr);
    return OK;
}
int clear(void) {
    log_stub_event("clear");
    return erase();
}

/* ------------------------------------------------------------------ */
/* Fenêtres.                                                          */
/* ------------------------------------------------------------------ */

WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x) {
    WINDOW *w = calloc(1, sizeof(WINDOW));
    if (!w) return NULL;
    w->_maxy = nlines;
    w->_maxx = ncols;
    w->_cury = 0;
    w->_curx = 0;
    last_window = w;
    return w;
}

int delwin(WINDOW *win) {
    if (win == stdscr) {
        stdscr = NULL;
    } else if (win == last_window) {
        last_window = NULL;
    }
    free_lines(win);
    free(win);
    return OK;
}

int werase(WINDOW *win) {
    if (win) free_lines(win);
    return OK;
}
int wnoutrefresh(WINDOW *win) {
    (void)win;
    return OK;
}
int wrefresh(WINDOW *win) {
    (void)win;
    return OK;
}

/* getmaxyx est une macro (déclarée dans le header). */

/* ------------------------------------------------------------------ */
/* Attributs.                                                         */
/* ------------------------------------------------------------------ */

int attron(int attrs) {
    (void)attrs;
    return OK;
}
int attroff(int attrs) {
    (void)attrs;
    return OK;
}
int attrset(int attrs) {
    (void)attrs;
    return OK;
}
int wattron(WINDOW *win, int attrs) {
    (void)win;
    (void)attrs;
    return OK;
}
int wattroff(WINDOW *win, int attrs) {
    (void)win;
    (void)attrs;
    return OK;
}
int wattrset(WINDOW *win, int attrs) {
    (void)win;
    (void)attrs;
    return OK;
}

/* ------------------------------------------------------------------ */
/* Dessin.                                                            */
/* ------------------------------------------------------------------ */

int box(WINDOW *win, int verch, int horch) {
    (void)win;
    (void)verch;
    (void)horch;
    return OK;
}
int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...) {
    if (!win) return ERR;
    va_list ap;
    va_start(ap, fmt);
    char buf[1024];
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return ERR;
    if (n > (int)sizeof buf - 1) n = (int)sizeof buf - 1;
    write_at(win, y, x, buf, n);
    return OK;
}
int mvwaddstr(WINDOW *win, int y, int x, const char *str) {
    if (!win || !str) return ERR;
    return mvwaddnstr(win, y, x, str, (int)strlen(str));
}
int mvwaddnstr(WINDOW *win, int y, int x, const char *str, int n) {
    if (!win || !str) return ERR;
    write_at(win, y, x, str, n);
    return OK;
}
int mvwhline(WINDOW *win, int y, int x, chtype c, int n) {
    (void)c;
    if (!win) return ERR;
    /* Remplit avec des espaces (le stub ne gère pas les caractères de traits). */
    char spaces[256];
    if (n > (int)sizeof spaces) n = (int)sizeof spaces;
    memset(spaces, ' ', (size_t)n);
    return mvwaddnstr(win, y, x, spaces, n);
}
int wmove(WINDOW *win, int y, int x) {
    if (!win) return ERR;
    win->_cury = y;
    win->_curx = x;
    return OK;
}
int waddnstr(WINDOW *win, const char *str, int n) {
    if (!win || !str) return ERR;
    return mvwaddnstr(win, win->_cury, win->_curx, str, n);
}

int waddstr(WINDOW *win, const char *str) {
    if (!win || !str) return ERR;
    return mvwaddnstr(win, win->_cury, win->_curx, str, (int)strlen(str));
}

int printw(const char *fmt, ...) {
    if (!stdscr) return ERR;
    va_list ap;
    va_start(ap, fmt);
    char buf[1024];
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return ERR;
    if (n > (int)sizeof buf - 1) n = (int)sizeof buf - 1;
    return mvwaddnstr(stdscr, stdscr->_cury, stdscr->_curx, buf, n);
}
int mvprintw(int y, int x, const char *fmt, ...) {
    if (!stdscr) return ERR;
    stdscr->_cury = y;
    stdscr->_curx = x;
    return printw(fmt);
}
int move(int y, int x) {
    if (!stdscr) return ERR;
    return wmove(stdscr, y, x);
}
int clrtoeol(void) {
    if (!stdscr) return ERR;
    /* À partir du curseur jusqu'à la fin de ligne, remplacer par des espaces. */
    if (stdscr->_lines && stdscr->_lines[stdscr->_cury]) {
        size_t len = strlen(stdscr->_lines[stdscr->_cury]);
        if ((size_t)stdscr->_curx < len) {
            memset(stdscr->_lines[stdscr->_cury] + (size_t)stdscr->_curx, ' ', len - (size_t)stdscr->_curx);
        }
    }
    return OK;
}

int timeout(int delay) {
    (void)delay;
    return OK;
}

int mvaddnstr(int y, int x, const char *str, int n) { return mvwaddnstr(stdscr, y, x, str, n); }

int mvaddstr(int y, int x, const char *str) {
    return mvwaddnstr(stdscr, y, x, str, str ? (int)strlen(str) : 0);
}

int mvhline(int y, int x, chtype c, int n) {
    (void)c;
    char spaces[256];
    if (n > (int)sizeof spaces) n = (int)sizeof spaces;
    memset(spaces, ' ', (size_t)n);
    return mvwaddnstr(stdscr, y, x, spaces, n);
}

/* ------------------------------------------------------------------ */
/* Souris.                                                            */
/* ------------------------------------------------------------------ */

int mousemask(unsigned long long newmask, void *oldmask) {
    (void)newmask;
    (void)oldmask;
    return OK;
}
int mouseinterval(int milliseconds) {
    (void)milliseconds;
    return OK;
}
int getmouse(MEVENT *event) {
    if (event) {
        event->bstate = stub_has_click ? BUTTON1_PRESSED : 0;
        event->x = stub_click_x;
        event->y = stub_click_y;
    }
    return stub_has_click ? OK : ERR;
}

int getch(void) {
    log_stub_event("getch");
    if (stub_getch_head == stub_getch_tail) return -1;
    int c = stub_getch_queue[stub_getch_head];
    stub_getch_head = (stub_getch_head + 1) % STUB_GETCH_QUEUE;
    return c;
}

/* ------------------------------------------------------------------ */
/* Couleurs.                                                          */
/* ------------------------------------------------------------------ */

int has_colors(void) { return 1; }
int start_color(void) { return OK; }
int init_pair(short pair, short f, short b) {
    (void)pair;
    (void)f;
    (void)b;
    return OK;
}
int use_default_colors(void) { return OK; }

/* ------------------------------------------------------------------ */
/* Curseur / terminal.                                                */
/* ------------------------------------------------------------------ */

int curs_set(int visibility) {
    (void)visibility;
    return OK;
}
int cbreak(void) { return OK; }
int noecho(void) { return OK; }
int keypad(WINDOW *win, int bf) {
    (void)win;
    (void)bf;
    return OK;
}

/* ------------------------------------------------------------------ */
/* Spécifique gedview.                                                */
/* ------------------------------------------------------------------ */

/* screen_colors_enabled est implémenté dans screen.c (lié explicitement aux tests qui en ont besoin). */
/* Prototypes des fonctions du stub.                                        */
/* ------------------------------------------------------------------ */

void ncurses_stub_reset(void) {
    stub_has_click = 0;
    stub_click_x = 0;
    stub_click_y = 0;
    stub_getch_head = 0;
    stub_getch_tail = 0;
    stub_event_count = 0;
    last_window = NULL;
    if (stdscr) free_lines(stdscr);
}

void ncurses_stub_set_size(int cols, int lines) {
    COLS = cols > 0 ? cols : 80;
    LINES = lines > 0 ? lines : 24;
    if (stdscr) {
        stdscr->_maxy = LINES;
        stdscr->_maxx = COLS;
    }
}

int ncurses_stub_has_click(void) { return stub_has_click; }

void ncurses_stub_simulate_click(int x, int y) {
    stub_has_click = 1;
    stub_click_x = x;
    stub_click_y = y;
}

void ncurses_stub_simulate_getch(int c) {
    int next = (stub_getch_tail + 1) % STUB_GETCH_QUEUE;
    if (next != stub_getch_head) {
        stub_getch_queue[stub_getch_tail] = c;
        stub_getch_tail = next;
    }
}

WINDOW *ncurses_stub_last_window(void) { return last_window; }

const char *ncurses_stub_stdscr_line(int y) {
    if (!stdscr || !stdscr->_lines || y < 0 || y >= STUB_MAX_LINES) return NULL;
    return stdscr->_lines[y] ? stdscr->_lines[y] : "";
}

/* Récupère le contenu affiché dans la fenêtre donnée à la ligne donnée (ou NULL si vide). */
const char *ncurses_stub_window_line(const WINDOW *win, int y) {
    if (!win || !win->_lines || y < 0 || y >= STUB_MAX_LINES) return NULL;
    return win->_lines[y] ? win->_lines[y] : "";
}

int ncurses_stub_stdscr_line_count(void) {
    if (!stdscr || !stdscr->_lines) return 0;
    int count = 0;
    for (int i = 0; i < STUB_MAX_LINES; i++)
        if (stdscr->_lines[i]) count++;
    return count;
}

/* Nombre d'appels ncurses enregistrés dans le journal d'ordre. */
int ncurses_stub_event_count(void) { return stub_event_count; }

/* Renvoie le nom de l'appel ncurses à l'indice donné, ou NULL si hors limites. */
const char *ncurses_stub_event_at(int index) {
    if (index < 0 || index >= stub_event_count) return NULL;
    return stub_events[index];
}

void ncurses_stub_stdscr_clear_captured(void) {
    if (stdscr) free_lines(stdscr);
}
