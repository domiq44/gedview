/* Wrappers d'allocation mémoire avec gestion d'erreur centralisée. */
#include "gedview/core/alloc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Handler par défaut : affiche l'erreur et retourne NULL pour laisser
 * l'appelant gérer la dégradation (plutôt que de terminer le processus). */
static void default_alloc_fail_handler(const char *operation) { perror(operation); }

/* Handler courant (remplaçable via gedview_set_alloc_handler). */
static alloc_fail_handler_t alloc_fail_handler = default_alloc_fail_handler;

/* Nombre d'appels d'allocation restants avant forçage d'échec (<= 0 = désactivé). */
static int alloc_fail_remaining = 0;

/* Appelle le handler courant et retourne NULL. */
static void *alloc_fail(const char *operation) {
    if (alloc_fail_handler) alloc_fail_handler(operation);
    return NULL;
}

/* Décremente le compteur de forçage et retourne 1 si l'allocation doit échouer. */
static int should_fail(void) {
    if (alloc_fail_remaining > 0) {
        alloc_fail_remaining--;
        return 1;
    }
    return 0;
}

void *gedview_malloc(size_t size) {
    if (should_fail()) return alloc_fail("malloc");
    void *p = malloc(size ? size : 1);
    if (!p) return alloc_fail("malloc");
    return p;
}

void *gedview_calloc(size_t count, size_t size) {
    if (should_fail()) return alloc_fail("calloc");
    void *p = calloc(count ? count : 1, size ? size : 1);
    if (!p) return alloc_fail("calloc");
    return p;
}

void *gedview_realloc(void *ptr, size_t size) {
    if (should_fail()) return alloc_fail("realloc");
    void *p = realloc(ptr, size ? size : 1);
    if (!p) return alloc_fail("realloc");
    return p;
}

char *gedview_strdup(const char *s) {
    const char *src = s ? s : "";
    size_t len = strlen(src) + 1;
    char *p = gedview_malloc(len);
    if (!p) return NULL;
    memcpy(p, src, len);
    return p;
}

char *gedview_strndup(const char *s, size_t n) {
    if (!s) return gedview_strdup("");
    size_t len = strlen(s);
    if (len > n) len = n;
    char *p = gedview_malloc(len + 1);
    if (!p) return NULL;
    memcpy(p, s, len);
    p[len] = '\0';
    return p;
}

alloc_fail_handler_t gedview_set_alloc_handler(alloc_fail_handler_t handler) {
    alloc_fail_handler_t previous = alloc_fail_handler;
    alloc_fail_handler = handler ? handler : default_alloc_fail_handler;
    return previous;
}

void gedview_free(void *ptr) { free(ptr); }

void gedview_alloc_set_fail_next(int count) { alloc_fail_remaining = count > 0 ? count : 0; }
