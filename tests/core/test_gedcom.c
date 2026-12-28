/* Tests unitaires du parseur GEDCOM : structure d'arbre, parsing avec avertissements, libellés et XREF. */
#include "gedview/core/gedcom.h"
#include "gedview/core/alloc.h"
#include "support/fixtures.h"
#include "support/unity_support.h"

#include <stdio.h>
#include <string.h>

/* Handler de test qui enregistre l'opération ayant échoué. */
static const char *gedcom_last_failed_op = NULL;

static void gedcom_test_alloc_fail_handler(const char *operation) { gedcom_last_failed_op = operation; }

static void gedcom_reset_handler(void) {
    gedcom_last_failed_op = NULL;
    gedview_alloc_set_fail_next(0);
    gedview_set_alloc_handler(NULL);
}

/* Vérifie que le parseur retourne NULL si le fichier demandé n'existe pas. */
static void parse_returns_null_when_file_does_not_exist(void) {
    // Given
    const char *path = "/nonexistent/dir/file.ged";
    size_t ignored_lines = 99;

    // When
    Node *root = gedcom_parse_with_warnings(path, &ignored_lines);

    // Then
    TEST_ASSERT_NULL(root);
    TEST_ASSERT_EQUAL_INT(0, (int)ignored_lines);
}

/* Vérifie qu'une erreur de lecture après ouverture du chemin retourne NULL. */
static void parse_returns_null_when_reading_a_directory_fails(void) {
    // Given
    const char *path = fx_tempdir();

    // When
    Node *root = gedcom_parse(path);

    // Then
    TEST_ASSERT_NULL(root);
}

/* Vérifie que les enregistrements de niveau zéro sont rattachés à une racine fictive. */
static void parse_returns_pseudo_root_above_level_zero_records(void) {
    // Given
    const char *text = "0 HEAD\n0 TRLR\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_INT(-1, root->level);
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
    TEST_ASSERT_EQUAL_STRING("TRLR", root->child->next->tag);
}

/* Vérifie que la dernière ligne est parsée même si elle ne se termine pas par LF. */
static void parse_reads_a_final_line_without_a_newline(void) {
    // Given
    const char *text = "0 HEAD";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
}

/* Vérifie que le parseur sépare correctement XREF, tag et valeur. */
static void parse_reads_xref_tag_and_value(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 NAME Jean Pierre/DUPONT/\n";

    // When
    Node *root = fx_parse(text);

    // Then
    const Node *indi = root->child;
    TEST_ASSERT_EQUAL_STRING("@I1@", indi->xref);
    TEST_ASSERT_EQUAL_STRING("INDI", indi->tag);
    TEST_ASSERT_EQUAL_STRING("", indi->value);
    TEST_ASSERT_EQUAL_STRING("Jean Pierre/DUPONT/", indi->child->value);
}

/* Vérifie qu'un enregistrement sans identifiant conserve un XREF vide. */
static void parse_leaves_xref_empty_when_record_has_none(void) {
    // Given
    const char *text = "0 HEAD\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("", root->child->xref);
}

/* Vérifie que chaque ligne de niveau inférieur est attachée à son parent direct. */
static void parse_attaches_sublevels_to_their_parent(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 BIRT\n2 DATE 1 JAN 1900\n";

    // When
    Node *root = fx_parse(text);

    // Then
    const Node *birt = root->child->child;
    const Node *date = birt->child;
    TEST_ASSERT_EQUAL_STRING("BIRT", birt->tag);
    TEST_ASSERT_EQUAL_STRING("DATE", date->tag);
    TEST_ASSERT_EQUAL_STRING("1 JAN 1900", date->value);
    TEST_ASSERT_TRUE(date->parent == birt);
}

/* Vérifie que les enfants d'un même parent gardent leur ordre dans le fichier. */
static void parse_keeps_siblings_in_file_order(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 NAME A\n1 SEX M\n1 BIRT\n";

    // When
    Node *root = fx_parse(text);

    // Then
    const Node *indi = root->child;
    TEST_ASSERT_EQUAL_STRING("NAME", indi->child->tag);
    TEST_ASSERT_EQUAL_STRING("SEX", indi->child->next->tag);
    TEST_ASSERT_EQUAL_STRING("BIRT", indi->last->tag);
}

