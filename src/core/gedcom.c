/* Parse le format ligne GEDCOM en arbre et centralise la propriété des chaînes et nœuds. */
#include "gedview/core/gedcom.h"

#include "gedview/core/alloc.h"
#include "gedview/core/io.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LEVEL 62
/* Taille maximale admissible pour un fichier GEDCOM (évite l'épuisement mémoire). */
#define MAX_GEDCOM_BYTES ((size_t)16 * 1024 * 1024)

/* Vérifie qu'une chaîne est de l'UTF-8 valide (RFC 3629, sans surrogats ni sur-longues). */
static int is_valid_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0x80) {
            p++;
            continue;
        }
        size_t len;
        if ((*p & 0xE0) == 0xC0)
            len = 2;
        else if ((*p & 0xF0) == 0xE0)
            len = 3;
        else if ((*p & 0xF8) == 0xF0)
            len = 4;
        else
            return 0;
        for (size_t i = 1; i < len; i++)
            if ((p[i] & 0xC0) != 0x80) return 0;
        if (len == 2 && (*p & 0x1E) == 0) return 0;
        if (len == 3) {
            if (*p == 0xE0 && (p[1] & 0x20) == 0) return 0;
            if (*p == 0xED && (p[1] & 0x20)) return 0;
        }
        if (len == 4) {
            if (*p == 0xF0 && (p[1] & 0x30) == 0) return 0;
            if (*p > 0xF4) return 0;
            if (*p == 0xF4 && (p[1] & 0x30)) return 0;
        }
        p += len;
    }
    return 1;
}

/* Duplique une chaîne, en remplaçant NULL par une chaîne vide et en arrêtant en cas d'échec mémoire. */
static char *xstrdup(const char *s) { return gedview_strdup(s); }

/* Remplace les caractères de contrôle (sauf tabulation et saut de ligne) par un espace,
   pour éviter l'injection de séquences terminal dans les valeurs affichées. */
static void sanitize_ctrl(char *s) {
    if (!s) return;
    for (char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if ((c < 0x20 && c != '\t' && c != '\n') || c == 0x7F) *p = ' ';
    }
}

/* Alloue un nœud indépendant de ses parents et duplique ses champs textuels. */
static Node *new_node(int level, const char *xref, const char *tag, const char *value) {
    Node *n = gedview_calloc(1, sizeof *n);
    if (!n) return NULL;
    n->level = level;
    n->xref = xstrdup(xref);
    n->tag = xstrdup(tag);
    n->value = xstrdup(value);
    if (!n->xref || !n->tag || !n->value) {
        gedview_free(n->xref);
        gedview_free(n->tag);
        gedview_free(n->value);
        gedview_free(n);
        return NULL;
    }
    sanitize_ctrl(n->xref);
    sanitize_ctrl(n->tag);
    sanitize_ctrl(n->value);
    return n;
}

/* Rattache c à la fin de la liste des enfants de p en maintenant parent et last. */
static void add_child(Node *p, Node *c) {
    c->parent = p;
    if (p->last)
        p->last->next = c;
    else
        p->child = c;
    p->last = c;
}

/* Ajoute s à la valeur de n, avec un saut de ligne lorsque newline est vrai.
   Retourne 1 en cas de succès, 0 si l'allocation échoue (la valeur est alors inchangée). */
static int append_value(Node *n, const char *s, int newline) {
    size_t a = strlen(n->value), b = strlen(s);
    char *grown = gedview_realloc(n->value, a + b + 2);
    if (!grown) return 0;
    n->value = grown;
    if (newline) n->value[a++] = '\n';
    memcpy(n->value + a, s, b + 1);
    sanitize_ctrl(n->value + a);
    return 1;
}

/* Libère récursivement une chaîne de frères et chacun de leurs sous-arbres. */
static void free_tree(Node *n) {
    while (n) {
        Node *next = n->next;
        free_tree(n->child);
        gedview_free(n->xref);
        gedview_free(n->tag);
        gedview_free(n->value);
        gedview_free(n);
        n = next;
    }
}

/* Point d'entrée public du destructeur de l'arbre GEDCOM. */
void gedcom_free(Node *root) { free_tree(root); }

/* Signale une ligne écartée et incrémente le compteur facultatif. */
static void warn_line(const char *path, size_t line_number, const char *reason, size_t *ignored_lines) {
    if (ignored_lines) (*ignored_lines)++;
    fprintf(stderr, "%s:%zu: %s\n", path, line_number, reason);
}

