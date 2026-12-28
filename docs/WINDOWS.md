# Portage Windows

Le projet est compilable pour Windows via GitHub Actions (MSYS2/MinGW) avec l'option CMake `-DWINDOWS=ON` :

- `.github/workflows/linux.yml` (`Build Linux`) : compile le binaire Linux et crée la release GitHub avec l'archive `gedview-<tag>-linux.tar.gz`.
- `.github/workflows/windows.yml` (`Build Windows`) : compile `gedview.exe` et publie l'archive `gedview-<tag>-windows.tar.gz` sur la même release.

Les deux archives contiennent le binaire, le dossier `lang/` et le fichier `LICENSE`. Elles sont attachées à la même release GitHub, déclenchée par un tag `v*` (par exemple `v1.0.0`).

## Mécanismes de portabilité

Le code source isole les spécificités plateforme dans `src/core/platform.h` :

| Macro | Unix (Linux) | Windows (MSYS2/MinGW) |
| --- | --- | --- |
| `GEDVIEW_PATH_MAX` | `PATH_MAX` | `MAX_PATH` |
| `GEDVIEW_GET_HOME()` | `getenv("HOME")` | `getenv("USERPROFILE")` |
| `GEDVIEW_PATH_SEP` | `/` | `\\` |
| `GEDVIEW_MKDIR(path)` | `mkdir(path, 0700)` | `mkdir(path)` |
| `GEDVIEW_REALPATH` | `realpath` | `_fullpath` |
| `GEDVIEW_GETLINE` | `getline` | implémentation `gedview_getline` |
| `GEDVIEW_READLINK` | `readlink` | `-1` (non supporté) |
| `GEDVIEW_SETENV` / `GEDVIEW_UNSETENV` | `setenv` / `unsetenv` | `_putenv_s` |

## Adaptations spécifiques

- `core/utf8_console.c/h` : conversion UTF-8 vers la code page console (accents et bordures), sans forcer la sortie en UTF-8 sous Windows.
- `core/state.c`, `core/records.c`, `ui/screen.c`, `ui/external_target.c`, `ui/screen_status.c`, `view/nav_search.c` : normalisation des chemins et locale pour Windows.
- L'option CMake `-DWINDOWS=ON` définit `_WIN32` et lie `ncursesw` via `pkg-config`.

## Limitations connues

> **Note Wine** : le binaire `.exe` Windows ne s'exécute pas correctement sous Wine avec ncurses/UTF-8 (traduction des appels console défaillante). Sous Linux, utilisez le binaire Linux natif (`./gedview fichier.ged`).
>
> Pour masquer les avertissements `fixme:` de Wine (versions staging), lancez avec `WINEDEBUG=-all wine gedview.exe ...`.

L'entrée de menu lance `gedview-open` ; ses traces (quand lancé depuis le menu) sont dans `/tmp/gedview-open.log`.

## Tests exclus sur Windows

5 tests sont désactivés sur Windows/MSYS2 en raison de chemins au format Windows (`D:\...`, backslashes, lettre de lecteur) retournés par `_fullpath()` et `USERPROFILE`, que les tests comparent à des chemins Unix (`/tmp/...`, forward slashes) :

- `test_state` : `state_save_replaces_the_previous_values_of_the_same_file`, `state_ignores_malformed_lines`
- `test_external` : `external_open_launches_absolute_media_with_canonical_path`, `external_open_does_not_launch_for_invalid_media`
- `test_external_target` : `external_target_rejects_unresolvable_media_paths`, `external_target_resolves_an_absolute_media_path`
- `test_screen_status` : `draw_status_raccourcit_chemin_en_tilde_quand_home_est_defini`
- `test_nav_search` : `nav_search_ignores_case_for_utf8_text`

Ils sont exclus de la compilation sur Windows via `CMakeLists.txt` (`if(WINDOWS ... continue())`). Le build Linux est vert.

> **Avertissements `no version information available`** : le binaire de release peut afficher ces messages pour `libncursesw`/`libtinfo`. Ils sont **non bloquants** et proviennent d'une différence de version de ncurses entre la machine de build et la machine de l'utilisateur. Pour les éviter, recompiler localement (`cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`).
