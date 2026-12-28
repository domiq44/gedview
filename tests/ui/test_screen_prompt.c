/* Tests unitaires pour screen_prompt.c via le stub ncurses. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"
#include "support/ncurses_stub.h"

#include "gedview/i18n/i18n.h"
#include "gedview/ui/screen.h"

/* Saisit une chaîne caractère par caractère puis termine par la touche donnée. */
static void simulate_typing(const char *text, int final_key) {
    for (size_t i = 0; text && text[i]; i++)
        ncurses_stub_simulate_getch((int)(unsigned char)text[i]);
    ncurses_stub_simulate_getch(final_key);
}

static void init_screen(void) {
    lang_init("en");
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

/* Vérifie que screen_prompt saisit du texte et retourne 1 sur Entrée. */
static void screen_prompt_returns_one_on_enter_and_fills_buf(void) {
    // Given
    ScreenCtx ctx = {0};
    char buf[64] = {0};
    init_screen();
    simulate_typing("carol", '\n');

    // When
    int result = screen_prompt(&ctx, buf, sizeof buf);

    // Then
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_STRING("carol", buf);

    finish_screen();
}

/* Vérifie que screen_prompt retourne 0 sur annulation (Échap). */
static void screen_prompt_returns_zero_on_escape(void) {
    // Given
    ScreenCtx ctx = {0};
    char buf[64] = "pré-rempli";
    init_screen();
    ncurses_stub_simulate_getch(27); /* Échap */

    // When
    int result = screen_prompt(&ctx, buf, sizeof buf);

    // Then
    TEST_ASSERT_EQUAL_INT(0, result);

    finish_screen();
}

/* Vérifie que screen_prompt gère le retour arrière (backspace). */
static void screen_prompt_handles_backspace(void) {
    // Given
    ScreenCtx ctx = {0};
    char buf[64] = {0};
    init_screen();
    simulate_typing("abc", KEY_BACKSPACE);
    ncurses_stub_simulate_getch('\n');

    // When
    int result = screen_prompt(&ctx, buf, sizeof buf);

    // Then
    TEST_ASSERT_EQUAL_INT(1, result);
    TEST_ASSERT_EQUAL_STRING("ab", buf);

    finish_screen();
}

/* Vérifie que screen_prompt retourne 0 si buf est NULL ou sz invalide. */
static void screen_prompt_invalid_arguments_return_zero(void) {
    // Given
    ScreenCtx ctx = {0};
    char buf[1] = {0};
    init_screen();

    // When / Then
    TEST_ASSERT_EQUAL_INT(0, screen_prompt(&ctx, NULL, 10));
    TEST_ASSERT_EQUAL_INT(0, screen_prompt(&ctx, buf, 0));

    finish_screen();
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(screen_prompt_returns_one_on_enter_and_fills_buf);
    RUN_TEST(screen_prompt_returns_zero_on_escape);
    RUN_TEST(screen_prompt_handles_backspace);
    RUN_TEST(screen_prompt_invalid_arguments_return_zero);
    return UNITY_END();
}