/* Lit les lignes, reconstitue la hiérarchie et retourne NULL si l'accès au fichier échoue. */
Node *gedcom_parse_with_warnings(const char *path, size_t *ignored_lines) {
    if (ignored_lines) *ignored_lines = 0;
    FILE *f = fopen(path, "r");
    if (!f) {
        perror(path);
        return NULL;
    }
    Node *root = gedview_malloc(sizeof *root);
    if (!root) {
        fclose(f);
        return NULL;
    }
    root->level = -1;
    root->xref = gedview_strdup("");
    root->tag = gedview_strdup("ROOT");
    root->value = gedview_strdup("");
    root->parent = root->child = root->last = root->next = NULL;
    if (!root->xref || !root->tag || !root->value) {
        gedcom_free(root);
        fclose(f);
        return NULL;
    }
    Node *stack[MAX_LEVEL + 2];
    for (int i = 0; i < MAX_LEVEL + 2; i++)
        stack[i] = NULL;
    stack[0] = root;
    char *buf = NULL;
    size_t cap = 0;
    size_t line_number = 0;
    size_t line_len = 0;
    size_t bytes_read = 0;
    int read_ret;
    while ((read_ret = gedview_read_line(f, &buf, &cap, 4096, &line_len)) > 0) {
        bytes_read += line_len;
        if (bytes_read > MAX_GEDCOM_BYTES) {
            warn_line(path, line_number, "GEDCOM file too large", ignored_lines);
            gedcom_free(root);
            gedview_free(buf);
            fclose(f);
            return NULL;
        }
        line_number++;
        size_t eol = 0;
        while (eol < line_len && buf[eol] != '\r' && buf[eol] != '\n')
            eol++;
        buf[eol] = 0;
        char *p = buf;
        if (line_len >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
            (unsigned char)p[2] == 0xBF)
            p += 3;
        while (*p == ' ')
            p++;
        if (!*p) continue;
        if (!is_valid_utf8(p)) {
            warn_line(path, line_number, "ignoring line with invalid UTF-8", ignored_lines);
            continue;
        }
        if (*p < '0' || *p > '9') {
            warn_line(path, line_number, "ignoring malformed GEDCOM line", ignored_lines);
            continue;
        }
        errno = 0;
        char *level_end;
        long parsed_level = strtol(p, &level_end, 10);
        if (errno == ERANGE || parsed_level > MAX_LEVEL || (*level_end && *level_end != ' ')) {
            warn_line(path, line_number, "ignoring invalid GEDCOM level", ignored_lines);
            continue;
        }
        int level = (int)parsed_level;
        p = level_end;
        while (*p == ' ')
            p++;
        const char *xref = "";
        if (*p == '@') {
            xref = p;
            while (*p && *p != ' ')
                p++;
            if (*p) *p++ = 0;
        }
        while (*p == ' ')
            p++;
        const char *tag = p;
        while (*p && *p != ' ')
            p++;
        if (p == tag) {
            warn_line(path, line_number, "ignoring GEDCOM line without a tag", ignored_lines);
            continue;
        }
        if (*p) *p++ = 0;
        const char *value = p;

        if (!stack[level]) {
            warn_line(path, line_number, "ignoring GEDCOM line with a missing parent level", ignored_lines);
            continue;
        }
        if (level > 0 && (!strcmp(tag, "CONC") || !strcmp(tag, "CONT"))) {
            if (!append_value(stack[level], value, tag[3] == 'T')) {
                warn_line(path, line_number, "ignoring GEDCOM line (allocation failure)", ignored_lines);
            }
            continue;
        }
        Node *n = new_node(level, xref, tag, value);
        if (!n) {
            warn_line(path, line_number, "ignoring GEDCOM line (allocation failure)", ignored_lines);
            continue;
        }
        add_child(stack[level], n);
        stack[level + 1] = n;
        for (int i = level + 2; i < MAX_LEVEL + 2; i++)
            stack[i] = NULL;
    }
    if (read_ret < 0) {
        fprintf(stderr, "%s: read error\n", path);
        gedcom_free(root);
        gedview_free(buf);
        fclose(f);
        return NULL;
    }
    int read_error = ferror(f);
    gedview_free(buf);
    if (fclose(f) != 0) read_error = 1;
    if (read_error) {
        fprintf(stderr, "%s: read error\n", path);
        gedcom_free(root);
        return NULL;
    }
    return root;
}

/* Variante du parseur qui ne demande pas le nombre de lignes ignorées. */
Node *gedcom_parse(const char *path) { return gedcom_parse_with_warnings(path, NULL); }

/* Retourne le premier enfant direct dont le tag correspond exactement à tag. */
Node *node_sub(const Node *n, const char *tag) {
    for (Node *c = n->child; c; c = c->next)
        if (!strcmp(c->tag, tag)) return c;
    return NULL;
}

/* Reconnaît la forme minimale d'une référence XREF sans consulter la base. */
int gedcom_is_ref(const char *v) {
    size_t l = strlen(v);
    return l > 2 && v[0] == '@' && v[l - 1] == '@' && v[1] != '@';
}
