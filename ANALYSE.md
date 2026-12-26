# Verdict

GedView est une visionneuse GEDCOM en C11 + ncurses compacte, lisible et fonctionnelle. Le dépôt est à `v1.0.1` (commit `b94b419`), avec un arbre de travail propre. Les 37 tests passent, `cppcheck`, `format-check` et les builds sanitizer/coverage passent également. Les deux lots P0 (recherche/filtre/mode arbre et erreurs d'allocation/lecture/BOM/nav_pedigree) ont été corrigés et committés.

## Vérifications réalisées

- `cmake --build build --target run_tests` : **37/37 tests passent**.
- `cmake --build build --target cppcheck` : **Built target cppcheck**.
- `cmake --build build --target format-check` : **Built target format-check**.
- Build ASan/UBSan/LSan : **37/37 tests passent** selon le build `build-asan`.
- Build coverage : **37/37 tests passent** ; `gcovr -r . build-cov --gcov-executable gcov` donne **87 % au total**, tests et vendor inclus.
- Couverture source plus faible sur les chemins UI/navigation : `src/view/nav.c` 66 %, `src/ui/screen.c` 69 %, `src/ui/input.c` 70 %, `src/ui/help.c` 64 %, `src/ui/session.c` 73 %, `src/ui/external.c` 43 % (les processus externes sont normalement peu testables).
- La cible `lint` est configurée avec `--warnings-as-errors=*` et exclut `tests/view/test_session.c` et `tests/view/test_treenav.c`. Un run complet est coûteux et n’a pas été terminé dans cette dernière passe, donc je ne la prends pas comme preuve de propreté absolue.
- Aucun test temporaire `/tmp/kilo` n’est plus nécessaire : les scénarios de recherche filtrée et de mode arbre/F/Échap ont été convertis en tests permanents (`tests/view/test_nav_search.c`, `tests/ui/test_input.c`).
- Les corrections P0 sont committées et poussées sur `origin/main` (`de23e73` → `b94b419`), tag `v1.0.1` créé et poussé.

## Points forts

- Architecture claire en `core/` (GEDCOM, base, état), `view/` (navigation, détail, arbre), `ui/` (ncurses), `i18n/` (catalogues) ; les frontières sont respectées.
- Parcours de test large : GEDCOM réel, intégration `parse → db_build → detail_build → nav`, stub ncurses, doubles `InputHooks`, tests de filtres accent-insensibles, saisie/backspace UTF-8, cycles d’ascendance, limite de générations, XREF dupliqués, validation des chemins externes.
- `external_target.c` / `external.c` évitent l’injection shell, valident URL HTTP(S), hôte, extensions média et résolvent les chemins avec `realpath` ; c’est un bon point de sécurité.
- Gestion raisonnée des limites GEDCOM : 16 Mo, niveau 62, `PEDIGREE_MAX_GENS`, borne des cycles, repli sur l’anglais, catalogues avec repli.
- Les tests vérifient réellement plusieurs cas limites et non seulement le “pas de crash” ; le framework Unity et le support de fixtures sont clairs.

## Constats par gravité

### 1. Recherche dans une liste filtrée : mauvais enregistrement (élevé) — CORRIGÉ

`src/view/nav_search.c` parcourt désormais la liste filtrée via `nav_filtered_raw_indices()` au lieu d'indexer directement `db->lists[nav->kind].items[i]` (liste brute). La sélection est stockée dans l'espace filtré, donc le bon enregistrement est choisi même après application d'un filtre.

- `nav_filtered_index()` et `nav_filtered_raw_indices()` exposés dans `include/gedview/view/nav.h`.
- Tests permanents ajoutés : `nav_search_uses_filtered_indices`, `nav_search_wraps_within_filtered_list`, `nav_search_keeps_the_selection_when_nothing_matches_with_filter`.

### 2. Mode arbre + `F` ouvre un filtre non rendu, et `Échap` ne ferme pas l’arbre (élevé) — CORRIGÉ

- `src/ui/input.c` : `F` et `x` sont consommés (ignorés) en mode arbre dans `handle_tree_key()` ; plus de panneau de filtre invisible, plus de frappes détournées vers l'édition du filtre.
- `Échap` et `A` appellent `nav_filter_close()` quand ils basculent l'arbre, pour qu'aucun filtre résiduel ne réapparaisse.
- Tests permanents ajoutés : `input_tree_f_key_is_ignored`, `input_escape_key_closes_the_ancestor_tree`.

### 3. Perte silencieuse de données et comportement indéfini sur échec mémoire / BOM (élevé à moyen) — CORRIGÉ

- `src/core/io.c` / `include/gedview/core/io.h` : `gedview_read_line()` distingue EOF (`0`) d'erreur d'allocation (`-1`). Le parseur et le catalogue ne traitent plus `-1` comme EOF.
- `src/core/gedcom.c` :
  - `append_value()` retourne `int` (1/0) au lieu de `void` ; l'échec `realloc` sur `CONC/CONT` est comptabilisé comme ligne ignorée au lieu de tronquer silencieusement.
  - BOM vérifié uniquement si `line_len >= 3` (plus de lecture hors limites sur BOM tronqué).
  - `free_tree` utilise `gedview_free` au lieu de `free` (cohérence avec `gedview_malloc`).
- `src/view/nav.c` : `nav_pedigree()` retourne `NULL` si `gedview_malloc` échoue (pas de déréférencement NULL).
- `src/view/treenav.c` : `treenav_move()` et `treenav_recenter()` gardent contre un `pedigree == NULL`.
- `src/i18n/catalog.c` : gère le retour `-1` de `gedview_read_line`.
- Tests permanents ajoutés : `parse_ignores_short_byte_order_mark_without_crash`, `parse_ignores_two_byte_byte_order_mark_without_crash`, `parse_returns_null_on_allocation_failure`, `nav_pedigree_returns_null_on_allocation_failure`.

### 4. Nommage incohérent des déplacements d’arbre (moyen) — NON CORRIGÉ

`src/view/pedigree.c:83-90` : `PED_CHILD` retourne `n / 2`, donc le **parent** ; `PED_PARENT` retourne `2n` ou `2n+1`, donc l’**enfant**. L’header `include/gedview/view/pedigree.h:31,54-56` dit au contraire “enfant, père sinon mère”. Le test `pedigree_move_child_goes_back_toward_the_root` (`tests/view/test_pedigree.c:230-245`) documente le comportement réel, mais le nom et le commentaire contredisent l’intention.

Côté clavier, `src/ui/input.c:49,52` mappe `KEY_LEFT` vers `PED_CHILD` (parent) et `KEY_RIGHT` vers `PED_PARENT` (enfant). Le comportement des flèches est peut-être voulu, mais l’API et la doc sont trompeuses ; un futur ajustement cassera probablement la logique. Correction : renommer en `PED_TO_PARENT`/`PED_TO_CHILD` (ou inverser l’implémentation) et mettre à jour header, tests et doc ; ajouter un test explicite des flèches.

### 5. UTF-8 incomplet et buffers de recherche fixes (moyen) — NON CORRIGÉ

`src/view/nav.c:28-45` : `utf8_next()` ne gère que les séquences 1 et 2 octets ; les caractères 3/4 octets (CJK, certains symboles, Latin-1 étendu) sont décodés incorrectement. `norm_cp()` ne couvre que le Latin-1 précomposé. `src/view/nav_search.c:16-39` utilise des tableaux `wchar_t[256]` et retombe sur `strncasecmp()` par octet si le texte dépasse la capacité ; ce repli n’est pas UTF-8-safe.

Conséquence : recherche/filtre et insensibilité à la casse peuvent échouer pour des caractères non Latin-1, même si l’affichage fonctionne. Les tests couvrent `é` (2 octets) et les octets UTF-8 du filtre, mais pas 3/4 octets ni les grands buffers. Correction : décodeur UTF-8 complet ou `mbrtowc`, buffers dynamiques/découpage, tests avec CJK/guillemets typographiques et termes longs.

### 6. État du filtre, barre d’état et i18n (moyen) — CORRIGÉ

- `nav_filter_toggle()` (`src/view/nav.c`) ne réinitialise plus `filter_applied` ni les champs/valeures : il ne reconstruit les champs que si `filter_count == 0`. Rouvrer le panneau avec un filtre déjà appliqué ou en brouillon conserve l’état. Test permanent ajouté : `nav_filter_toggle_preserves_state_on_reopen`.
- `nav_filter_close()` (`src/view/nav.c`) masque le panneau sans changer `filter_applied` ; `Échap` ne déclenche pas d’application automatique du brouillon (comportement conservé : le bouton « Filtrer » ou `Entrée` applique).
- `src/ui/screen_status.c` décide du statut avec `nav->filter_applied` au lieu de `filter_panel` : après application et fermeture du panneau, la barre indique toujours que le filtre est actif.
- Chaînes i18n : ajout des clés `LIST_FILTERED` (`" (filtré)"` / `" (filtered)"` /…), `CITA_PAGE` (`" (PAGE %s)"` / `" (page %s)"` /…), `ERR_DB_BUILD` (message d’erreur de construction de base) dans `include/gedview/i18n/i18n.h`, `src/i18n/catalog.c` et les six catalogues `.lang`. `src/ui/panel_list.c` utilise `T(S_LIST_FILTERED)`, `src/ui/panel_citations.c` utilise `T(S_T_CITA)` et `T(S_CITA_PAGE)`, `src/ui/session.c` utilise `T(S_ERR_DB_BUILD)`. Le footer d’aide (`src/ui/help.c`) reste codé en dur car il contient trois conversions `%d` ne pouvant pas passer la validation de format du catalogue.
- Documentation : `README.md` ligne 35 mentionne le filtre sur les individus et les familles ; la ligne de touches `F` indique « vue Individus ou Familles » ; la ligne « Les lettres sont case-sensitive… » précise que `A`, `F`, `G`, `/` sont des commandes majuscules. `panel_filter.c` documente bien le support des familles.
- Tests : `tests/ui/test_panel_list.c` et `tests/ui/test_panel_filter.c` vérifient désormais les chaînes anglaises par défaut (`"filter"` / `"Filter"`).

### 7. Tests et couverture : vulnérabilité aux régressions (moyen) — PARTIELLEMENT CORRIGÉ

- `input_tree_ignores_list_navigation_keys` inclut `/` entre les touches “ignorées”, mais `/` ouvre en réalité le prompt de recherche ; le test passe seulement parce que le fake prompt est annulé. Le nom et l’intention sont trompeurs.
- Les tests d’arbre vérifient surtout le non-crash et le pick ; il manque les assertions sur le contenu des cases, les connecteurs, les zones cliquables et le défilement.
- Aucun test pour : `Échap`/perte de filtre (nouvellement couvert partiellement), statut avec `filter_applied`, réouverture du panneau, UTF-8 3/4 octets, BOM court (nouvellement couvert), troncature de ligne longue/caractères pleine largeur, pourcentage catalogue en rendu, préservation des lignes malformées d’état.
- La couverture de ligne est globalement bonne (87 % total) mais les fichiers clés ont des trous ; la couverture comportementale est plus faible. La cible coverage doit être lue par source, pas seulement le total.

Correction : ajouter les tests de non-régression identifiés, renforcer les assertions de contenu/hits/statut, et viser les branches de navigation/filtre/UI, pas seulement les lignes.

### 8. Divers, faible à moyen — NON CORRIGÉ

- `src/ui/treeview.c:83-102` dessine des libellés de jusqu’à 96 octets dans une case de 26 colonnes sans troncature par largeur d’affichage ; les noms longs débordent vers les connecteurs/voisins, et les caractères pleine largeur ne sont pas pris en compte.
- `src/ui/treeview.c:133` construit un `Pedigree` complet (~160 Ko) sur la pile à chaque dessin, et `:197` un buffer `PopupLine` de plusieurs dizaines de Ko ; risque de pile sur Windows/stacks petites et calcul redondant à chaque frame. `nav->pedigree` conserve aussi un cache du même ordre de grandeur.
- `src/i18n/catalog.c:85-99` décode `\\n`/`\\\\` mais pas `%%` ; `valid_format` accepte `%%`, et le test attend `"100%%"` (`tests/i18n/test_catalog.c:274-284`). Cela fonctionne si le message est utilisé comme format printf, mais pas comme texte affiché avec `"%s"` ; sémantique à clarifier ou à décoder.
- `src/ui/screen.c:33-39` utilise `calloc` direct et `:50` `free`, alors qu’`AGENTS.md` impose les wrappers `gedview_*` ; `src/core/gedcom.c:58-68` utilisait `free(n)` pour un nœud alloué par `gedview_malloc` (corrigé dans ce lot : `gedview_free` est maintenant utilisé). Ce sont des violations de politique de maintenance, pas forcément des bugs à l’exécution.
- `src/core/records.c:27-35` contient un commentaire/NOLINT trompeur sur `trim_range()` ; le code est correct mais le nettoyage serait utile.
- CI : actions non pinées, `markdownlint` non piné, Windows seulement sur tags, job coverage qui ne lance pas `scripts/coverage.sh` ni n’upload de rapport. Les assets `media/acte-naissance.pdf` (592 octets) et `media/portrait-famille.svg` (603 octets) semblent être des placeholders.
- Tags : `v1.0.0` (premier commit) et `v1.0.1` (corrections P0 lot 1 et lot 2).

## Recommandations priorisées

1. **P0** : corriger la recherche sur liste filtrée (`nav_search.c`) et le mode arbre/`F`/`Échap` (`input.c`, `screen.c`) — **FAIT** (commits `de23e73`).
2. **P0** : propager les erreurs d’allocation/lecture dans le parseur et le lecteur de lignes, supprimer la troncature silencieuse `CONC/CONT`, tester l’OOM, corriger le BOM et ajouter le `NULL` check de `nav_pedigree()` — **FAIT** (commit `b94b419`).
3. **P1** : standardiser le décodage UTF-8 (3/4 octets) et les buffers de recherche ; corriger le nommage `PED_CHILD`/`PED_PARENT` et ses commentaires/tests.
4. **P1** : clarifier l’état filtre (brouillon/appliqué), le statut, le comportement d’`Échap`, les chaînes i18n restantes, et aligner README/AGENTS/tests (filtres familles, touches majuscules) — **FAIT** (P1 lot 1).
5. **P2** : tronquer les libellés d’arbre par largeur d’affichage, éviter les gros objets sur la pile, nettoyer `%%`/direct allocations/CI/media, et renforcer les tests sur les trous de couverture.

## Conclusion

Le code est propre, bien segmenté et les tests de base sont solides ; les lots P0 et P1 ont été corrigés, éliminant les principaux risques de mauvaise sélection, de perte de données sous OOM, de confusion d’interface en mode arbre, de comportement indéfini sur BOM tronqué et de perte silencieuse de l’état du filtre. Les défauts restant (P2 et quelques P1 non traités) concernent l’UTF-8 étendu, le nommage des déplacements d’arbre, quelques chaînes i18n restantes et des défauts de maintenance. Avec les corrections P2, le projet deviendra pleinement crédible pour une v1.0 grand public ; sans elles, il reste utilisable pour des GEDCOM simples et réguliers, mais fragile sur les fichiers volumineux, les filtres combinés, l’UTF-8 étendu et les parcours d’interface peu couverts.
