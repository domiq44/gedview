# AGENTS.md — tests unitaires et d'intégration

Consignes pour écrire et maintenir les tests de ce projet. Le framework de tests unitaires est [Unity]
(<https://github.com/ThrowTheSwitch/Unity>), vendoré dans `vendor/unity/` (version 2.7.2, sans add-on
Unity Fixture ni tracker mémoire maison : les fuites sont détectées par `cmake --build build --target sanitize` via LSan).

## Commandes

| Commande | Rôle |
| --- | --- |
| `cmake --build build --target run_tests` | compile et lance tous les tests (code de sortie ≠ 0 si un test échoue) |
| `cmake -B build-cov -DENABLE_COVERAGE=ON && cmake --build build-cov --target coverage` | lance les tests instrumentés (`build-cov/`) et produit les données gcov ; pour un tableau récapitulatif, utiliser gcovr/lcov |
| `cmake -B build-asan -DENABLE_SANITIZE=ON && cmake --build build-asan --target sanitize` | lance les tests avec AddressSanitizer, LeakSanitizer et UndefinedBehaviorSanitizer (`build-asan/`) |
| `cmake --build build --target lint` | `clang-tidy` sur `src/` et `tests/` (règles dans `.clang-tidy`) |
| `cmake --build build --target cppcheck` | `cppcheck` sur `src/` et `tests/` |
| `cmake --build build --target format` / `cmake --build build --target format-check` | `clang-format` sur `src/` et `tests/` |
| `cmake --build build --target check-tools` | vérifie que les outils (gcc, gcov, ncursesw, cppcheck, clang-format, clang-tidy) sont installés |
| `cmake --build build --target install-desktop` / `cmake --build build --target uninstall-desktop` | installent/retirent le programme et l'entrée de menu de l'utilisateur (`APPDIR`, `DESKTOP_DIR` ; tester avec des dossiers dans `/tmp`, jamais dans le `$HOME` réel) |
| `cmake --build build --target install-velocitty` / `cmake --build build --target uninstall-velocitty` | installent/retirent le programme avec une entrée de menu lancée dans `velocitty` |

Les cibles vérifient elles-mêmes la présence de leur outil. Si un outil manque, ne pas contourner la vérification :
l'indiquer à l'utilisateur avec la commande d'installation affichée.

Les tests se lancent **depuis la racine du projet** (certains lisent `gedcom-test.ged` et `lang/`). Avant de
terminer un travail : `cmake --build build --target run_tests`, `cmake --build build --target lint`, `cmake --build build --target cppcheck`, `cmake --build build --target format-check` et `cmake --build build --target sanitize` doivent
passer. La cible de sanitizers nécessite un compilateur compatible avec `-fsanitize=address,undefined`.

## Documentation

La documentation du projet doit être maintenue à jour en permanence et refléter fidèlement le comportement courant.
Toute modification du code ou du comportement utilisateur impose la mise à jour des documents concernés dans le même
changement :

- `README.md` : fonctionnalités, touches, cibles de CMake, prérequis, arborescence de `src/` et `tests/`,
  procédure d'ajout d'un type d'enregistrement ou d'une langue ;
- `AGENTS.md` : commandes, conventions de test, points d'attention ;
- l'aide intégrée (`lang/*.lang`, clés `H_*`) quand une touche ou un comportement utilisateur change ;
- les commentaires d'en-tête (`.h`) des fonctions dont le contrat change.

Un module, une cible CMake, une touche ou un outil ajouté, renommé ou supprimé sans mise à jour de ces fichiers est
un changement incomplet.

## Règles de conception

- Appliquer le principe de responsabilité unique (SRP) à l'échelle des fonctions et des modules : chacun doit avoir
  une responsabilité cohérente et une raison principale d'évoluer.
- Garder ensemble les éléments qui changent pour la même règle métier ; séparer un module seulement s'il porte des
  responsabilités indépendantes, avec des raisons de changement distinctes. Ne pas créer de fichiers pour de simples
  fonctions utilitaires dans le seul but de réduire leur taille.
- Respecter les frontières existantes : `core/` traite le GEDCOM et les données sans ncurses ni traductions, `view/`
  prépare la présentation sans ncurses, `i18n/` gère les catalogues et la langue, `ui/` adapte ces fonctions au terminal.
- Lors d'une évolution, identifier le module propriétaire du comportement et éviter d'y mélanger parsing, présentation,
  accès terminal ou chargement de traductions qui relèvent d'autres couches.

## Cartouches de fichiers

Chaque fichier de code (`.c` et `.h`, dans `src/` et `tests/`) doit commencer par un cartouche `/* ... */` décrivant
son rôle, placé avant les inclusions. Exemple :