/* Vérifie qu'après une branche profonde le parseur reprend le parent de niveau inférieur. */
static void parse_returns_to_shallower_level_after_a_deep_branch(void) {
    // Given
    const char *text = "0 @I1@ INDI\n1 BIRT\n2 DATE 1900\n1 DEAT\n";

    // When
    Node *root = fx_parse(text);

    // Then
    const Node *indi = root->child;
    TEST_ASSERT_EQUAL_STRING("DEAT", indi->child->next->tag);
    TEST_ASSERT_TRUE(indi->child->next->parent == indi);
}

/* Vérifie qu'une ligne CONC prolonge la valeur par concaténation directe. */
static void parse_merges_conc_line_into_parent_value_without_separator(void) {
    // Given
    const char *text = "0 @N1@ NOTE Hello \n1 CONC world\n";

    // When
    Node *root = fx_parse(text);

    // Then
    const Node *note = root->child;
    TEST_ASSERT_EQUAL_STRING("Hello world", note->value);
    TEST_ASSERT_NULL(note->child);
}

/* Vérifie que chaque ligne CONT prolonge la valeur après un retour à la ligne. */
static void parse_merges_cont_line_into_parent_value_with_newline(void) {
    // Given
    const char *text = "0 @N1@ NOTE first\n1 CONT second\n1 CONT third\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("first\nsecond\nthird", root->child->value);
}

/* Vérifie que le BOM UTF-8 initial ne fait pas échouer la lecture du premier tag. */
static void parse_ignores_utf8_byte_order_mark(void) {
    // Given
    const char *text = "\xEF\xBB\xBF"
                       "0 HEAD\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_NOT_NULL(root->child);
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
}

/* Vérifie qu'un BOM tronqué à un seul octet ne lit pas hors des limites du tampon. */
static void parse_ignores_short_byte_order_mark_without_crash(void) {
    // Given
    const char *text = "\xEF"
                       "0 HEAD\n";

    // When
    Node *root = fx_parse(text);

    // Then : l'octet isolé n'est pas un chiffre, la ligne est ignorée sans crash
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_NULL(root->child);
}

/* Vérifie qu'un BOM tronqué à deux octets ne lit pas hors des limites du tampon. */
static void parse_ignores_two_byte_byte_order_mark_without_crash(void) {
    // Given
    const char *text = "\xEF\xBB"
                       "0 HEAD\n";

    // When
    Node *root = fx_parse(text);

    // Then : les deux octets isolés ne forment pas un chiffre, la ligne est ignorée
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_NULL(root->child);
}

/* Vérifie que les fins de ligne CRLF ne sont pas conservées dans les valeurs. */
static void parse_strips_windows_line_endings(void) {
    // Given
    const char *text = "0 @I1@ INDI\r\n1 NAME Jean\r\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("Jean", root->child->child->value);
}

/* Vérifie qu'une valeur dépassant le tampon initial est lue intégralement. */
static void parse_preserves_values_longer_than_the_initial_line_buffer(void) {
    // Given
    char text[5024];
    const char *prefix = "0 @N1@ NOTE ";
    size_t prefix_len = strlen(prefix);
    memcpy(text, prefix, prefix_len);
    memset(text + prefix_len, 'x', 5000);
    text[prefix_len + 5000] = '\n';
    text[prefix_len + 5001] = 0;

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_INT(5000, (int)strlen(root->child->value));
    TEST_ASSERT_EQUAL_INT('x', root->child->value[4999]);
}

/* Vérifie que les lignes non GEDCOM sont ignorées sans interrompre le parsing. */
static void parse_skips_lines_that_do_not_start_with_a_level(void) {
    // Given
    const char *text = "garbage\n\n0 HEAD\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
    TEST_ASSERT_NULL(root->child->next);
}

/* Vérifie que le parseur compte chaque ligne ignorée tout en conservant les lignes valides. */
static void parse_reports_the_number_of_ignored_lines(void) {
    // Given
    const char *dir = fx_tempdir();
    const char *filename = "warnings.ged";
    fx_write(dir, filename, "garbage\n0 HEAD\n2 DATE orphan\n");
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, filename);
    size_t ignored_lines = 99;

    // When
    Node *root = gedcom_parse_with_warnings(path, &ignored_lines);
    fx_track_root(root);

    // Then
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_EQUAL_INT(2, (int)ignored_lines);
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
}

