/* Point d'entrée gedview [-l CODE] fichier.ged : initialise, exécute la boucle et libère les ressources. */
#include <locale.h>
#include <stdio.h>
#include <string.h>

#include "gedview/core/gedcom.h"
#include "gedview/core/database.h"
#include "gedview/i18n/i18n.h"
#include "gedview/ui/external.h"
#include "gedview/ui/help.h"
#include "gedview/ui/input.h"
#include "gedview/ui/screen.h"
#include "gedview/ui/session.h"
#include "gedview/ui/treeview.h"
#include "gedview/view/detail.h"
#include "gedview/view/nav.h"
#include "gedview/view/session.h"

/* Point d'entrée gedview [-l CODE] fichier.ged : initialise, exécute la boucle et libère les ressources. */
int main(int argc, char **argv);

/* Exécute la boucle principale : dessin, détail, scroll, saisie jusqu'à la touche de sortie. */

static int wrapped_page_size(void *ud) { return screen_page_size((ScreenCtx *)ud); }

static int wrapped_prompt(void *ud, char *buf, size_t sz) { return screen_prompt((ScreenCtx *)ud, buf, sz); }

static void wrapped_help(void *ud) { help_show((ScreenCtx *)ud); }

static void wrapped_open_external(void *ud, const char *target, LineLinkKind kind, const char *gedcom_path) {
    (void)ud;
    external_open(target, kind, gedcom_path);
}

static void wrapped_toggle_colors(void *ud) { screen_toggle_colors((ScreenCtx *)ud); }
static void wrapped_redraw(void *ud) { screen_invalidate((ScreenCtx *)ud); }

static int wrapped_mouse_pick(void *ud) {
    return treeview_pick(ud);
}

int main(int argc, char **argv) {
    const char *forced = NULL;
    if (argc == 4 && !strcmp(argv[1], "-l")) {
        forced = argv[2];
        argv += 2;
        argc -= 2;
    }
    lang_init(forced);
    if (argc != 2) {
        fprintf(stderr, T(S_USAGE), argv[0]);
        return 1;
    }
    setlocale(LC_ALL, "");

    const char *gedcom_path = argv[1];
    Node *root = NULL;
    Database db;
    size_t ignored_lines = 0;
    ScreenCtx *ctx = screen_ctx_create();
    if (!ctx) return 1;
    if (!session_load(gedcom_path, &root, &db, &ignored_lines)) {
        screen_ctx_destroy(ctx);
        return 1;
    }

    Nav nav;
    nav_init(&nav);
    session_restore(&nav, &db, gedcom_path);
    Detail detail = {0};
    const InputHooks hooks = {
        ctx,         wrapped_page_size,     wrapped_prompt,     wrapped_help, wrapped_open_external,
        gedcom_path, wrapped_toggle_colors, wrapped_redraw, wrapped_mouse_pick,
    };

    int rc = session_run(ctx, &db, &nav, &detail, &hooks, gedcom_path, ignored_lines);

    session_save(&nav, &db, gedcom_path);
    nav_destroy(&nav);
    detail_destroy(&detail);
    db_destroy(&db);
    gedcom_free(root);
    screen_ctx_destroy(ctx);
    return rc;
}
