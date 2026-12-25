#ifndef NCURSES_STUB_H
#define NCURSES_STUB_H

/* Stub ncurses minimal pour les tests d'interface.
 * Remplace les appels ncurses réels par des doubles sans terminal.
 * À inclure AVANT <ncurses.h> via l'ordre des -I dans CMakeLists.txt. */

#include <stddef.h>
#include <stdarg.h>

/* Constantes ncurses simulées. */
#define OK 1
#define ERR (-1)
#define BUTTON1_PRESSED 1ULL
#define TRUE 1
#define FALSE 0

#define A_NORMAL 0
#define A_BOLD (1 << 0)
#define A_UNDERLINE (1 << 1)
#define A_REVERSE (1 << 2)

#define COLOR_BLACK 0
#define COLOR_RED 1
#define COLOR_GREEN 2
#define COLOR_YELLOW 3
#define COLOR_BLUE 4
#define COLOR_MAGENTA 5
#define COLOR_CYAN 6
#define COLOR_WHITE 7

#define COLOR_PAIR(p) ((p) << 8)

#define KEY_UP 0x1000
#define KEY_DOWN 0x1001
#define KEY_LEFT 0x1002
#define KEY_RIGHT 0x1003
#define KEY_HOME 0x1004
#define KEY_END 0x1005
#define KEY_PPAGE 0x1006
#define KEY_NPAGE 0x1007
#define KEY_ENTER 0x1008
#define KEY_BACKSPACE 0x1009
#define KEY_F(n) (0x1100 + (n))
#define KEY_MOUSE 0x100A
#define KEY_RESIZE 0x100B

/* chtype et MEVENT simulés. */
typedef unsigned long chtype;
typedef struct {
    unsigned long long bstate;
    int x, y, z;
} MEVENT;

/* Fenêtre simulée. */
typedef struct WINDOW {
    int _cury, _curx;
    int _maxy, _maxx;
    int _attrs;
    char **_lines; /* lignes du contenu, indexées par y */
} WINDOW;

#define getyx(win, y, x) ((y) = (win)->_cury, (x) = (win)->_curx)

/* Variables globales simulées. */
extern int COLS;
extern int LINES;
extern int COLORS;
extern int COLOR_PAIRS;

/* Contexte d'affichage gedview (défini dans ui/screen.h). */
struct ScreenCtx;

/* stdscr simulé (fenêtre principale du terminal). */
extern WINDOW *stdscr;

/* Stub de screen_colors_enabled (vraie implémentation dans screen.c, non liée aux tests). */
int screen_colors_enabled(const struct ScreenCtx *ctx);

/* Prototypes des fonctions du stub. */
int initscr(void);
int endwin(void);
int refresh(void);
int doupdate(void);
int erase(void);
int clear(void);

WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x);
int delwin(WINDOW *win);
int werase(WINDOW *win);
int wnoutrefresh(WINDOW *win);
int wrefresh(WINDOW *win);
/* getmaxyx est une macro dans ncurses ; on la redéfinit ici pour le stub. */
#define getmaxyx(win, y, x)                                                                                  \
    do {                                                                                                     \
        if (win) {                                                                                           \
            (y) = (win)->_maxy;                                                                              \
            (x) = (win)->_maxx;                                                                              \
        } else {                                                                                             \
            (y) = LINES;                                                                                     \
            (x) = COLS;                                                                                      \
        }                                                                                                    \
    } while (0)

int attron(int attrs);
int attroff(int attrs);
int attrset(int attrs);
int wattron(WINDOW *win, int attrs);
int wattroff(WINDOW *win, int attrs);
int wattrset(WINDOW *win, int attrs);

int box(WINDOW *win, int verch, int horch);
int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...);
int mvwaddstr(WINDOW *win, int y, int x, const char *str);
int mvwaddnstr(WINDOW *win, int y, int x, const char *str, int n);
int mvwhline(WINDOW *win, int y, int x, chtype c, int n);
int wmove(WINDOW *win, int y, int x);
int waddnstr(WINDOW *win, const char *str, int n);
int waddstr(WINDOW *win, const char *str);

/* printw / mvprintw opèrent sur stdscr. */
int printw(const char *fmt, ...);
int mvprintw(int y, int x, const char *fmt, ...);
int move(int y, int x);
int clrtoeol(void);
int getch(void);
int mvaddnstr(int y, int x, const char *str, int n);
int mvaddstr(int y, int x, const char *str);
int mvhline(int y, int x, chtype c, int n);
int timeout(int delay);

/* Simulation de getch pour les tests. Le prochain appel à getch retourne c. */
void ncurses_stub_simulate_getch(int c);
int ncurses_stub_has_click(void);

int mousemask(unsigned long long newmask, void *oldmask);
int mouseinterval(int milliseconds);
int getmouse(MEVENT *event);

int has_colors(void);
int start_color(void);
int init_pair(short pair, short f, short b);
int use_default_colors(void);

int curs_set(int visibility);
int cbreak(void);
int noecho(void);
int keypad(WINDOW *win, int bf);

/* État du stub pour les tests. */
void ncurses_stub_reset(void);
void ncurses_stub_set_size(int cols, int lines);
void ncurses_stub_simulate_click(int x, int y);
WINDOW *ncurses_stub_last_window(void);

/* Récupère le contenu affiché sur stdscr à la ligne donnée (ou NULL si vide). */
const char *ncurses_stub_stdscr_line(int y);

/* Récupère le contenu affiché dans la fenêtre donnée à la ligne donnée (ou NULL si vide). */
const char *ncurses_stub_window_line(const WINDOW *win, int y);

/* Nombre de lignes non vides sur stdscr. */
int ncurses_stub_stdscr_line_count(void);

/* Vide le contenu capturé de stdscr. */
void ncurses_stub_stdscr_clear_captured(void);

/* Journal des appels ncurses, pour vérifier l'ordre d'initialisation. */
int ncurses_stub_event_count(void);
const char *ncurses_stub_event_at(int index);

#endif /* NCURSES_STUB_H */
