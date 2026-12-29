/* Lit et valide les catalogues de traduction (.lang). */
#include "gedview/i18n/catalog.h"

#include "gedview/ui/platform.h"

#include "gedview/core/alloc.h"
#include "gedview/core/io.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* `fmt` : conversion printf attendue ('d' accepte jusqu'à deux %d, 's' une chaîne, 0 aucune).
   Protège des formats forgés. */
static const struct {
    const char *name;
    char fmt;
} KEYS[NSTR] = {
    [S_NONAME] = {"NONAME", 0},
    [S_T_INDI] = {"T_INDI", 'd'},
    [S_T_FAM] = {"T_FAM", 'd'},
    [S_T_SRC] = {"T_SRC", 'd'},
    [S_T_REPO] = {"T_REPO", 'd'},
    [S_T_OBJ] = {"T_OBJ", 'd'},
    [S_T_NOTE] = {"T_NOTE", 'd'},
    [S_T_CITA] = {"T_CITA", 'd'},
    [S_DETAIL] = {"DETAIL", 0},
    [S_GEDCOM] = {"GEDCOM", 0},
    [S_SEARCH] = {"SEARCH", 's'},
    [S_STATUS] = {"STATUS", 0},
    [S_SMALLSCREEN] = {"SMALLSCREEN", 0},
    [S_USAGE] = {"USAGE", 's'},
    [S_NOINDI] = {"NOINDI", 0},
    [S_PARSE_WARNINGS] = {"PARSE_WARNINGS", 's'},
    [S_BLANK] = {"BLANK", 0},
    [S_H_TITLE] = {"H_TITLE", 0},
    [S_H_FOOTER] = {"H_FOOTER", 'd'},
    [S_H_VIEWS] = {"H_VIEWS", 0},
    [S_H_I] = {"H_I", 0},
    [S_H_F] = {"H_F", 0},
    [S_H_S] = {"H_S", 0},
    [S_H_R] = {"H_R", 0},
    [S_H_M] = {"H_M", 0},
    [S_H_N] = {"H_N", 0},
    [S_H_CITA] = {"H_CITA", 0},
    [S_H_NAV] = {"H_NAV", 0},
    [S_H_UPDOWN] = {"H_UPDOWN", 0},
    [S_H_PAGE] = {"H_PAGE", 0},
    [S_H_HOME] = {"H_HOME", 0},
    [S_H_TAB] = {"H_TAB", 0},
    [S_H_ENTER] = {"H_ENTER", 0},
    [S_H_SEARCHT] = {"H_SEARCHT", 0},
    [S_H_SEARCH] = {"H_SEARCH", 0},
    [S_H_SEARCHX] = {"H_SEARCHX", 0},
    [S_H_SEARCHR] = {"H_SEARCHR", 0},
    [S_H_MISC] = {"H_MISC", 0},
    [S_H_HELP] = {"H_HELP", 0},
    [S_H_LANG] = {"H_LANG", 0},
    [S_H_QUIT] = {"H_QUIT", 0},
    [S_H_BACK] = {"H_BACK", 0},
    [S_H_HISTORY] = {"H_HISTORY", 0},
    [S_H_COLOR] = {"H_COLOR", 0},
    [S_H_REDRAW] = {"H_REDRAW", 0},
    [S_H_FILTER] = {"H_FILTER", 0},
    [S_FILTER] = {"FILTER", 0},
    [S_FILTER_BTN] = {"FILTER_BTN", 0},
    [S_LIST_FILTERED] = {"LIST_FILTERED", 0},
    [S_LIST_PAGE] = {"LIST_PAGE", 'd'},
    [S_CITA_PAGE] = {"CITA_PAGE", 's'},
    [S_ERR_DB_BUILD] = {"ERR_DB_BUILD", 0},
    [S_ERR_DB_BUILD_OOM] = {"ERR_DB_BUILD_OOM", 0},
    [S_ERR_DB_BUILD_DUP] = {"ERR_DB_BUILD_DUP", 0},
    [S_T_TREE] = {"T_TREE", 0},
    [S_STATUS_TREE] = {"STATUS_TREE", 0},
    [S_STATUS_FILTER] = {"STATUS_FILTER", 0},
    [S_H_TREE] = {"H_TREE", 0},
    [S_T_CHILDREN] = {"T_CHILDREN", 0},
    [S_T_RELATIVES] = {"T_RELATIVES", 0},
    [S_REL_PARENTS] = {"REL_PARENTS", 0},
    [S_REL_SIBLINGS] = {"REL_SIBLINGS", 0},
    [S_REL_HALF_SIBLINGS] = {"REL_HALF_SIBLINGS", 0},
    [S_REL_SPOUSES] = {"REL_SPOUSES", 0},
    [S_REL_CHILDREN] = {"REL_CHILDREN", 0},
    [S_H_RELATIVES] = {"H_RELATIVES", 0},
};