```c
/* Dessin de la liste active (panneau gauche). */
#include "gedview/screen.h"
```

Ce cartouche permet d'identifier rapidement la responsabilité de chaque module sans ouvrir le fichier.

## Organisation

```text
tests/
  support/          unity_support.c/h (wrapper Unity: setUp/tearDown/tl_fail/TL_AUTOCLEAN), fixtures.c/h
                    (fichiers et bases temporaires)
  vendor/unity/     framework Unity 2.7.2 (vendoré, upstream ThrowTheSwitch)
  core/             un fichier test_<module>.c par module de src/core/
  i18n/             idem pour src/i18n/
  view/             idem pour src/view/
  ui/               input.c et external_target.c ; le lancement externe est remplacé par des doubles `InputHooks`
  integration/      scénarios qui traversent plusieurs modules
```

- Un fichier `tests/<dossier>/test_<module>.c` par module testé : il devient son propre exécutable
  (`build/tests/<dossier>/test_<module>`). Le `CMakeLists.txt` détecte automatiquement les nouveaux fichiers.
- Les parties ncurses ne sont pas testées avec un vrai terminal. Le dessin et le routage le sont via le stub
  ncurses (`tests/ui/test_screen_panels.c`, `tests/ui/test_treeview.c`) et via un lanceur simulé
  (`tests/ui/test_external.c`) ; `screen_status.c`, `screen_prompt.c` et `screen_notice.c` aussi
  (`test_screen_status.c`, `test_screen_prompt.c`, `test_screen_notice.c`). La validation et la résolution
  des cibles sont isolées dans `external_target.c` et testées par `tests/ui/test_external_target.c` ;
  le routage est testé avec `InputHooks`. Ne sont pas exercés : le cycle de vie ncurses (`screen_open`/
  `screen_close`, resize réel), le rendu de `help.c` et l'exécution réelle de `xdg-open`. Garder la résolution
  séparée du lancement des programmes pour qu'elle reste testable.
- Les tests de logique ne lient pas ncurses ; `test_nav` et `test_treeview` lient `libncursesw` pour le stub/les parties ncurses.
- L'arbre d'ascendance : placement et déplacements sont testés dans `view/pedigree`, les actions dans
  `view/treenav`, les enfants dans `view/family` ; le clic de souris passe par le hook `mouse_pick` de `InputHooks`.
  Le dessin de `treeview.c` et la sélection de zone sont testés via le stub ; seuls le comportement réel du
  terminal (taille, souris, resize) ne le sont pas. Garder cette logique de dessin sans règle métier.
- `nav` est divisé en sous-modules SRP (`nav_history`, `nav_move`, `nav_search`, `nav_activate`) ; leur logique est
  testée dans `tests/view/test_nav.c`, un fichier par module n'est pas nécessaire tant que les comportements sont couverts.
- La mémoire entre sessions : `core/state` et `view/session` sont testés avec `GEDVIEW_STATE_DIR` pointant vers un
  dossier temporaire ; ne jamais écrire dans le `$HOME` réel.
- **Couverture** : viser les lignes et branches de logique ; les chemins d'échec d'allocation (`perror` + `exit`) sont
  volontairement non testés. Après un changement, vérifier avec un build instrumenté
  (`cmake -B build-cov -DENABLE_COVERAGE=ON && cmake --build build-cov --target coverage`) et un résumé gcovr/lcov
  qu'aucune nouvelle ligne de logique n'est non couverte.

## Règles pour un test unitaire

1. **Un test par scénario.** Un test vérifie un seul comportement.
2. **Structure AAA** avec les trois commentaires `// Given`, `// When`, `// Then`, dans cet ordre.
3. **Nom = phrase décrivant le comportement**, en snake_case, préfixé par la fonction ou le sujet testé :
   `nav_move_down_stops_at_the_last_item`. Pas de `test1`.
4. **Commentaire descriptif** : chaque fonction de test (`static void name(void)`) est immédiatement précédée
   d'un commentaire C en français qui décrit précisément le scénario et le résultat attendu. Le commentaire
   apporte une phrase lisible, il ne se contente pas de recopier le nom du test.
5. **Indépendance** : un test ne dépend ni de l'ordre d'exécution ni de l'état laissé par un autre. Tout l'état
   nécessaire est construit dans `// Given`.
6. **Pas d'accès réseau, pas d'attente, pas d'écriture hors dossier temporaire.** Utiliser `fx_tempdir`,
   `fx_write`, `fx_parse`, `fx_database` (nettoyés automatiquement à la fin).
7. **Un bug corrigé = un test de non-régression** écrit d'abord, qui échoue avant le correctif.
8. Une boucle dans un test est acceptable pour vérifier une même règle sur plusieurs valeurs ; garder les trois
   commentaires AAA (`// When` et `// Then` dans la boucle).

