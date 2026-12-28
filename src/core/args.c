/* Parsing des arguments de la ligne de commande gedview. */
#include "gedview/core/args.h"

#include <string.h>

int gedview_parse_args(int argc, char **argv, const char **forced, const char **gedcom_path) {
    const char *f = NULL;
    if (argc == 4 && argv[1] && !strcmp(argv[1], "-l")) {
        f = argv[2];
        argv += 2;
        argc -= 2;
    }
    if (forced) *forced = f;
    if (argc != 2 || !argv[1]) {
        if (gedcom_path) *gedcom_path = NULL;
        return 1;
    }
    if (gedcom_path) *gedcom_path = argv[1];
    return 0;
}