/* Vérifie que le parseur retourne NULL quand la première allocation échoue (lecture impossible). */
static void parse_returns_null_on_allocation_failure(void) {
    // Given
    const char *dir = fx_tempdir();
    const char *filename = "oom.ged";
    fx_write(dir, filename, "0 HEAD\n");
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, filename);

    gedcom_reset_handler();
    gedview_set_alloc_handler(gedcom_test_alloc_fail_handler);
    gedview_alloc_set_fail_next(1);

    // When
    size_t ignored = 0;
    Node *root = gedcom_parse_with_warnings(path, &ignored);

    // Then
    TEST_ASSERT_NULL(root);
    TEST_ASSERT_EQUAL_STRING("malloc", gedcom_last_failed_op);

    gedcom_reset_handler();
}

/* Vérifie que les caractères de contrôle sont neutralisés dans les valeurs parsées (régression). */
static void parse_sanitizes_control_characters_in_values(void) {
    // Given
    char path[256];
    snprintf(path, sizeof path, "%s/ctrl.ged", fx_tempdir());
    FILE *f = fopen(path, "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs("0 @I1@ INDI\n1 NAME A"
          "\x1f"
          "B\n",
          f);
    fclose(f);

    // When
    Node *root = gedcom_parse(path);
    TEST_ASSERT_NOT_NULL(root);

    // Then
    Node *indi = root->child;
    TEST_ASSERT_NOT_NULL(indi);
    Node *name = indi->child;
    TEST_ASSERT_NOT_NULL(name);
    TEST_ASSERT_NULL(strchr(name->value, '\x1f'));

    gedcom_free(root);
}

/* Vérifie qu'une ligne en UTF-8 invalide est ignorée et comptée (régression). */
static void parse_ignores_invalid_utf8_lines(void) {
    // Given
    char path[256];
    snprintf(path, sizeof path, "%s/badutf8.ged", fx_tempdir());
    FILE *f = fopen(path, "wb");
    TEST_ASSERT_NOT_NULL(f);
    fputs("0 @I1@ INDI\n", f);
    fputs("1 NAME A", f);
    fputc(0xC3, f);
    fputc((char)0x28, f);
    fputs("B\n", f);
    fclose(f);
    size_t ignored = 0;

    // When
    Node *root = gedcom_parse_with_warnings(path, &ignored);

    // Then
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_TRUE(ignored >= 1);
    gedcom_free(root);
}

/* Vérifie que le destructeur accepte une racine NULL sans effet. */
static void gedcom_free_accepts_a_null_root(void) {
    // Given
    Node *root = NULL;

    // When
    gedcom_free(root);

    // Then
    TEST_ASSERT_NULL(root);
}

/* Vérifie que le destructeur parcourt aussi les enfants de la racine parsée. */
static void gedcom_free_releases_a_parsed_tree(void) {
    // Given
    Node *root = fx_parse("0 @I1@ INDI\n1 NAME Ada/LOVELACE/\n2 GIVN Ada\n");
    TEST_ASSERT_NOT_NULL(root->child->child->child);

    // When
    fx_free_root(root);

    // Then
    // L'appel doit parcourir l'arbre sans erreur.
}

/* Vérifie qu'une ligne contenant un niveau mais aucun tag est ignorée. */
static void parse_skips_a_line_without_a_tag(void) {
    // Given
    const char *text = "0\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_NULL(root->child);
}

/* Vérifie qu'une ligne orpheline est ignorée lorsque son niveau parent manque. */
static void parse_skips_lines_whose_parent_level_is_missing(void) {
    // Given
    const char *text = "0 HEAD\n2 DATE orphan\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_NULL(root->child->child);
}

