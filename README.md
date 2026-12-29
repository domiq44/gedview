# gedview

Visionneuse de fichiers GEDCOM en C (ncurses), en mode texte.

## Aperçu

Liste à gauche, détail à droite ; seul le texte cliquable est souligné en jaune. `Tab` fait circuler le focus entre le panneau de liste, le détail et les citations ; `Entrée` suit le lien sélectionné. L'arbre d'ascendance s'affiche avec `A`.

![Liste des individus](media/screenshots/individus.png)

![Détail](media/screenshots/detail.png)

![Citations](media/screenshots/citations.png)

![Arbre d'ascendance](media/screenshots/arbre.png)

![Aide](media/screenshots/aide.png)

![Recherche par dépôt](media/screenshots/recherche-depot.png)

## Lancement

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/gedview gedcom-test.ged
```

## Fonctionnalités

- Listes des individus, familles, sources, dépôts, médias et notes, triées par libellé.
- Arbre d'ascendance horizontal centré (touche `A`), navigable au clavier et à la souris.
- Vue des citations GEDCOM (`SOUR` imbriqués avec XREF), distincte des enregistrements Source.
- Panneau de détail avec liens cliquables entre enregistrements (conjoints, enfants, sources, dépôts…).
- Vue GEDCOM brute indentée et colorisée (`R`/`D`) : elle affiche l'enregistrement courant ; en vue Sources, c'est l'entité Source (`0 @S..@ SOUR`) et non la citation inline. Les valeurs multilignes (CONT/CONC) s'affichent sur plusieurs lignes.
- Ouverture avec `xdg-open` des URL HTTP(S) dans les notes et des PDF/images des médias.
- Recherche par libellé ou XREF, filtre et reprise de session par fichier GEDCOM.
- Interface multilingue (en, fr, es, de, it, pt), changement de langue à la volée.

## Prérequis

- Compilateur C (gcc) et CMake (≥ 3.16)
- `ncursesw` : `ncurses-devel` (Fedora) ou `libncurses-dev` (Debian/Ubuntu)
- `xdg-open` pour ouvrir les liens externes et médias (`xdg-utils`)
- Taille maximale d'un fichier GEDCOM : 16 Mo

Voir [Compilation et lancement](docs/BUILD.md).

## Documentation du projet

- [Architecture et organisation du code](docs/ARCHITECTURE.md)
- [Développement, tests, CMake et traductions](docs/DEVELOPMENT.md)
- [Utilisation et touches raccourcis](docs/USAGE.md)
- [Calcul des versions et publication](docs/RELEASING.md)
- [Portage Windows](docs/WINDOWS.md)
- [Compilation et lancement](docs/BUILD.md)
- [Conventions de contribution et de test](AGENTS.md)

Pour compiler et lancer les tests : `cmake -B build -DCMAKE_BUILD_TYPE=Release` puis `cmake --build build --target run_tests`. Les autres cibles et leurs prérequis sont dans [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Licence

Le projet est distribué sous licence MIT. Voir [LICENSE](LICENSE).