Modèle :

```c
/* Vérifie que le déplacement vers le bas reste bloqué sur le dernier élément. */
static void nav_move_down_stops_at_the_last_item(void) {
    // Given
    Database db;
    fx_database(TREE, &db);
    Nav nav;
    nav_init(&nav);
    nav.sel = 2;
    Detail d = {0};

    // When
    nav_move(&nav, &db, &d, 1);

    // Then
    TEST_ASSERT_EQUAL_INT(2, nav.sel);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(nav_move_down_stops_at_the_last_item);
    return UNITY_END();
}
```

Tout nouveau test doit être enregistré avec `RUN_TEST` dans le `main` du fichier (sinon il ne s'exécute pas).

## Framework (`vendor/unity/` + `tests/support/unity_support.c/h`)

- `UNITY_BEGIN()` / `UNITY_END()` ouvrent et ferment le lanceur ; `RUN_TEST(nom)` exécute un scénario ; chaque
  scénario est une fonction `static void nom(void)`.
- Assertions Unity : `TEST_ASSERT_TRUE`, `TEST_ASSERT_FALSE`, `TEST_ASSERT_NULL`, `TEST_ASSERT_NOT_NULL`,
  `TEST_ASSERT_EQUAL_INT(attendu, obtenu)`, `TEST_ASSERT_EQUAL_STRING(attendu, obtenu)` (gère `NULL`),
  `TEST_ASSERT_EQUAL_PTR`, etc. Les assertions avec le suffixe `_MESSAGE` ajoutent un message personnalisé.
- La première assertion en échec interrompt le test courant (`longjmp`), les autres scénarios continuent.
- Les arbres retournés par `fx_parse` sont libérés à la fin du processus. Déclarer les bases, historiques,
  catalogues et détails dynamiques avec `TL_AUTOCLEAN(destructeur)` (déclaré dans `unity_support.h`) afin que les
  scénarios réussis restent propres sous LSan.
- `setUp()` et `tearDown()` (déclarés dans `unity_support.c`) sont appelés par Unity avant/après chaque scénario.
- Besoin d'une nouvelle assertion : utiliser une assertion existante de Unity ou l'ajouter à
  `unity_support.c/h` plutôt que de répéter un `if` + `tl_fail` dans les tests.
- `vendor/unity/` est du code tiers en lecture seule : il ne doit pas être modifié ni formaté par le projet.

## Points d'attention

- **Sans catalogue chargé**, `T(id)` renvoie le nom de la clé et `tag_label(tag)` renvoie le tag. Les tests de
  `view/` s'appuient sur cela (`"NAME: Jean DUPONT"`) ; pour un texte traduit, appeler `lang_init` avec un dossier
  temporaire (voir `tests/i18n/test_i18n.c`, variable `GEDVIEW_LANG_DIR`).
- `lang_init` réinitialise l'état de `i18n` : l'appeler dans le `Given` de chaque test qui dépend de la langue.
  Nettoyer `LC_ALL`, `LC_MESSAGES` et `LANG` si le scénario lit l'environnement.
- Les fichiers GEDCOM de test sont des chaînes littérales courtes, écrites dans le test lui-même ou dans une
  constante du fichier (ex. `TREE`). Garder des données minimales et lisibles.
- La taille d'un fichier GEDCOM parsé est limitée à 16 Mo (`MAX_GEDCOM_BYTES` dans `src/core/gedcom.c`).
  Un fichier plus grand est rejeté avec un avertissement ; ne pas dépasser cette limite dans les fixtures de test.
- La partie ncurses n'utilise plus de variables globales : `src/ui/screen.h` définit un `ScreenCtx`
  (fenêtres, état couleur, invalidation) passé en paramètre à toutes les fonctions d'affichage
  (`screen_open`, `screen_draw`, `draw_list` [panel_list.h], `draw_detail` [panel_detail.h],
  `draw_citations` [panel_citations.h], `draw_status` [screen_status.h],
  `screen_prompt` [screen_prompt.h], `screen_notice` [screen_notice.h],
  `help_show`, `treeview_draw`, `treeview_draw_menu`). `main.c`
  crée ce contexte via `screen_ctx_create()` et le détruit via `screen_ctx_destroy()`.
  Les `InputHooks` reçoivent un `user_data` (le `ScreenCtx`) pour accéder aux services d'interface
  sans variable globale.
- `screen_colors_enabled(void)` a été remplacé par `screen_colors_enabled(const ScreenCtx *ctx)`.
- Les fichiers `screen.c`, `panel_list.c`, `panel_detail.c`, `panel_citations.c`, `screen_status.c`,
  `screen_prompt.c`, `screen_notice.c`, `help.c`, `treeview.c` et `input.c` ont été mis à jour en
  conséquence. Leurs déclarations publiques résident dans `include/gedview/ui/` (
  `panel_list.h`, `panel_detail.h`, `panel_citations.h`, `screen_status.h`, `screen_prompt.h`,
  `screen_notice.h`), inclus par `screen.h`.

Les appels `malloc`/`calloc`/`realloc`/`strdup`/`strndup` doivent passer par les wrappers `gedview_*`
déclarés dans `src/core/alloc.h`. En cas d'échec, un handler est appelé ; par défaut il affiche l'erreur
via `perror` et retourne `NULL`. Le handler peut être remplacé avec
`gedview_set_alloc_handler()` pour intercepter l'échec sans quitter le processus, et le forçage d'échec
du prochain appel d'allocation se fait avec `gedview_alloc_set_fail_next(n)`. Ces mécanismes rendent les
chemins d'erreur d'allocation testables (voir `tests/core/test_alloc.c`).

Les anciens chemins `perror(...) + exit(1)` ont été remplacés par ces wrappers dans `gedcom.c`,
`database.c`, `detail.c`, `nav_history.c`, `catalog.c` et `langdir.c`.

## Tests d'intégration (`tests/integration/`)

- Ils traversent plusieurs modules sans simulation : fichier réel → `gedcom_parse` → `db_build` → `detail_build` →
  `nav_*`.
- Ils utilisent le fichier d'exemple `gedcom-test.ged` (lu depuis la racine du projet), pas des chaînes
  construites dans le test.
- Même règles AAA et mêmes noms descriptifs que pour les tests unitaires, un fichier `test_<sujet>.c` par thème.
- Préférer des **propriétés** (« chaque lien du détail pointe vers un enregistrement existant ») à des valeurs
  figées, sauf pour vérifier un cas précis du fichier d'exemple. Si `gedcom-test.ged` change, ces tests doivent
  rester valides.
- Ne pas tester ncurses (`src/ui/screen.c`, `help.c`) : pas de terminal en test.
- Exception : `src/ui/treeview.c` est testé via un **stub ncurses** dans `tests/support/ncurses_stub.{c,h}` et
  `tests/support/stub_ncurses/ncurses.h`. Ce stub remplace les appels ncurses réels par des doubles sans terminal,
  conformément à la règle « les tests ne lient pas ncurses ». Le fichier `tests/ui/test_treeview.c` couvre
  `treeview_draw`, `treeview_draw_menu` et `treeview_pick`. Le CMakeLists.txt contient des règles spéciales pour compiler
  et lier `test_treeview` avec le stub (inclut `-Itests/support/stub_ncurses`, compile `src/ui/treeview.c` et
  `tests/support/ncurses_stub.c`). `test_treeview.c` est compilé avec le stub ncurses (`-Itests/support/stub_ncurses`) et n'est pas exclu de `cmake --build build --target lint` ni de `cppcheck` ; seuls `test_session.c` et `test_treenav.c` le sont (incompatibles avec clang-tidy dans ce contexte CMake).

## Cartouches de fichiers (rappel)

Chaque fichier de code (`.c` et `.h`, dans `src/` et `tests/`) doit commencer par un cartouche `/* ... */` décrivant
son rôle, placé avant les inclusions. Exemple :

## Portabilité Windows

5 tests sont désactivés sur Windows/MSYS2 (MinGW) en raison de chemins au format Windows (`D:\...`, backslashes,
lettre de lecteur) retournés par `_fullpath()` et `USERPROFILE`, que les tests comparent à des chemins Unix
(`/tmp/...`, forward slashes) :

- `test_state` (2 scénarios : `state_save_replaces_the_previous_values_of_the_same_file`,
  `state_ignores_malformed_lines`)
- `test_external` (2 scénarios : `external_open_launches_absolute_media_with_canonical_path`,
  `external_open_does_not_launch_for_invalid_media`)
- `test_external_target` (2 scénarios : `external_target_rejects_unresolvable_media_paths`,
  `external_target_resolves_an_absolute_media_path`)
- `test_screen_status` (1 scénario : `draw_status_raccourcit_chemin_en_tilde_quand_home_est_defini`)
- `test_nav_search` (1 scénario : `nav_search_ignores_case_for_utf8_text`)

Ils sont exclus de la compilation sur Windows via `CMakeLists.txt` (`if(WINDOWS ... continue())`). Le build Linux est vert.
La correction de ces tests nécessite un environnement Windows/MSYS2 pour déboguer la normalisation des chemins
(`_fullpath`, `USERPROFILE`, `setlocale`).
