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

### 4. Nommage incohérent des déplacements d’arbre (moyen) — CORRIGÉ (clarification)

Vérification : la numérotation Ahnentafel fait que les parents de `n` sont `2n` (père) et `2n+1` (mère), et que **l’enfant** de `n` est `n/2`. Le code de `pedigree_move` est donc correct : `PED_CHILD` retourne `n/2` (l’enfant) et `PED_PARENT` retourne `2n`/`2n+1` (le père, puis la mère). Les identifiants `PED_CHILD`/`PED_PARENT` étaient donc justes pour l’Ahnentafel ; l’analyse initiale avait interprété `n/2` comme le parent.

Correction apportée (clarification plutôt que renommage de code correct) :

- `src/view/pedigree.c` : commentaire de `pedigree_move` explicitant la numérotation Ahnentafel (« parents de n = 2n/2n+1, enfant de n = n/2 ; PED_CHILD descend, PED_PARENT remonte »).
- `include/gedview/view/pedigree.h` : commentaire de `pedigree_move` mis à jour avec la même explication.
- `tests/view/test_pedigree.c` : le test `pedigree_move_child_goes_back_toward_the_root` (nom trompeur, il vérifie que PED_CHILD va vers l’enfant) a été renommé `pedigree_move_child_goes_to_the_child` avec un commentaire exact ; le test `pedigree_move_returns_same_when_target_does_not_exist` avait un commentaire corrigé.
- Le mapping clavier (`KEY_LEFT`→`PED_CHILD`, `KEY_RIGHT`→`PED_PARENT`) reste inchangé : il est cohérent avec le sens de l’arbre et n’était pas en cause.

### 5. UTF-8 incomplet et buffers de recherche fixes (moyen) — CORRIGÉ

- `src/view/nav.c` : `utf8_next()` décode désormais toutes les séquences RFC 3629 (1 à 4 octets) au lieu de ne gérer que 1/2 octets ; les suites invalides ou tronquées sont skippées un octet à la fois. Corrige le filtre (`contains_ci`) pour les caractères CJK/emojis.
- `src/view/nav_search.c` : `contains_case_insensitive()` alloue dynamiquement les buffers large (taille = longueur octet + 1, toujours suffisant) au lieu des tableaux fixes `wchar_t[256]`/`NAV_SEARCH_LEN` ; repli octet par octet conservé en cas d’échec d’allocation ou de UTF-8 invalide.
- Tests de non-régression ajoutés : `nav_filter_matches_three_and_four_byte_utf8` (filtre avec € 3 octets et emoji 4 octets) et `nav_search_finds_record_with_three_and_four_byte_utf8` (recherche avec € et emoji via `mbsrtowcs`). Les deux passent ; le premier était initially faux à cause d’une hypothèse d’ordre de liste corrigée par recherche de xref.

Reste hors périmètre de ce correctif : `norm_cp()` ne couvre que le Latin-1 précomposé (les caractères 3/4 octets ne sont pas des lettres accentuées usuelles) ; les buffers sont maintenant dynamiques mais la normalisation Unicode complète (NFD/NFC) n’est pas implémentée.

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
3. **P1** : standardiser le décodage UTF-8 (3/4 octets) et les buffers de recherche (`utf8_next`, `contains_case_insensitive`) ; clarifier le nommage/commentaires/tests `PED_CHILD`/`PED_PARENT` (identifiants corrects pour Ahnentafel, renommage du test trompeur) — **FAIT** (P1 lot 2).
4. **P1** : clarifier l’état filtre (brouillon/appliqué), le statut, le comportement d’`Échap`, les chaînes i18n restantes, et aligner README/AGENTS/tests (filtres familles, touches majuscules) — **FAIT** (P1 lot 1).
5. **P2** : tronquer les libellés d’arbre par largeur d’affichage, éviter les gros objets sur la pile, nettoyer `%%`/direct allocations/CI/media, et renforcer les tests sur les trous de couverture.

## Conclusion

Le code est propre, bien segmenté et les tests de base sont solides ; les lots P0 et P1 ont été corrigés, éliminant les principaux risques de mauvaise sélection, de perte de données sous OOM, de confusion d’interface en mode arbre, de comportement indéfini sur BOM tronqué et de perte silencieuse de l’état du filtre. Les défauts restant (P2 et quelques P1 non traités) concernent la normalisation Unicode complète (NFD/NFC), les chaînes i18n résiduelles (footer d’aide codé en dur), quelques défauts de maintenance et la couverture ciblée. Avec les corrections P2, le projet deviendra pleinement crédible pour une v1.0 grand public ; sans elles, il reste utilisable pour des GEDCOM simples et réguliers, mais fragile sur les fichiers volumineux, les filtres combinés et les parcours d’interface peu couverts.