/* Vérifie qu'un sous-niveau reste orphelin après une ligne parent sans tag. */
static void parse_ignores_a_deeper_line_after_a_malformed_parent_line(void) {
    // Given
    const char *dir = fx_tempdir();
    const char *filename = "stale-parent.ged";
    fx_write(dir, filename, "0 HEAD\n1\n2 DATE orphan\n");
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, filename);
    size_t ignored_lines = 0;

    // When
    Node *root = gedcom_parse_with_warnings(path, &ignored_lines);
    fx_track_root(root);

    // Then
    TEST_ASSERT_NOT_NULL(root);
    TEST_ASSERT_NOT_NULL(root->child);
    TEST_ASSERT_NULL(root->child->child);
    TEST_ASSERT_EQUAL_INT(2, (int)ignored_lines);
}

/* Vérifie qu'un niveau supérieur à la profondeur prise en charge est ignoré. */
static void parse_skips_levels_beyond_the_supported_depth(void) {
    // Given
    const char *text = "0 HEAD\n99 DEEP x\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_NULL(root->child->child);
}

/* Vérifie qu'un fichier GEDCOM dépassant la taille maximale est rejeté. */
static void parse_returns_null_when_file_exceeds_max_size(void) {
    // Given : un fichier de ~17 Mo (au-dessus de MAX_GEDCOM_BYTES = 16 Mo)
    const char *dir = fx_tempdir();
    const char *filename = "too_large.ged";
    char path[512];
    snprintf(path, sizeof path, "%s/%s", dir, filename);
    FILE *f = fopen(path, "w");
    TEST_ASSERT_NOT_NULL(f);
    const char *line = "0 @I1@ INDI\n1 NAME Test/Test/\n";
    size_t total = 0;
    while (total < (size_t)17 * 1024 * 1024) {
        fputs(line, f);
        total += strlen(line);
    }
    fclose(f);
    size_t ignored_lines = 0;

    // When
    Node *root = gedcom_parse_with_warnings(path, &ignored_lines);

    // Then
    TEST_ASSERT_NULL(root);
}

/* Vérifie que les espaces précédant le numéro de niveau sont acceptés. */
static void parse_ignores_spaces_before_the_level(void) {
    // Given
    const char *text = "   0 HEAD\n  1 SOUR app\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("HEAD", root->child->tag);
    TEST_ASSERT_EQUAL_STRING("app", root->child->child->value);
}

/* Vérifie que plusieurs espaces entre le XREF et le tag sont acceptés. */
static void parse_accepts_several_spaces_between_the_xref_and_the_tag(void) {
    // Given
    const char *text = "0 @I1@   INDI\n";

    // When
    Node *root = fx_parse(text);

    // Then
    TEST_ASSERT_EQUAL_STRING("@I1@", root->child->xref);
    TEST_ASSERT_EQUAL_STRING("INDI", root->child->tag);
}

/* Vérifie que node_sub retourne le premier enfant correspondant au tag demandé. */
static void node_sub_returns_first_child_with_the_tag(void) {
    // Given
    Node *root = fx_parse("0 @I1@ INDI\n1 NOTE one\n1 NAME A\n1 NOTE two\n");
    const Node *indi = root->child;

    // When
    const Node *note = node_sub(indi, "NOTE");

    // Then
    TEST_ASSERT_NOT_NULL(note);
    TEST_ASSERT_EQUAL_STRING("one", note->value);
}

/* Vérifie que node_sub retourne NULL quand aucun enfant direct ne porte ce tag. */
static void node_sub_returns_null_when_no_child_has_the_tag(void) {
    // Given
    Node *root = fx_parse("0 @I1@ INDI\n1 NAME A\n");

    // When
    const Node *sex = node_sub(root->child, "SEX");

    // Then
    TEST_ASSERT_NULL(sex);
}

/* Vérifie que node_sub ne recherche pas dans les petits-enfants du nœud. */
static void node_sub_does_not_look_into_grandchildren(void) {
    // Given
    Node *root = fx_parse("0 @I1@ INDI\n1 BIRT\n2 DATE 1900\n");

    // When
    const Node *date = node_sub(root->child, "DATE");

    // Then
    TEST_ASSERT_NULL(date);
}

/* Vérifie qu'une valeur encadrée par arobase est reconnue comme référence. */
static void is_ref_accepts_a_value_between_at_signs(void) {
    // Given
    const char *value = "@I12@";

    // When
    int result = gedcom_is_ref(value);

    // Then
    TEST_ASSERT_TRUE(result);
}

