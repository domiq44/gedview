/* Support des tests Unity : hooks setUp/tearDown et pont tl_fail. */
#include "unity_support.h"

#include <stdarg.h>
#include <stdio.h>

/* Hooks par défaut appelés par Unity autour de chaque scénario. */
void setUp(void) {}
void tearDown(void) {}

/* Pont vers l'échec Unity : conserve l'ancien tl_fail(file, line, fmt, ...). */
void tl_fail(const char *file, int line, const char *fmt, ...) {
    (void)file;
    (void)line;
    char msg[192];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    TEST_FAIL_MESSAGE(msg);
}
