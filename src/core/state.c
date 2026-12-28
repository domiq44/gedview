/* Fichier d'état « last-person » : une ligne « slot<tab>valeur<tab>chemin canonique » par valeur et par
 * fichier. */
#define _XOPEN_SOURCE 700
#include "gedview/core/state.h"
#include "gedview/core/alloc.h"

#include "gedview/ui/platform.h"

#ifdef _WIN32
#endif

#ifdef _WIN32
ssize_t gedview_getline(char **lineptr, size_t *n, FILE *stream) {
    if (!lineptr || !n || !stream) return -1;
    if (!*lineptr) {
        *n = 128;
        *lineptr = gedview_malloc(*n);
        if (!*lineptr) return -1;
    }
    size_t pos = 0;
    int c;
    while ((c = fgetc(stream)) != EOF) {
        if (pos + 1 >= *n) {
            size_t new_n = *n * 2;
            char *new_ptr = gedview_realloc(*lineptr, new_n);
            if (!new_ptr) return -1;
            *lineptr = new_ptr;
            *n = new_n;
        }
        (*lineptr)[pos++] = (char)c;
        if (c == '\n') break;
    }
    if (pos == 0 && c == EOF) return -1;
    (*lineptr)[pos] = '\0';
    return (ssize_t)pos;
}
#endif

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* Écrit dans out le chemin du fichier d'état ; retourne 0 si aucun dossier ne peut être déterminé. */
static int state_file(char *out, size_t sz) {
    const char *dir = getenv("GEDVIEW_STATE_DIR"), *xdg = getenv("XDG_STATE_HOME"),
               *home = GEDVIEW_GET_HOME();
    int n;
    if (dir && *dir)
        n = snprintf(out, sz, "%s/last-person", dir);
    else if (xdg && *xdg)
        n = snprintf(out, sz, "%s/gedview/last-person", xdg);
    else if (home && *home)
        n = snprintf(out, sz, "%s/.local/state/gedview/last-person", home);
    else
        return 0;
    return n > 0 && (size_t)n < sz;
}

/* Crée le dossier parent de file et ses ancêtres manquants ; les échecs se voient à l'ouverture du fichier.
 */
static void make_parents(char *file) {
    for (char *p = file + 1; *p; p++) {
        if (*p == '/' || *p == '\\') {
            char sep = *p;
            *p = 0;
            GEDVIEW_MKDIR(file);
            *p = sep;
        }
    }
}

/* Écrit dans key le chemin canonique de gedcom_path, ou le chemin tel quel s'il n'existe pas. */
static int state_key(const char *gedcom_path, char *key, size_t sz) {
    char resolved[GEDVIEW_PATH_MAX];
    const char *path = GEDVIEW_REALPATH(gedcom_path, resolved) ? resolved : gedcom_path;
    /* Normaliser les séparateurs Windows en forward slash pour la cohérence. */
    char normalized[GEDVIEW_PATH_MAX];
    size_t i;
    for (i = 0; i < GEDVIEW_PATH_MAX - 1 && path[i]; i++)
        normalized[i] = (char)((path[i] == '\\') ? '/' : path[i]);
    normalized[i] = 0;
    return !strpbrk(normalized, "\t\n") && snprintf(key, sz, "%s", normalized) < (int)sz;
}

/* Sépare une ligne « slot<tab>valeur<tab>chemin » en place ; retourne 1 et renseigne value et path si elle
 * est bien formée. */
static int split_line(char *line, char **value, char **path) {
    char *newline = strchr(line, '\n');
    if (newline) *newline = 0;
    char *first = strchr(line, '\t');
    char *second = first ? strchr(first + 1, '\t') : NULL;
    if (!second || first == line || second == first + 1) return 0;
    *first = *second = 0;
    *value = first + 1;
    *path = second + 1;
    return 1;
}

/* Recherche la valeur du slot pour gedcom_path dans le fichier d'état. */
int state_load(const char *gedcom_path, const char *slot, char *value, size_t sz) {
    char file[GEDVIEW_PATH_MAX], key[GEDVIEW_PATH_MAX];
    if (!state_file(file, sizeof file) || !state_key(gedcom_path, key, sizeof key)) return 0;
    FILE *in = fopen(file, "r");
    if (!in) return 0;

    int found = 0;
    char *line = NULL;
    size_t cap = 0;
    while (!found && GEDVIEW_GETLINE(&line, &cap, in) != -1) {
        char *stored, *path;
        if (split_line(line, &stored, &path) && !strcmp(line, slot) && !strcmp(path, key) &&
            strlen(stored) < sz) {
            snprintf(value, sz, "%s", stored);
            found = 1;
        }
    }
    free(line);
    fclose(in);
    return found;
}

/* Indique si text est non vide et ne contient ni tabulation ni saut de ligne. */
static int is_field(const char *text) { return text && *text && !strpbrk(text, "\t\n"); }

/* Réécrit le fichier d'état sans les anciennes entrées de key, puis ajoute les nouvelles. */
int state_save(const char *gedcom_path, const StateEntry *entries, int count) {
    char file[GEDVIEW_PATH_MAX], temp[GEDVIEW_PATH_MAX + 8], key[GEDVIEW_PATH_MAX];
    if (!state_file(file, sizeof file) || !state_key(gedcom_path, key, sizeof key)) return 0;
    for (int i = 0; i < count; i++)
        if (!is_field(entries[i].slot) || !is_field(entries[i].value)) return 0;
    make_parents(file);
    if (snprintf(temp, sizeof temp, "%s.tmp", file) >= (int)sizeof temp) return 0;
    FILE *out = fopen(temp, "w");
    if (!out) return 0;

    FILE *in = fopen(file, "r");
#ifndef _WIN32
    struct stat st;
    int have_stat = (in && stat(file, &st) == 0);
#else
    (void)0;
#endif
    char *line = NULL;
    size_t cap = 0;
    while (in && GEDVIEW_GETLINE(&line, &cap, in) != -1) {
        char *value, *path;
        int ok = split_line(line, &value, &path);
        if (ok && strcmp(path, key) != 0)
            fprintf(out, "%s\t%s\t%s\n", line, value, path);
        else if (!ok)
            fprintf(out, "%s\n", line);
    }
    free(line);
    if (in) fclose(in);

    int ok = 1;
    for (int i = 0; i < count; i++)
        ok = fprintf(out, "%s\t%s\t%s\n", entries[i].slot, entries[i].value, key) > 0 && ok;
    ok = fclose(out) == 0 && ok;
    if (!ok) {
        remove(temp);
        return 0;
    }
    int renamed = rename(temp, file);
#ifdef _WIN32
    if (renamed != 0) {
        remove(file);
        renamed = rename(temp, file);
    }
#endif
    if (renamed != 0) {
        remove(temp);
        return 0;
    }
#ifndef _WIN32
    if (have_stat) chmod(file, st.st_mode);
#endif
    return 1;
}
