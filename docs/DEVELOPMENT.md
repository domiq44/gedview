# Développement

## Prérequis

- Compilateur C (gcc) et CMake (≥ 3.16)
- `ncursesw` (en-têtes et bibliothèque)
- Pour les contrôles de développement : `gcov`, `cppcheck`, `clang-format` et `clang-tidy`

`cmake --build build --target check-tools` récapitule les outils disponibles. Chaque cible de contrôle vérifie également son outil et affiche une suggestion d'installation s'il manque.

Pour les outils de développement, Fedora fournit `cppcheck` et `clang-tools-extra`; Debian/Ubuntu fournit `cppcheck`, `clang-format` et `clang-tidy`. `gcov` est fourni avec GCC.

## Commandes

| Commande | Rôle |
| --- | --- |
| `cmake -B build -DCMAKE_BUILD_TYPE=Release` | Configure le build CMake (Linux) |
| `cmake -B build -DCMAKE_BUILD_TYPE=Release -DWINDOWS=ON` | Configure le build CMake (Windows/MSYS2-MinGW) |
| `cmake --build build -j` | Compile `gedview` (objets dans `build/`) |
| `cmake --build build --target run_tests` | Compile et lance les tests unitaires et d'intégration |
| `cmake -B build-cov -DENABLE_COVERAGE=ON && cmake --build build-cov --target coverage` | Lance les tests instrumentés dans `build-cov/` et produit les données gcov ; le résumé consolidé se fait avec gcovr/lcov |
| `cmake -B build-asan -DENABLE_SANITIZE=ON && cmake --build build-asan --target sanitize` | Recompile et lance les tests instrumentés par ASan, LSan et UBSan dans `build-asan/` |
| `cmake --build build --target lint` | Analyse statique avec `clang-tidy` sur `src/` et `tests/` |
| `cmake --build build --target cppcheck` | Analyse statique complémentaire avec `cppcheck` sur `src/` et `tests/` |
| `cmake --build build --target format-check` | Vérifie le format sans modifier les fichiers (`.clang-format`) |
| `cmake --build build --target format` | Reformate les sources et tests avec le style de `.clang-format` |
| `cmake --build build --target check-tools` | Vérifie la présence de GCC, gcov, ncursesw, cppcheck, clang-format et clang-tidy |
| `cmake --build build --target install-desktop` | Installe le programme, `lang/` et une entrée de menu pour l'utilisateur courant |
| `cmake --build build --target uninstall-desktop` | Supprime ce qu'a installé `install-desktop` |
| `cmake --build build --target install-velocitty` | Installe le programme avec une entrée de menu lancée dans `velocitty` |
| `cmake --build build --target uninstall-velocitty` | Supprime ce qu'a installé `install-velocitty` |
| `cmake --build build --target clean` | Supprime le répertoire de build et l'exécutable |
| `cmake --build build --target distclean` | `clean` et supprime aussi `*~`, `*.swp`, `core*` et `vgcore.*` |

Les tests s'exécutent depuis la racine du dépôt. Les conventions détaillées, la structure des tests et les chemins ncurses volontairement exclus sont décrits dans [AGENTS.md](../AGENTS.md).

Le CI GitHub Actions est découpé en deux workflows :

- `.github/workflows/ci.yml` (déclenché sur push `main` et pull requests) : `check-tools`, `quick-checks`, `build-and-test`, `sanitizers`, `coverage`.
- `.github/workflows/linux.yml` (déclenché sur tag `v*`) : `check-tools`, `build-and-test`, `quality`, `sanitizers`, `package`.
- `.github/workflows/windows.yml` (déclenché sur tag `v*`) : `build-and-test`, `quality`, `package`.

Les jobs de vérification qualité (format, lint, cppcheck, markdownlint) s'appellent `quick-checks` dans `ci.yml` et `quality` dans `linux.yml`/`windows.yml`.

| Job | Rôle |
| --- | --- |
| `check-tools` | Vérifie la présence des outils requis (fail fast) |
| `quick-checks` / `quality` | Format (clang-format), lint (clang-tidy), analyse statique (cppcheck) et markdownlint |
| `build-and-test` | Compilation, build et exécution des tests unitaires / d'intégration |
| `sanitizers` | Tests avec AddressSanitizer, LeakSanitizer et UndefinedBehaviorSanitizer (`build-asan/`) |
| `coverage` | Tests instrumentés avec gcov dans `build-cov/` et production des données de couverture |
| `package` | Crée l'archive de release et l'attache à la release GitHub |

