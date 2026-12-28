/* Tests des wrappers d'allocation mémoire et du handler d'échec. */
#include <stdio.h>
#include <string.h>

#include "support/fixtures.h"
#include "support/unity_support.h"

#include "gedview/core/alloc.h"

/* Handler de test qui enregistre l'opération ayant échoué. */
static const char *last_failed_op = NULL;

static void test_alloc_fail_handler(const char *operation) { last_failed_op = operation; }

static void reset_handler(void) {
    last_failed_op = NULL;
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que les wrappers allouent et retournent une mémoire valide. */
static void alloc_wrappers_return_valid_memory(void) {
    // Given
    reset_handler();

    // When
    int *p = gedview_malloc(sizeof(int));
    int *c = gedview_calloc(4, sizeof(int));
    char *s = gedview_strdup("hello");
    char *sn = gedview_strndup("world", 2);

    // Then
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_NOT_NULL(c);
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_NOT_NULL(sn);
    TEST_ASSERT_EQUAL_STRING("hello", s);
    TEST_ASSERT_EQUAL_STRING("wo", sn);
    TEST_ASSERT_EQUAL_INT(0, c[0]);
    TEST_ASSERT_EQUAL_INT(0, c[3]);

    gedview_free(p);
    gedview_free(c);
    gedview_free(s);
    gedview_free(sn);
}

/* Vérifie que gedview_strdup(NULL) retourne une chaîne vide non NULL. */
static void alloc_strdup_null_returns_empty_string(void) {
    // Given
    reset_handler();

    // When
    char *s = gedview_strdup(NULL);

    // Then
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL_STRING("", s);
    gedview_free(s);
}

/* Vérifie que le handler est appelé et que l'allocation retourne NULL en cas d'échec forcé. */
static void alloc_malloc_failure_calls_handler_and_returns_null(void) {
    // Given
    reset_handler();
    gedview_set_alloc_handler(test_alloc_fail_handler);
    gedview_alloc_set_fail_next(1);

    // When
    void *p = gedview_malloc(100);

    // Then
    TEST_ASSERT_NULL(p);
    TEST_ASSERT_EQUAL_STRING("malloc", last_failed_op);
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que le handler est appelé et que calloc retourne NULL en cas d'échec forcé. */
static void alloc_calloc_failure_calls_handler_and_returns_null(void) {
    // Given
    reset_handler();
    gedview_set_alloc_handler(test_alloc_fail_handler);
    gedview_alloc_set_fail_next(1);

    // When
    void *p = gedview_calloc(10, 100);

    // Then
    TEST_ASSERT_NULL(p);
    TEST_ASSERT_EQUAL_STRING("calloc", last_failed_op);
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que le handler est appelé et que realloc retourne NULL en cas d'échec forcé. */
static void alloc_realloc_failure_calls_handler_and_returns_null(void) {
    // Given
    reset_handler();
    gedview_set_alloc_handler(test_alloc_fail_handler);
    void *p = gedview_malloc(10);
    TEST_ASSERT_NOT_NULL(p);
    gedview_alloc_set_fail_next(1);

    // When
    void *grown = gedview_realloc(p, 1000);

    // Then
    TEST_ASSERT_NULL(grown);
    TEST_ASSERT_EQUAL_STRING("realloc", last_failed_op);
    /* p doit rester valide (realloc échoué ne libère pas l'original) */
    gedview_free(p);
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que le handler est appelé et que strdup retourne NULL en cas d'échec forcé. */
static void alloc_strdup_failure_calls_handler_and_returns_null(void) {
    // Given
    reset_handler();
    gedview_set_alloc_handler(test_alloc_fail_handler);
    gedview_alloc_set_fail_next(1);

    // When
    char *s = gedview_strdup("test");

    // Then
    TEST_ASSERT_NULL(s);
    TEST_ASSERT_EQUAL_STRING("malloc", last_failed_op);
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que gedview_set_alloc_handler retourne l'ancien handler et permet de restaurer le défaut. */
static void alloc_set_handler_returns_previous_and_can_restore_default(void) {
    // Given
    reset_handler();

    // When
    alloc_fail_handler_t previous = gedview_set_alloc_handler(test_alloc_fail_handler);
    alloc_fail_handler_t restored = gedview_set_alloc_handler(NULL);

    // Then : previous était le défaut (inaccessible car static), restored est test_alloc_fail_handler
    TEST_ASSERT_NOT_NULL(previous);
    TEST_ASSERT_EQUAL_PTR(test_alloc_fail_handler, restored);
}

/* Vérifie que gedview_alloc_set_fail_next(0) désactive le forçage d'échec. */
static void alloc_set_fail_next_zero_disables_forced_failure(void) {
    // Given
    reset_handler();
    gedview_set_alloc_handler(test_alloc_fail_handler);
    gedview_alloc_set_fail_next(3);
    gedview_malloc(1);              /* consomme le premier échec */
    gedview_malloc(1);              /* consomme le deuxième échec */
    gedview_alloc_set_fail_next(0); /* désactive le reste */
    last_failed_op = NULL;

    // When
    void *p = gedview_malloc(100);

    // Then
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_EQUAL_STRING(NULL, last_failed_op);
    gedview_free(p);
    gedview_set_alloc_handler(NULL);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(alloc_wrappers_return_valid_memory);
    RUN_TEST(alloc_strdup_null_returns_empty_string);
    RUN_TEST(alloc_malloc_failure_calls_handler_and_returns_null);
    RUN_TEST(alloc_calloc_failure_calls_handler_and_returns_null);
    RUN_TEST(alloc_realloc_failure_calls_handler_and_returns_null);
    RUN_TEST(alloc_strdup_failure_calls_handler_and_returns_null);
    RUN_TEST(alloc_set_handler_returns_previous_and_can_restore_default);
    RUN_TEST(alloc_set_fail_next_zero_disables_forced_failure);
    return UNITY_END();
}
