# gedview

Visionneuse de fichiers GEDCOM en C (ncurses), en mode texte.

## Aperçu

Liste à gauche, détail à droite ; seul le texte cliquable est souligné en jaune.
La barre d'état affiche l'aide rapide et l'horloge.

`Tab` donne le focus au détail, où `Entrée` suit le lien sélectionné.
La vue Sources propose un panneau Citations et l'arbre d'ascendance s'affiche avec `t`.

## Copies d'écran

![Liste des individus](media/screenshots/individus.png)

![Détail](media/screenshots/detail.png)

![Citations](media/screenshots/citations.png)

![Arbre d'ascendance](media/screenshots/arbre.png)

![Aide](media/screenshots/aide.png)

![Recherche par dépôt](media/screenshots/recherche-depot.png)

## Fonctionnalités

- Listes des individus, familles, sources, dépôts, objets multimédia et notes, triées par libellé.
- Arbre d'ascendance horizontal centré (touche `t`), navigable au clavier et à la souris.
- Vue des citations GEDCOM (`SOUR` imbriqués avec XREF), distincte des enregistrements Source.
- Panneau de détail avec liens cliquables entre enregistrements (conjoints, enfants, sources, dépôts…).
- Ouverture avec `xdg-open` des URL HTTP(S) dans les notes et des PDF/images des médias.
- Recherche par libellé ou XREF dans la liste affichée.
- Filtre sur les individus (nom, sexe, notes, conjoint…) et sur les familles (noms des époux…), sensible à la casse et aux accents, avec support UTF-8.
- Interface multilingue (en, fr, es, de, it, pt), changement de langue à la volée.
- Reprise de la dernière session par fichier GEDCOM.
- Redimensionnement du terminal pris en charge.
- Aide scrollable (flèches haut/bas) affichant la taille du terminal.

## Prérequis

- Compilateur C (gcc) et CMake (≥ 3.16)
- `ncursesw` : `ncurses-devel` (Fedora) ou `libncurses-dev` (Debian/Ubuntu)
- `xdg-open` pour ouvrir les liens externes et médias (`xdg-utils`)
- Taille maximale d'un fichier GEDCOM : 16 Mo

## Compilation et lancement

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/gedview gedcom-test.ged
./build/gedview -l de gedcom-test.ged   # force la langue
```

### Port Windows

Le projet est également compilable pour Windows via GitHub Actions (MSYS2/MinGW) avec l'option CMake `-DWINDOWS=ON` :

- `.github/workflows/linux.yml` (`Build Linux`) : compile le binaire Linux et crée la release GitHub avec l'archive `gedview-<tag>-linux.tar.gz`.
- `.github/workflows/windows.yml` (`Build Windows`) : compile `gedview.exe` et publie l'archive `gedview-<tag>-windows.tar.gz` sur la même release.

Les deux archives contiennent le binaire, le dossier `lang/` et le fichier `LICENSE`. Elles sont attachées à la même release GitHub, déclenchée par un tag `v*` (par exemple `v1.0.0`).

> **Note Wine** : le binaire `.exe` Windows ne s'exécute pas correctement sous Wine avec ncurses/UTF-8 (traduction des appels console défaillante). Sous Linux, utilisez le binaire Linux natif (`./gedview fichier.ged`).

L'entrée de menu lance `gedview-open` ; ses traces (quand lancé depuis le menu) sont dans `/tmp/gedview-open.log`.

> **Note** : le binaire de release (téléchargé depuis GitHub) peut afficher des avertissements `no version information available` pour `libncursesw`/`libtinfo`. Ces messages sont **non bloquants** et proviennent d'une différence de version de ncurses entre la machine de build et la machine de l'utilisateur. Le programme fonctionne normalement. Pour les éviter, recompiler localement avec les commandes ci-dessus.

## Entrée dans le menu des applications (Linux)

```sh
cmake --build build --target install-desktop     # installation pour l'utilisateur courant, sans root
cmake --build build --target uninstall-desktop   # désinstallation
```

Pour lancer dans `velocitty` plutôt que dans le terminal par défaut :

```sh
cmake --build build --target install-velocitty
cmake --build build --target uninstall-velocitty
```

## Touches (essentielles)

| Touche | Action |
| --- | --- |
| `i` `f` `s` `r` `m` `n` `c` | individus, familles, sources, dépôts, médias, notes, citations |
| `↑` `↓` ou `k` `j` | déplacer la sélection |
| `Tab` | liste → détail → citations → liste (vue Sources) |
| `Entrée` | ouvrir le détail / suivre un lien / ouvrir une URL |
| `Backspace` | revenir à l'étape de navigation précédente |
| `Esc` | fermer le détail / revenir à la liste / fermer l'arbre |
| `G` | aller au dernier élément de la liste |
| `F` | vue Individus ou Familles : affiche/masque le panneau de filtre |
| `A` | affiche/masque l'arbre d'ascendance |
| `/` | rechercher dans la liste (caractères accentués supportés) |
| `↑`/`↓` ou `k`/`j` | dans le panneau filtre : champ précédent/suivant |
| `Tab` | dans le panneau filtre : bascule tag ↔ valeur |
| `Échap` | ferme le panneau de filtre |
| `Entrée` | applique le filtre (bouton Filtrer) |
| `x` | efface le filtre (et les valeurs des champs) |
| `l` | changer de langue |
| `v` | couleur / monochrome |
| `h` ou `F1` | aide |
| `q` | quitter |

Les lettres sont case-sensitive : les commandes sont en minuscules sauf `A`, `F`, `G`, `/` qui sont en majuscules.

La liste complète des touches est dans [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Documentation du projet

- [Architecture et organisation du code](docs/ARCHITECTURE.md)
- [Développement, tests, CMake et traductions](docs/DEVELOPMENT.md)
- [Calcul des versions et publication](docs/RELEASING.md)
- [Conventions de contribution et de test](AGENTS.md)

Pour compiler et lancer les tests : `cmake -B build -DCMAKE_BUILD_TYPE=Release` puis `cmake --build build --target run_tests`. Les autres cibles et leurs prérequis sont dans [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Licence

Le projet est distribué sous licence MIT. Voir [LICENSE](LICENSE).
