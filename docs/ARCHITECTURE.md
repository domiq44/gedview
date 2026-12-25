# Architecture de GedView

Cette page décrit les responsabilités des couches et le parcours d'un fichier jusqu'à l'écran.

## Dépendances entre couches

```mermaid
flowchart LR
    Main["main.c<br/>orchestration"]
    Core["core/<br/>GEDCOM et index"]
    View["view/<br/>navigation et présentation"]
    I18n["i18n/<br/>catalogues et langue"]
    UI["ui/<br/>ncurses et actions"]
    External["xdg-open<br/>processus externe"]

    Main --> Core
    Main --> View
    Main --> I18n
    Main --> UI
    View --> Core
    View --> I18n
    UI --> View
    UI --> I18n
    UI --> External
```

`core/` ne dépend ni de ncurses ni des traductions. `view/` transforme les données en listes, lignes de détail et état de navigation. `ui/` adapte ces éléments au terminal; ses actions d'interface sont injectées dans `input.c` via `InputHooks`, ce qui permet de tester le routage sans ncurses. La validation et la résolution des cibles externes sont séparées du lancement `xdg-open` et testées sans démarrer de processus externe.

## Organisation des fichiers

```text
src/
    main.c           arguments et boucle principale
    core/            données GEDCOM, sans ncurses ni traductions
        gedcom.c/h     structure Node et parsing
        records.c/h    types d'enregistrements et libellés
        database.c/h   listes d'enregistrements et index XREF trié
        version.c/h    version du programme (injectée par CMake depuis Git)
        utf8_console.c/h  conversion UTF-8 vers la code page console (portabilité Windows)
        state.c/h      mémoire entre sessions : valeurs nommées par fichier GEDCOM (fichier d'état XDG)
    i18n/            traductions
        i18n.c/h       langue courante, accès aux textes (repli sur l'anglais)
        catalog.c/h    lecture et validation des fichiers .lang
        langdir.c/h    recherche du dossier lang/ et liste des langues
    view/            présentation, sans ncurses
        detail.c/h     construction des lignes de détail
        nav.c/h        état de navigation (vue, sélection, défilement, focus) et orchestration
        nav_history.c/h historique borné et changement de vue (switch/set/back)
        nav_move.c/h   déplacement et défilement de la sélection (listes et détail)
        nav_search.c/h recherche dans la liste active (libellés, XREF, dépôts de sources)
        nav_activate.c/h suivi de liens et sélection d'individus
        label.c/h      libellés affichables (texte de remplacement traduit)
        kindview.c/h   touche, titre et slot de mémorisation de chaque type de liste
        pedigree.c/h   arbre d'ascendance (cases numérotées 1, 2n, 2n+1), disposition et déplacements
        family.c/h     résumé d'un individu (libellé, dates) et liste de ses enfants
        treenav.c/h    actions de l'arbre sur Nav : ouverture, sélection, recentrage, liste des enfants
        session.c/h    reprise de la dernière session (vue et sélection de chaque liste) via core/state
    ui/              seul code qui utilise ncurses
        screen.c/h     gestion ncurses (cycle de vie, couleurs, fenêtres, saisie) et orchestrateur du dessin
        screen_status.c/h  barre de statut (aide rapide, heure, chemin Gedcom raccourci ~)
        screen_prompt.c/h  invite de recherche en bas du terminal
        screen_notice.c/h  message modal bloquant centré
        panel_list.c/h     dessin de la liste gauche (titre, sélection, lignes)
        panel_detail.c/h   dessin du détail (lignes, styles de sélection/lien, version)
        panel_citations.c/h dessin du panneau Citations (sources imbriquées, PAGE)
        treeview.c/h       dessin de l'arbre, connecteurs, liste des enfants et clic de souris (ncurses)
        help.c/h       page d'aide (ncurses), scrollable avec les flèches haut/bas
        input.c/h      touches -> actions ; les actions d'interface sont injectées (`InputHooks`), donc testable
        external.c/h   lancement sans shell de xdg-open
        external_target.c/h validation des URL et résolution canonique des chemins média
lang/              un fichier de traduction par langue
media/             image SVG et PDF d'exemple référencés par gedcom-test.ged
scripts/           coverage.sh (résumé gcov), gedview-open et gedview.desktop.in (entrée de menu)
tests/             tests unitaires (un fichier par module) et d'intégration, framework Unity dans vendor/unity/
```

## Parcours d'une session

```mermaid
sequenceDiagram
    actor User as Utilisateur
    participant Main as main.c
    participant Parser as gedcom.c
    participant DB as database.c
    participant Nav as nav.c
    participant Detail as detail.c
    participant Screen as screen.c
    participant Input as input.c

    Main->>Parser: gedcom_parse_with_warnings(path)
    Parser-->>Main: arbre Node + compte des lignes ignorées
    Main->>DB: db_build(root)
    DB-->>Main: listes triées et index XREF
    Main->>Screen: screen_open()
    opt Des lignes ont été ignorées
        Main->>Screen: screen_notice(récapitulatif traduit)
    end
    loop Jusqu'à la touche de sortie
        Main->>Nav: nav_current()
        Main->>Detail: detail_build(enregistrement courant)
        Main->>Nav: nav_scroll()
        Main->>Screen: screen_draw()
        User->>Screen: appuie sur une touche
        Screen-->>Main: screen_getkey()
        Main->>Input: input_handle_key(touche)
        Input->>Nav: déplacement, recherche ou suivi de lien
    end
    Main->>Screen: screen_close()
    Main->>Nav: nav_destroy()
    Main->>Detail: detail_destroy()
    Main->>DB: db_destroy()
    Main->>Parser: gedcom_free(root)
```

