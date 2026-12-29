/* Chargement du GEDCOM et boucle d'interface d'une session GedView. */
#include "gedview/ui/session.h"

#include <stdio.h>

#include "gedview/i18n/i18n.h"

/* Charge et construit la base ; retourne 0 en cas d'erreur (fichier illisible, XREF dupliqué, pas
 * d'individu). */
int session_load(const char *gedcom_path, Node **root_out, Database *db, size_t *ignored_lines_out) {
    size_t ignored_lines = 0;
    Node *root = gedcom_parse_with_warnings(gedcom_path, &ignored_lines);
    if (!root) return 0;
    DbBuildResult build_result = db_build(db, root);
    if (build_result != DB_BUILD_OK) {
        const char *msg =
            (build_result == DB_BUILD_DUPLICATE_XREF) ? T(S_ERR_DB_BUILD_DUP) : T(S_ERR_DB_BUILD_OOM);
        fprintf(stderr, "gedview: %s: %s\n", gedcom_path, msg);
        db_destroy(db);
        gedcom_free(root);
        return 0;
    }
    if (!db->lists[K_INDI].count) {
        fputs(T(S_NOINDI), stderr);
        db_destroy(db);
        gedcom_free(root);
        return 0;
    }
    *root_out = root;
    *ignored_lines_out = ignored_lines;
    return 1;
}

/* Ouvre ncurses puis affiche le modal des lignes ignorées avant la boucle principale. */
int session_run(ScreenCtx *ctx, const Database *db, Nav *nav, Detail *detail, const InputHooks *hooks,
                const char *gedcom_path, size_t ignored_lines) {
    screen_open_notice(ctx, ignored_lines);
    Kind prev_kind = K_COUNT;
    int prev_focus = -1;
    do {
        if (nav->kind != prev_kind || nav->focus_detail != prev_focus) {
            screen_invalidate(ctx);
            prev_kind = nav->kind;
            prev_focus = nav->focus_detail;
        }
        const Node *cur = nav_current(nav, db);
        const Node *cit = nav_cit_current(nav, db);
        nav->gedcom_record = cit ? cit : cur;
        if (cur)
            detail_build(detail, db, nav->kind, cur);
        else
            detail->count = 0;
        nav_scroll(nav, db, detail, screen_page_size(ctx));
        screen_draw(ctx, db, nav, detail, gedcom_path);
    } while (input_handle_key(screen_getkey(ctx), db, nav, detail, hooks));
    screen_close(ctx);
    return 0;
}
