/* Utilitaires d'entrée/sortie : lecture de ligne dans un tampon extensible. */

#ifndef IO_H
#define IO_H

#include <stdio.h>
#include <stddef.h>

/* Lit une ligne complète depuis f dans un tampon réutilisable qui grandit selon sa
   taille. La ligne lue inclut le '\n' terminal s'il est présent. Retourne 1 si une
   ligne a été lue, 0 en fin de fichier, -1 en cas d'erreur (échec d'allocation ou
   dépassement de capacité). Si line_len n'est pas NULL, reçoit la longueur de la
   ligne (sans le NUL terminateur). La taille initiale du tampon est initial_cap
   octets. */
int gedview_read_line(FILE *f, char **buf, size_t *cap, size_t initial_cap, size_t *line_len);

#endif
