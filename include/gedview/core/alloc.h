/* Wrappers d'allocation mémoire avec gestion d'erreur centralisée.
 * En cas d'échec d'allocation, un handler est appelé ; par défaut il affiche
 * une erreur via perror et termine le processus. Le handler peut être remplacé
 * (notamment dans les tests) pour intercepter l'échec sans quitter le processus.
 */

#ifndef ALLOC_H
#define ALLOC_H

#include <stddef.h>

/* Signature du handler appelé en cas d'échec d'allocation. */
typedef void (*alloc_fail_handler_t)(const char *operation);

/* Alloue size octets ; appelle le handler en cas d'échec. */
void *gedview_malloc(size_t size);

/* Alloue et initialise à zéro count blocs de size octets. */
void *gedview_calloc(size_t count, size_t size);

/* Réalloue ptr à size octets. */
void *gedview_realloc(void *ptr, size_t size);

/* Duplique la chaîne s (NULL traité comme chaîne vide). */
char *gedview_strdup(const char *s);

/* Duplique au plus n octets de la chaîne s. */
char *gedview_strndup(const char *s, size_t n);

/* Libère un pointeur alloué par les wrappers gedview_*. */
void gedview_free(void *ptr);

/* Remplace le handler d'échec d'allocation. Retourne l'ancien handler. */
alloc_fail_handler_t gedview_set_alloc_handler(alloc_fail_handler_t handler);

/* Force le prochain appel d'allocation à échouer (retourner NULL et appeler le handler).
 * Utile pour les tests de non-régression sur les chemins d'erreur. Valeur <= 0 désactive. */
void gedview_alloc_set_fail_next(int count);

#endif /* ALLOC_H */