`cmake --build build --target sanitize` instrumente le code exécuté par les tests et arrête la suite au premier diagnostic : AddressSanitizer
(ASan) repère notamment les accès hors limites, les use-after-free et les doubles libérations; LeakSanitizer (LSan)
signale les allocations encore vivantes à la fin du processus; UndefinedBehaviorSanitizer (UBSan) détecte plusieurs
formes de comportement indéfini, comme certains débordements signés, décalages invalides ou accès mal alignés.
Ces contrôles ne couvrent que les chemins effectivement exercés par les tests. La cible utilise `-fsanitize=address,undefined` et exige un compilateur compatible. Les fixtures libèrent les arbres GEDCOM à la fin
du processus; les ressources locales sont détruites automatiquement avec `TL_AUTOCLEAN`.

La classification des URL et la résolution canonique des chemins média sont testées dans
`tests/ui/test_external_target.c`; ces tests n'exécutent pas `xdg-open`. Le lancement réel reste à vérifier
manuellement dans un environnement de bureau.

La gestion d'erreur d'allocation est centralisée dans `src/core/alloc.{c,h}`. Les wrappers
`gedview_malloc`/`calloc`/`realloc`/`strdup`/`strndup` appellent un handler configurable en cas d'échec
(par défaut `perror` + `exit(1)`). Le handler peut être remplacé dans les tests et l'échec du prochain
appel peut être forcé avec `gedview_alloc_set_fail_next(n)` (voir `tests/core/test_alloc.c`).

Les parties ncurses de l'interface (`treeview.c`, `screen_status.c`, `screen_prompt.c`,
`screen_notice.c`) sont testées via un **stub ncurses** dans
`tests/support/ncurses_stub.{c,h}` et `tests/support/stub_ncurses/ncurses.h`. Ce stub remplace les appels ncurses
réels par des doubles sans terminal, conformément à la règle « les tests ne lient pas ncurses » (AGENTS.md).
Le fichier `tests/ui/test_treeview.c` couvre `treeview_draw`, `treeview_draw_menu` et `treeview_pick`.
Le CMakeLists.txt contient des règles spéciales pour compiler et lier ces tests avec le stub.
Les fichiers `tests/ui/test_screen_status.c`, `tests/ui/test_screen_prompt.c` et
`tests/ui/test_screen_notice.c` couvrent respectivement `draw_status`, `screen_prompt` et `screen_notice`.
Le fichier `tests/ui/test_treeview.c` est exclu de `cmake --build build --target lint` et `cmake --build build --target cppcheck`
(incompatible avec le vrai `ncurses.h`).
Les panneaux (`panel_list.c`, `panel_detail.c`, `panel_citations.c`) et le lancement externe simulé sont couverts par
`tests/ui/test_screen_panels.c` et `tests/ui/test_external.c`.

## Ajouter un type d'enregistrement

1. Ajouter une valeur à l'enum `Kind` et une entrée à la table `KINDS` dans `src/core/records.c`.
2. Ajouter une entrée à `VIEWS` dans `src/view/kindview.c` (touche et titre).
3. Ajouter les textes correspondants dans `src/i18n/i18n.h` et `src/i18n/catalog.c`.
4. Ajouter les clés et valeurs correspondantes dans chaque `lang/*.lang`.
5. Couvrir le nouveau type dans les tests des modules concernés et dans l'intégration si le parcours le justifie.

## Traductions

Chaque fichier `lang/<code>.lang` utilise le format UTF-8 `CLE=valeur`. `#` commence un commentaire, `\n` représente un retour à la ligne et `\\` un antislash. Les libellés de tags utilisent `TAG.NAME=Nom`. `en.lang` sert de repli pour les clés absentes; les conversions de format autorisées sont validées au chargement.

Pour ajouter une langue, copier `lang/en.lang` vers `lang/xx.lang`, traduire ses valeurs et vérifier l'affichage avec `./build/gedview -l xx gedcom-test.ged`. Les langues sont détectées automatiquement, sans recompilation.

La langue est choisie avec `-l xx`, sinon selon `LC_ALL`, `LC_MESSAGES`, puis `LANG`, et enfin l'anglais. Le dossier des catalogues est recherché dans cet ordre : `$GEDVIEW_LANG_DIR`, à côté de l'exécutable, `./lang`, `/usr/local/share/gedview/lang`, `/usr/share/gedview/lang`.

Voir [Architecture](ARCHITECTURE.md) pour les responsabilités des modules et les parcours de données, et [Publication](RELEASING.md) pour les versions et tags Git.
