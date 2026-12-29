# Utilisation

## Lancement

Depuis la racine du projet :

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/gedview gedcom-test.ged
./build/gedview -l fr gedcom-test.ged   # force le français
```

## Touches raccourcis

| Touche | Action |
| --- | --- |
| `i` `f` `s` `r` `m` `n` `c` | individus, familles, sources, dépôts, médias, notes, citations |
| `↑` `↓` ou `k` `j` | déplacer la sélection |
| `PgUp` / `PgDn` | page précédente / suivante |
| `Home` / `End` | premier / dernier élément |
| `Tab` | liste → détail → citations → liste (vue Sources) ; dans le panneau filtre : bascule tag ↔ valeur |
| `Entrée` | ouvrir le détail / suivre un lien GEDCOM / ouvrir un lien externe (URL ou média) ; dans le panneau filtre : appliquer le filtre |
| `Backspace` | revenir à l'étape de navigation précédente |
| `Esc` | fermer le détail / revenir à la liste / fermer l'arbre ; revenir à l'étape précédente quand aucun focus n'est sur le détail |
| `G` | aller au dernier élément de la liste |
| `F` | affiche/masque le panneau de filtre |
| `A` | affiche/masque l'arbre d'ascendance |
| `/` | rechercher dans la liste (caractères accentués supportés) |
| `F3` ou `g` | recherche suivante |
| `Ctrl-L` | redessin complet de l'écran |
| `l` | changer de langue |
| `v` | couleur / monochrome |
| `+` | bascule l'indentation du panneau GEDCOM |
| `R` | afficher la vue GEDCOM brute de l'enregistrement courant (indentée) ; en vue Sources, c'est l'entité Source et non la citation inline |
| `D` | revenir au panneau Détail |
| `h` ou `F1` ou `?` | aide |
| `q` | quitter |
| `p` | (arbre) ouvrir la liste des proches de la personne centrale |
| `←` | (arbre) sur la personne centrale : ouvrir la liste de ses enfants |
| `→` | (arbre) remonter vers un ancêtre (père ou mère) |
| `↑` / `↓` | (arbre) sur la personne centrale : frère ou sœur précédent(e) / suivant(e) |

Les lettres sont case-sensitive : les commandes sont en minuscules sauf `A`, `F`, `G`, `/` qui sont en majuscules.

## Comportement de base

- Liste à gauche, détail à droite ; seul le texte cliquable est souligné en jaune.
- La barre d'état affiche l'aide rapide et l'horloge.
- `Tab` fait circuler le focus entre le panneau de liste, le détail et les citations (vue Sources) ; `Entrée` suit le lien sélectionné.
- La vue Sources propose un panneau Citations et l'arbre d'ascendance s'affiche avec `A`.
- La vue GEDCOM brute (`R`) affiche l'enregistrement courant ; en vue Sources, c'est toujours l'entité Source (`0 @S..@ SOUR`) et non la citation inline (`n SOUR @S..@`), donc changer de citation dans le panel Citations ne change pas le GEDCOM. Les valeurs sur plusieurs lignes (CONT/CONC) s'affichent sur des lignes d'affichage distinctes. Le fichier GEDCOM n'est jamais modifié.
- La taille du terminal s'affiche dans le pied de page de l'aide.