/* Duplique une valeur de catalogue. Retourne NULL en cas d'échec d'allocation. */
static char *xstrdup(const char *s) { return gedview_strdup(s); }

/* Décode en place les échappements documentés du format .lang. */
static void unescape(char *s) {
    char *w = s;
    for (const char *r = s; *r; r++) {
        if (*r == '\\' && r[1] == 'n') {
            *w++ = '\n';
            r++;
        } else if (*r == '\\' && r[1] == '\\') {
            *w++ = '\\';
            r++;
        } else {
            *w++ = *r;
        }
    }
    *w = 0;
}

/* Accepte les pourcentages littéraux et exactement `expected` conversions du type `fmt`
   ('d' ou 's'). Gère les flags, largeur, précision et modificateurs de longueur. */
static int valid_format(const char *v, char fmt, int expected) {
    int count = 0;
    for (const char *p = v; *p; p++) {
        if (*p != '%') continue;
        if (p[1] == '%') {
            p++;
            continue;
        }
        if (!fmt) return 0;
        const char *q = p + 1;
        /* flags */
        while (*q == '-' || *q == '+' || *q == ' ' || *q == '#' || *q == '0')
            q++;
        /* largeur */
        if (*q == '*')
            q++;
        else
            while (*q >= '0' && *q <= '9')
                q++;
        /* précision */
        if (*q == '.') {
            q++;
            if (*q == '*')
                q++;
            else
                while (*q >= '0' && *q <= '9')
                    q++;
        }
        /* modificateurs de longueur */
        while (*q == 'h' || *q == 'l' || *q == 'L' || *q == 'z' || *q == 't' || *q == 'j')
            q++;
        if (*q != fmt) return 0;
        count++;
        p = q;
    }
    return count == expected;
}

/* Remplace une clé connue ou ajoute un libellé de tag ; ignore les entrées invalides/inconnues. */
static void set_entry(Catalog *c, const char *key, const char *value) {
    if (!strncmp(key, "TAG.", 4)) {
        if (c->ntags < MAX_TAGS && strlen(key + 4) < sizeof c->tags[0].tag) {
            snprintf(c->tags[c->ntags].tag, sizeof c->tags[0].tag, "%s", key + 4);
            char *label = xstrdup(value);
            if (!label) return;
            c->tags[c->ntags].label = label;
            c->ntags++;
        }
        return;
    }
    for (int i = 0; i < NSTR; i++)
        if (!strcmp(key, KEYS[i].name)) {
            int expected = (KEYS[i].fmt == 'd')   ? (strcmp(KEYS[i].name, "H_FOOTER") == 0 ? 4 : 2)
                           : (KEYS[i].fmt == 's') ? 1
                                                  : 0;
            if (valid_format(value, KEYS[i].fmt, expected)) {
                char *dup = xstrdup(value);
                if (!dup) return;
                free(c->msg[i]);
                c->msg[i] = dup;
                return;
            }
        }
}

/* Libère les messages et libellés détenus par c puis remet toutes ses entrées à zéro. */
void catalog_clear(Catalog *c) {
    for (int i = 0; i < NSTR; i++)
        free(c->msg[i]);
    for (int i = 0; i < c->ntags; i++)
        free(c->tags[i].label);
    memset(c, 0, sizeof *c);
}

/* Charge les lignes CLE=valeur, décode leurs échappements et laisse les clés absentes intactes. */
void catalog_load(Catalog *c, const char *dir, const char *code) {
    char path[GEDVIEW_PATH_MAX + 64];
    snprintf(path, sizeof path, "%s/%s.lang", dir, code);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char *line = NULL;
    size_t cap = 0;
    int read_ret;
    while ((read_ret = gedview_read_line(f, &line, &cap, 256, NULL)) > 0) {
        char *eol = strpbrk(line, "\r\n");
        if (eol) *eol = 0;
        char *eq = strchr(line, '=');
        if (line[0] == '#' || !eq) continue;
        *eq = 0;
        unescape(eq + 1);
        set_entry(c, line, eq + 1);
    }
    if (read_ret < 0) {
        free(line);
        fclose(f);
        return;
    }
    free(line);
    fclose(f);
}

/* Retourne le message indexé par id sans transférer sa propriété. */
const char *catalog_msg(const Catalog *c, int id) { return c->msg[id]; }

/* Recherche un libellé de tag dans les entrées du catalogue. */
const char *catalog_tag(const Catalog *c, const char *tag) {
    for (int i = 0; i < c->ntags; i++)
        if (!strcmp(c->tags[i].tag, tag)) return c->tags[i].label;
    return NULL;
}

/* Retourne le nom sérialisé de la clé associée à id. */
const char *catalog_key_name(int id) { return KEYS[id].name; }