/* Vérifie qu'un texte ordinaire n'est pas reconnu comme référence GEDCOM. */
static void is_ref_rejects_plain_text(void) {
    // Given
    const char *value = "Jean";

    // When
    int result = gedcom_is_ref(value);

    // Then
    TEST_ASSERT_FALSE(result);
}

/* Vérifie que la paire d'arobases vide n'est pas une référence valide. */
static void is_ref_rejects_empty_pair_of_at_signs(void) {
    // Given
    const char *value = "@@";

    // When
    int result = gedcom_is_ref(value);

    // Then
    TEST_ASSERT_FALSE(result);
}

/* Vérifie qu'une référence avec arobase initial échappé est rejetée. */
static void is_ref_rejects_escaped_at_sign_prefix(void) {
    // Given
    const char *value = "@@mail@";

    // When
    int result = gedcom_is_ref(value);

    // Then
    TEST_ASSERT_FALSE(result);
}

/* Vérifie qu'une valeur sans arobase final n'est pas reconnue comme référence. */
static void is_ref_rejects_value_without_closing_at_sign(void) {
    // Given
    const char *value = "@I1";

    // When
    int result = gedcom_is_ref(value);

    // Then
    TEST_ASSERT_FALSE(result);
}

/* Lance les scénarios du module. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(parse_returns_null_when_file_does_not_exist);
    RUN_TEST(parse_returns_null_when_reading_a_directory_fails);
    RUN_TEST(parse_returns_pseudo_root_above_level_zero_records);
    RUN_TEST(parse_reads_a_final_line_without_a_newline);
    RUN_TEST(parse_reads_xref_tag_and_value);
    RUN_TEST(parse_leaves_xref_empty_when_record_has_none);
    RUN_TEST(parse_attaches_sublevels_to_their_parent);
    RUN_TEST(parse_keeps_siblings_in_file_order);
    RUN_TEST(parse_returns_to_shallower_level_after_a_deep_branch);
    RUN_TEST(parse_merges_conc_line_into_parent_value_without_separator);
    RUN_TEST(parse_merges_cont_line_into_parent_value_with_newline);
    RUN_TEST(parse_ignores_utf8_byte_order_mark);
    RUN_TEST(parse_ignores_short_byte_order_mark_without_crash);
    RUN_TEST(parse_ignores_two_byte_byte_order_mark_without_crash);
    RUN_TEST(parse_strips_windows_line_endings);
    RUN_TEST(parse_preserves_values_longer_than_the_initial_line_buffer);
    RUN_TEST(parse_returns_null_on_allocation_failure);
    RUN_TEST(parse_skips_lines_that_do_not_start_with_a_level);
    RUN_TEST(parse_reports_the_number_of_ignored_lines);
    RUN_TEST(parse_ignores_a_deeper_line_after_a_malformed_parent_line);
    RUN_TEST(parse_sanitizes_control_characters_in_values);
    RUN_TEST(parse_ignores_invalid_utf8_lines);
    RUN_TEST(gedcom_free_accepts_a_null_root);
    RUN_TEST(gedcom_free_releases_a_parsed_tree);
    RUN_TEST(parse_skips_a_line_without_a_tag);
    RUN_TEST(parse_skips_lines_whose_parent_level_is_missing);
    RUN_TEST(parse_skips_levels_beyond_the_supported_depth);
    RUN_TEST(parse_returns_null_when_file_exceeds_max_size);
    RUN_TEST(parse_ignores_spaces_before_the_level);
    RUN_TEST(parse_accepts_several_spaces_between_the_xref_and_the_tag);
    RUN_TEST(node_sub_returns_first_child_with_the_tag);
    RUN_TEST(node_sub_returns_null_when_no_child_has_the_tag);
    RUN_TEST(node_sub_does_not_look_into_grandchildren);
    RUN_TEST(is_ref_accepts_a_value_between_at_signs);
    RUN_TEST(is_ref_rejects_plain_text);
    RUN_TEST(is_ref_rejects_empty_pair_of_at_signs);
    RUN_TEST(is_ref_rejects_escaped_at_sign_prefix);
    RUN_TEST(is_ref_rejects_value_without_closing_at_sign);
    return UNITY_END();
}
