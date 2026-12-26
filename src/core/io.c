/* Utilitaires d'entrée/sortie : lecture de ligne dans un tampon extensible. */
#include "gedview/core/io.h"

#include "gedview/core/alloc.h"

#include <errno.h>

/* Lit une ligne complète depuis f dans un tampon réutilisable qui grandit selon sa
   taille. La ligne lue inclut le '\n' terminal s'il est présent. Retourne 1 si une
   ligne a été lue, 0 en fin de fichier ou en cas d'échec d'allocation. Si line_len
   n'est pas NULL, reçoit la longueur de la ligne (sans le NUL terminateur). La
   taille initiale du tampon est initial_cap octets. */
int gedview_read_line(FILE *f, char **buf, size_t *cap, size_t initial_cap, size_t *line_len) {
    size_t len = 0;
    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (!*cap || len >= *cap - 1) {
            size_t next = *cap ? *cap * 2 : initial_cap;
            if (next <= *cap) {
                errno = ENOMEM;
                return -1;
            }
            char *grown = gedview_realloc(*buf, next);
            if (!grown) return -1;
            *buf = grown;
            *cap = next;
        }
        (*buf)[len++] = (char)ch;
        if (ch == '\n') break;
    }
    if (!len && ch == EOF) return 0;
    (*buf)[len] = 0;
    if (line_len) *line_len = len;
    return 1;
}