Le panneau de détail est reconstruit après chaque action. La navigation suit les liens XREF entre enregistrements et garde un historique pour le retour arrière.

L'arbre d'ascendance (touche `t`) est un mode de la vue Individus porté par `Nav` (`tree`, `tree_sel`) : `pedigree.c` construit à la demande la grille des ancêtres de l'individu courant (premier `FAMC`, profondeur limitée à `PEDIGREE_MAX_GENS`, ce qui borne aussi les cycles) et résout les déplacements ; `treenav.c` applique les actions à `Nav` ; `treeview.c` dessine l'arbre, centré, avec ses connecteurs et enregistre les zones cliquables. Un clic de souris est traduit en numéro de case par le hook `mouse_pick` de `InputHooks`, puis `treenav_recenter` sélectionne l'ancêtre dans la liste et l'ajoute à l'historique. « ← » sur la personne centrale ouvre la liste de ses enfants et « p » celle de ses proches (`person_relatives` dans `family.c`, regroupés par relation) : les deux utilisent l'état `Nav.menu`/`menu_sel` et `Entrée` choisit l'entrée. « ↑ » et « ↓ » sur la personne centrale passent au frère ou à la sœur voisin(e) de la famille parentale.

Au démarrage, `session_restore` relit la vue et la sélection de chaque liste (hors citations, sans XREF) pour le fichier ouvert ; `session_save` les écrit à la fermeture. `core/state.c` stocke des lignes `slot<tab>valeur<tab>chemin canonique` dans `$GEDVIEW_STATE_DIR`, sinon `$XDG_STATE_HOME/gedview`, sinon `~/.local/state/gedview` (fichier `last-person`).

## Données et propriété mémoire

- `gedcom.c` construit un arbre de `Node`; la racine possède ses nœuds et leurs chaînes. `gedcom_free` libère l'arbre.
- `database.c` construit des listes triées et un index XREF qui empruntent les `Node` de l'arbre. L'arbre doit donc rester vivant tant que `Database` est utilisé; `db_destroy` libère seulement les index et listes.
- `detail.c` construit un tableau de lignes de présentation possédé par `Detail`; `detail_destroy` le libère.
- `nav_history.c` possède l'historique de navigation et le changement de vue ; `nav.c` orchestre l'état et le focus ; `nav_destroy` libère l'historique.

À la fermeture, `main.c` libère le détail et la navigation, détruit la base, puis libère l'arbre GEDCOM.

## Particularités GEDCOM

La vue Citations est virtuelle : elle regroupe les nœuds `SOUR` imbriqués dont la valeur est un XREF. Les `SOUR` de niveau zéro restent des enregistrements Source. Tout préfixe de XREF est accepté; les citations sans XREF ne sont pas listées.

Les XREF d'enregistrements doivent être uniques. Les lignes mal formées ou sans parent valide sont ignorées avec un avertissement indiquant leur numéro de ligne; leur nombre est récapitulé avant l'ouverture de la navigation. La profondeur de parsing est limitée au niveau 62.

## Tests d'interface ncurses

Les tests ne lient pas la vraie bibliothèque ncurses. `src/ui/treeview.c` est testé via un **stub ncurses**
dans `tests/support/ncurses_stub.{c,h}` et `tests/support/stub_ncurses/ncurses.h`. Ce stub remplace les appels ncurses réels
par des doubles sans terminal, permettant de vérifier que `treeview_draw`, `treeview_draw_menu` et `treeview_pick`
ne crashent pas et se comportent correctement (`tests/ui/test_treeview.c`). Le CMakeLists.txt contient des règles spéciales
pour compiler et lier `test_treeview` avec le stub. `test_treeview.c` est exclu de `cmake --build build --target lint` et `cmake --build build --target cppcheck`
(incompatible avec le vrai `ncurses.h`).

Le même stub couvre `screen.c`, `panel_list.c`, `panel_detail.c` et `panel_citations.c`
(`tests/ui/test_screen_panels.c`), ainsi que `external.c` (`tests/ui/test_external.c`, avec la fonction de lancement
mockée via `external_set_launch_fn`). `screen_status.c`, `screen_prompt.c` et `screen_notice.c` sont également couverts
par des tests dédiés. Ne sont pas exercés par les tests unitaires : le cycle de vie ncurses (`screen.c`),
le rendu de `help.c` et l'exécution de `xdg-open` (ce dernier couvert manuellement).

## Portabilité Windows

Le projet est compilable pour Windows via MSYS2/MinGW avec l'option CMake `-DWINDOWS=ON`. La portabilité est gérée par :

- `core/utf8_console.c/h` : conversion UTF-8 vers la code page console (accents et bordures), sans forcer la sortie en UTF-8.
- `core/state.c`, `core/records.c`, `ui/screen.c`, `ui/external_target.c`, `ui/screen_status.c`, `view/nav_search.c` : normalisation des chemins et locale pour Windows.
- Les tests sensibles aux chemins Windows (`test_state`, `test_external`, `test_external_target`, `test_screen_status`, `test_nav_search`) sont désactivés sur Windows via `CMakeLists.txt`.

## CI et releases

- `.github/workflows/linux.yml` : compile le binaire Linux, exécute les tests et crée la release GitHub avec l'archive `gedview-<tag>-linux.tar.gz`.
- `.github/workflows/windows.yml` : compile `gedview.exe` via MSYS2 et publie l'archive `gedview-<tag>-windows.tar.gz` sur la même release.
- `.github/workflows/ci.yml` : pipeline complet (format, lint, cppcheck, tests, sanitizers, couverture).

Les deux archives contiennent le binaire, le dossier `lang/` et le fichier `LICENSE`. Elles sont attachées à la même release GitHub, déclenchée par un tag `v*`.
