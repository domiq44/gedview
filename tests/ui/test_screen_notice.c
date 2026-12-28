/* Tests unitaires pour screen_notice.c via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"
#include "gedview/ui/screen.h"

static const char *MESSAGE = "Attention : fichier GEDCOM invalide";

static void init_screen(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
    start_color();
    init_pair(SCREEN_PAIR_STATUS, COLOR_WHITE, COLOR_BLUE);
}

static void finish_screen(void) {
    endwin();
    ncurses_stub_reset();
}

/* Vérifie que screen_notice affiche le message centré et invalide l'écran. */
static void screen_notice_displays_centered_message_and_invalidates(void) {
    // Given
    ScreenCtx ctx = {0};
    init_screen();
    ncurses_stub_simulate_getch('a');

    // When
    screen_notice(&ctx, MESSAGE);

    // Then : le message apparaît sur la ligne centrale (LINES / 2 = 12)
    const char *line = ncurses_stub_stdscr_line(LINES / 2);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, MESSAGE) != NULL, "message centré absent de la ligne");
    TEST_ASSERT_EQUAL_INT(1, ctx.invalid);

    finish_screen();
}

/* Vérifie que screen_notice recommence le placement après KEY_RESIZE. */
static void screen_notice_redraws_on_resize(void) {
    // Given
    ScreenCtx ctx = {0};
    init_screen();
    ncurses_stub_simulate_getch(KEY_RESIZE);
    ncurses_stub_simulate_getch('a');

    // When
    screen_notice(&ctx, MESSAGE);

    // Then : le message est affiché malgré le redimensionnement simulé
    const char *line = ncurses_stub_stdscr_line(LINES / 2);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(strstr(line, MESSAGE) != NULL, "message centré absent de la ligne");
    TEST_ASSERT_EQUAL_INT(1, ctx.invalid);

    finish_screen();
}

/* Vérifie que screen_open_notice initialise ncurses avant d'afficher le modal de warning. */
static void screen_open_notice_opens_ncurses_before_modal(void) {
    // Given
    ScreenCtx ctx = {0};
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('a');

    // When
    screen_open_notice(&ctx, 3);

    // Then : initscr est le premier appel ncurses, le modal est dessiné puis la touche est lue
    TEST_ASSERT_EQUAL_STRING("initscr", ncurses_stub_event_at(0));
    int first_getch = -1;
    for (int i = 0; i < ncurses_stub_event_count(); i++) {
        if (strcmp(ncurses_stub_event_at(i), "getch") == 0) {
            first_getch = i;
            break;
        }
    }
    TEST_ASSERT_NOT_EQUAL(-1, first_getch);
    int refresh_before_getch = 0;
    for (int i = 1; i < first_getch; i++) {
        if (strcmp(ncurses_stub_event_at(i), "refresh") == 0) refresh_before_getch = 1;
    }
    TEST_ASSERT_TRUE_MESSAGE(refresh_before_getch, "modal dessiné avant la lecture de la touche");
    const char *line = ncurses_stub_stdscr_line(LINES / 2);
    TEST_ASSERT_NOT_NULL(line);
    TEST_ASSERT_TRUE_MESSAGE(line != NULL && line[0] != '\0', "modal de warning absent de la ligne centrale");
    TEST_ASSERT_EQUAL_INT(1, ctx.invalid);

    endwin();
    ncurses_stub_reset();
}

/* Vérifie qu'aucun modal n'est affiché quand aucune ligne n'a été ignorée. */
static void screen_open_notice_skips_modal_without_ignored_lines(void) {
    // Given
    ScreenCtx ctx = {0};
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);

    // When
    screen_open_notice(&ctx, 0);

    // Then : ncurses est initialisé mais aucun message n'est dessiné ni attente posée
    TEST_ASSERT_NOT_NULL(stdscr);
    TEST_ASSERT_EQUAL_INT(0, ncurses_stub_stdscr_line_count());
    TEST_ASSERT_EQUAL_INT(0, ctx.invalid);
    TEST_ASSERT_EQUAL_STRING("initscr", ncurses_stub_event_at(0));

    endwin();
    ncurses_stub_reset();
}

/* Vérifie que screen_notice avec un message NULL n'affiche rien. */
static void screen_notice_null_message_prints_nothing(void) {
    // Given
    ScreenCtx ctx = {0};
    init_screen();
    ncurses_stub_simulate_getch('a');

    // When
    screen_notice(&ctx, NULL);

    // Then : aucune ligne n'est écrite sur stdscr
    TEST_ASSERT_EQUAL_INT(0, ncurses_stub_stdscr_line_count());
    TEST_ASSERT_EQUAL_INT(1, ctx.invalid);

    finish_screen();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(screen_notice_displays_centered_message_and_invalidates);
    RUN_TEST(screen_notice_redraws_on_resize);
    RUN_TEST(screen_notice_null_message_prints_nothing);
    RUN_TEST(screen_open_notice_opens_ncurses_before_modal);
    RUN_TEST(screen_open_notice_skips_modal_without_ignored_lines);
    return UNITY_END();
}
