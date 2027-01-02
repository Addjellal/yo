# Reprendre le travail sur MatLibre

Fiche de passation d'une session à la suivante. À lire en premier ; elle
renvoie aux documents de fond : `etat.md` (ce qui est fait et ce qui
reste, par boîte à outils), `architecture.md` (comment l'interpréteur et
le rendu sont bâtis), `developpeur.md` (compiler, ajouter une fonction,
conventions), `reference-matlab/hors-fonctions.md` (ce qui diffère de
MATLAB, domaine par domaine).

**Dernière mise à jour : 1er janvier 2027.** La session du 1er janvier a
mené les PR 47 à 50 : la fin d'`uifigure` (`uiprogressdlg`,
`uicolorpicker`, le tri et le déplacement des colonnes d'`uitable`), la
fin de `matlab.unittest` (couverture, exécution parallèle, rapports parallèle (les objets y sont copiés) et la boucle du solveur de Simulink
en C++ ; puis les PR 51 à 60, de la branche oubliée aux classeurs Excel, aux
grandes matrices creuses et aux fonctions courantes. Ce qui vient et le cœur (les secrets de `webread`, `@methode`, la
pile de l'interpréteur, les puissances de matrices), puis le calcul
parallèle (les objets y sont copiés) et la boucle du solveur de Simulink
en C++. Ce qui vient ensuite est à la section 6, « Où l'on en est au
1er janvier ».

Avant elle : la session du 21 au 23 décembre a mené l'ordre de
`ecarts-clone.md` jusqu'à E60 compris (PR 20 à 36), celle des 24 et 25
décembre les PR 37 à 46 (tracés, éditeur de masque, `timer`, dates
écrites, suite d'`uifigure`, lettres accentuées).

Mise à jour précédente : 6 décembre 2026. Le but est désormais celui d'un
clone de MATLAB et de Simulink : ce qui l'en sépare est classé dans
**`ecarts-clone.md`** (soixante-six écarts, par domaine, avec l'ordre
suivi), à lire juste après cette fiche. La session des 1er-4 décembre y a
fait les points 1 à 4 : la lenteur sous Windows, le premier lot de
l'éditeur Simulink, le PNG des images, `private/`, `schur`. Celle du 6
décembre a fini E59 (la lenteur du bureau sous Windows n'était plus
propre à Windows) et fait le point 5, E15 : zoom, déplacement et rotation
à la souris dans les figures, puis, avec l'accord de l'utilisateur, E64
(les poignées de figure de MATLAB) et le point 6, E8 (`format short` au
plus près). La batterie complète passe, 59 tests sur 59, en 7 à 10
minutes, avec et sans LAPACK. La suite est le point 7, P43 (section 6).

## 1. Les règles du dépôt

- **Branche** : chaque session travaille sur la branche de développement
  que la session lui donne (celle des 1er-4 décembre :
  `assistant/zealous-mayer-nitzob`, fusionnée par la PR #9 ; celle du 6
  décembre : `claude/clone-figures-179656073718611`, la PR suivante), partie de `main`, sur
  `addjellal/yo`. On n'intègre à `main` que par une pull request, qu'on ne
  fusionne que sur l'accord de l'utilisateur, l'intégration continue
  verte. Le 21 décembre, l'utilisateur a donné cet accord d'avance pour
  les PR de la session qui remplissaient quatre conditions : relecture
  faite, batterie verte sur la fusion avec `main`, nuit verte, CI rapide
  verte. Le 1er janvier, il l'a donné pour de bon, avec la gestion du
  projet (section 6).
- **Tout commiter et pousser avant de rendre la main** : un hook d'arrêt
  le vérifie et relance la session tant qu'il reste des modifications.
- **Messages de commit** : en français **sans accents**, un titre
  « Domaine : résumé » (`Graphique : ...`, `Coeur : ...`,
  `Simulink : ...`), un corps qui dit le pourquoi et ce qui a été
  mesuré. Ils se terminent par les deux lignes d'attribution
  (`Co-Authored-By: ...` et `Claude-Session: ...`) que la session donne.
- **Langue** : code commenté, aide, documents et interface du bureau en
  français. Les erreurs et avertissements que lève une fonction de MATLAB
  ou d'une toolbox sont dans l'anglais de MATLAB (décision D3), une
  limite propre à MatLibre aussi. Les identifiants suivent MATLAB
  (`MATLAB:hg:InvalidProperty`) quand MATLAB en a un, sinon
  `MatLibre:domaine:Cause`, en français.
- **Lignes de 100 colonnes au plus**, en C++ comme en `.m`.
- **Chaque fiche d'aide** porte un bloc « Exemple : » ou « Exemples : »
  et une ligne « Voir aussi » : `tests/scripts/test_aide.m` exécute
  **tous** les exemples et exige le « Voir aussi ». Une valeur annoncée
  en commentaire d'un exemple (`pi   % 3.1416`) doit être juste : le test
  `aide_valeurs` (`outils/verifierValeurs.m`) la compare à ce que rend la
  ligne — un nombre à la précision où il est écrit, un tableau
  (`[1 0.5; 2 3]`), un texte exactement, `true` ou `false`. Les
  fonctions natives ont leur fiche dans `toolbox/aide/*.txt`, sous
  `### nom`.
- **Fonctions internes** préfixées `matlibre_` (elles n'existent pas dans
  MATLAB et le disent dans leur aide). Deux fichiers dont les noms ne
  diffèrent que par la casse (`addMF`/`addmf`) : l'un va dans le
  sous-dossier `homonymes/` du module.
- **La fidélité à MATLAB fait foi.** Quand un test encode un
  comportement propre à MatLibre et faux au regard de MATLAB, c'est le
  test qu'on corrige, en le disant dans le commit (exemples récents :
  `bar3` rend une poignée par colonne, `patch` un seul objet, `'r'` vaut
  `[1 0 0]`, `xticks` rend les graduations montrées).
- **Après un ajout ou un retrait de fonction**, régénérer la
  documentation :

  ```
  build/bin/matlibre --path toolbox outils/manques.m
  build/bin/matlibre --path toolbox outils/genererReference.m
  build/bin/matlibre --path toolbox outils/majComptes.m
  ```

  Le texte des écarts à MATLAB s'écrit dans
  `documentation/reference-matlab/hors-fonctions.md` ; `manques.md` en
  est tiré.

## 2. Construire et tester

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release      # une fois
cmake --build build -j4                             # tout, bureau Qt compris
build/bin/matlibre --path toolbox script.m          # lancer un script
build/bin/matlibre --path toolbox --path tests/scripts tests/scripts/test_graphique.m
cd build && ctest -j4 --timeout 7000 > log          # la batterie complète
cd build && ctest -LE lent -j4                       # sans les scripts lents : 3 min
cd build && ctest -R bureau                          # l'application de bureau, hors écran
```

- La batterie compte 81 tests (les 67 scripts, les vérifications C++, le
  bureau, ceux de la ligne de commande dont `console_terminal` sous un
  pseudo-terminal, `matlibre --test` sur des dossiers de tests, les
  valeurs des fiches d'aide, les doublons de noms) et dure **7 à 8
  minutes avec `-j4`**. `test_simulink` est
  coupé en quatre parts contiguës (`test_simulink`, `_catalogue`,
  `_domaines`, `_modeles`, de quatre à neuf minutes ; leurs fonctions
  d'aide dans `tests/scripts/simulink/`) ; `test_aide` tient en quatre
  minutes depuis que deux exemples de la logique floue n'en prennent
  plus sept ; ctest lance d'abord les plus longs. Les scripts de plus
  d'une minute portent l'étiquette CTest `lent` (liste dans
  `CMakeLists.txt`) : `ctest -LE lent` est la passe de travail.
- **LAPACK** : `MATLIBRE_LAPACK` (AUTO par défaut) l'emploie s'il est
  trouvé ; le conteneur a OpenBLAS (`libopenblas-dev`) — un conteneur
  neuf peut ne plus l'avoir : `apt-get install -y libopenblas-dev`, puis
  reconfigurer, la ligne « LAPACK et BLAS employes » doit paraître —,
  donc l'arbre `build` s'en sert. Le code d'algèbre écrit à la main se construit avec
  `-DMATLIBRE_LAPACK=OFF` ; un défaut qui ne paraît que d'un côté se
  cherche dans les deux arbres (zp2sos, lasso et Daubechies ont été
  trouvés ainsi). Sous Windows, la construction trouve l'archive
  Windows d'OpenBLAS dépliée dans `C:\OpenBLAS` (`construire.ps1
  -OpenBLAS` sinon) et livre `libopenblas.dll` et sa licence
  (`licences/OpenBLAS.txt`) avec les exécutables ; la nuit, sous Windows,
  construit ainsi.
- **L'intégration continue** (`.github/workflows/` à la racine du dépôt,
  décrite dans `installation.md`) refait à chaque poussée qui touche
  `matlab-libre/` une construction qui doit être **sans aucun
  avertissement**, puis `ctest -LE lent` ; chaque nuit, la batterie
  entière, sous ASan et UBSan, en couverture, sans Qt, sur macOS et
  Windows. La nuit ne tourne d'elle-même que depuis `main` ; elle se lance
  aussi à la main, ou en poussant une modification de son fichier. Après
  une poussée, regarder son résultat (outils GitHub de la session :
  `actions_list`, `get_job_logs`). Le runner n'est pas administrateur, le
  conteneur l'est : un test qui écrit hors de son dossier peut passer ici
  et échouer là-bas (c'est arrivé avec `tempdir`).
- **Une batterie dans un arbre à part** laisse l'arbre principal libre :
  `git worktree add /tmp/…/wt HEAD`, construire et lancer ctest là-bas ;
  on peut alors continuer d'écrire pendant qu'elle tourne.
- **Ne rien modifier pendant que la batterie tourne** : les `.m` de
  `toolbox/` sont lus au fil de l'exécution, et une fonction réécrite en
  cours de route fait échouer des tests qui n'ont rien à voir (c'est
  arrivé). Ne pas reconstruire non plus : le binaire change sous les
  tests.
- Les tests de cas de la littérature, un par boîte à outils, sont dans
  `tests/scripts/test_litterature.m` (49 boîtes à outils). Les exemples
  d'école, un par boîte, dans `exemples/toolboxes/` (`test_exemples.m`).
- La construction n'écrit **aucun avertissement** (les derniers, de
  `Base.cpp` et `Mat.cpp`, sont levés) ; l'intégration continue en refuse
  un nouveau.

### Outils de vérification

- `outils/profil.m` rejoue un script sous le profileur de MatLibre et
  écrit les quarante fonctions qui coûtent le plus :
  `MATLIBRE_SCRIPT=chemin/script.m build/bin/matlibre --path toolbox
  outils/profil.m`. Le test du bureau garde le script qui pose et simule
  tous les blocs quand `MATLIBRE_ESSAI_BLOCS` nomme un dossier ; c'est ce
  que fait la nuit. `MATLIBRE_CAPTURE_OUTILS=fenetre.png` y capture la
  fenêtre d'une figure avec sa barre d'outils.
- `outils/banc.m` est le banc de performance : vingt-quatre mesures
  (interpréteur, copie sur écriture, calcul vectoriel, algèbre linéaire,
  texte, rendu, `parfor`, Simulink), chacune vérifiée et comparée à sa
  référence ; un rapport au-delà de 3 est signalé.
  `build/bin/matlibre --path toolbox outils/banc.m`, une minute. La nuit
  de l'intégration continue le fait tourner sous Linux, macOS et Windows
  et l'écrit dans le résumé de chaque tâche : c'est là qu'on lit ce qui
  est lent sur un système et pas sur un autre.
- `outils/capturer.js` rend en PNG les SVG d'un dossier (Playwright et
  son Chromium sont installés dans le conteneur) :
  `node outils/capturer.js dossier_svg dossier_png`. Les figures
  s'écrivent avec `matlibre_svg()`. Les PNG se regardent avec l'outil de
  lecture d'images : c'est ainsi que chaque nouveauté graphique a été
  contrôlée, figure par figure.
- `outils/comparerImages.py avant_png apres_png` compare deux corpus au
  pixel (demande Pillow) : la façon de vérifier qu'un remaniement du rendu
  ne change pas l'image.
- `outils/vueFigure.sh script.m dossier_png` peint les figures d'un
  script dans la fenêtre du bureau (`VueFigure`), hors écran, pour les
  comparer au SVG.
- **Captures de l'application de bureau** :
  `MATLIBRE_CAPTURE=/chemin/fenetre.png build/bin/matlibre_tests_bureau`
  écrit, en fin de test, la fenêtre principale et celle de l'aide. Pour la voir vivre : `xvfb-run -a
  build/bin/matlibre-bureau &` puis `import -window root capture.png`
  (Xvfb et ImageMagick sont installés).
- **Contrôles de cohérence** : `outils/verifierDoublons.m` (deux `.m` de
  même nom, un `.m` qui masque une fonction native), `outils/audit.m`
  (aide, exemples, tests par boîte à outils), `outils/verifierExemples.m`
  (tous les exemples d'aide), `outils/verifierValeurs.m` (les valeurs
  qu'annoncent les exemples, « expr % valeur », comparées à ce que rend
  l'expression ; 1 870 valeurs, aucun écart, dans la batterie),
  `outils/couverture.sh` (le tableau de couverture gcov par fichier d'un
  arbre `-DMATLIBRE_COUVERTURE=ON` qui a tourné),
  `outils/eprouverNatives.sh` (chaque native appelée avec des arguments
  absurdes : une erreur MATLAB est juste, un plantage jamais ; 6 min 30 s
  depuis que le démarrage a été divisé par dix).
- **Fuzzeurs** (`outils/fuzz/`) : `fuzzer.py` abîme des `.m` du dépôt et
  les passe dans l'analyseur seul (`analyseSeule.cpp`, à compiler contre
  un arbre assaini, la commande est en tête du fichier) puis en exécute
  une partie ; `fichiersAbimes.py` fait relire des `.mat`, `.csv`,
  `.json`, `.slx`, images, sons, XML et Parquet abîmés.
- **Assainisseurs et couverture**, chacun dans un arbre à part :
  `-DMATLIBRE_ASSAINIR=ON` (ASan et UBSan), `-DMATLIBRE_ASSAINIR=thread`
  (TSan), `-DMATLIBRE_COUVERTURE=ON` (gcov). Sous ASan, passer
  `ASAN_OPTIONS=detect_leaks=0:allocator_may_return_null=1` ; compter un
  facteur 4 sur les durées (deux heures pour `test_simulink`). Un arbre
  construit hors du dépôt reçoit la toolbox par `MATLIBRE_TOOLBOX`, que
  CTest pose désormais pour tous les tests.
- **Vérifications croisées en Python** : les cas de la littérature ont
  été confrontés à des implémentations indépendantes. L'environnement se
  recrée ainsi (le scratchpad d'une session ne survit pas) :

  ```
  python3 -m venv /tmp/venv
  /tmp/venv/bin/pip install numpy scipy scikit-learn statsmodels pillow numfi fxpmath nltk
  /tmp/venv/bin/python -I script.py
  ```

  `libngspice.so.0` est installé (le hook de démarrage y veille) et se
  pilote par `ctypes` pour contrôler Simscape.

## 3. Ce qui a été fait dans les dernières sessions

| commit | contenu |
|---|---|
| `5c67b1a` → `7f78f6e` | Cas de la littérature, six lots, 49 boîtes à outils, chacun confronté à une référence publiée ou à une implémentation indépendante ; les résultats faux trouvés en route ont été corrigés (`ea52b93`, `933828e`). |
| `7335314` | Bureau : le ruban se replie quand la fenêtre rétrécit. |
| `4294110` | Collisions de casse (`homonymes/`), `dir` (`**`, plusieurs étoiles, `.` et `..`), et le générateur aléatoire de MATLAB : `rng(0); rand` rend 0.8147, `randn` 0.5377, comme la documentation (Mersenne Twister, ziggurat). |
| `c055708`, `bbe23bf` | Les tests et exemples qui ne tenaient qu'à la graine, rendus indépendants de la chance ; deux vrais défauts trouvés (`pcfitplane`, `mussv`). |
| `554052c` | Tableaux en copie sur écriture (`Tampon.h`) : passer un tableau de 16 Mo à une fonction ne le recopie plus (3,99 s → 0 s pour 200 appels). |
| `a9a20b9` | Une toile commune au SVG et à la fenêtre du bureau : le dessin n'est écrit qu'une fois. |
| `17ed9dd` | `scatter` propre (aires, couleurs par point, creux), la barre de couleurs dans ses huit positions avec étiquette et graduations, `xtickangle`/`ytickangle`, une graduation par barre, couleurs pures des lettres. |
| `9f0c666` | La perspective (`surf`, `mesh`, `plot3`, `scatter3`, `fill3`, `patch`, `bar3`, `stem3`, `quiver3`, `slice`, `meshc`...), l'interprète TeX des textes, `yyaxis` et `plotyy`. |
| `67fb95c` et suivant | Cette fiche, le banc de performance (`outils/banc.m`) et les outils de vérification du rendu (`outils/capturer.js`, `comparerImages.py`, `vueFigure.sh`). |
| `a8b2305` → `c0f5734` | **L'audit de reprise**, en douze volets (`audit-reprise.md`) : quarante-huit commits, dont trente-cinq corrections du code — résultats faux silencieux (anonymes, `zeros(1e10)`, creux, `histcounts`, `webread`, `system`, `addpath`, opérandes évalués deux fois), injection de commande dans `webread`, dix-huit courses de `parfor` (TSan), lecture hors bornes d'un `.mat`, lexeur bouclant sur `%{`, quatorze plantages de natives, perte d'un onglet du bureau — et l'indexation quadratique du chemin (démarrage 0,3 → 0,03 s, `parfor` vide 0,39 → 0,012 s). |
| `fad65a6` → `6bac121` | Les quatre décisions de l'audit (D1 à D4), P2 (les valeurs des fiches vérifiées dans la batterie, qui ont fait trouver `c2d`, `d2c`, `allmargin`, `biorwavf`, `normalize`, `fillmissing` faux) et P4 (« Did you mean »). |
| `7d75d91` | Plus aucun avertissement de compilation. |
| `7ea1245` | **P6** : l'intégration continue à la racine du dépôt (`matlab-libre-rapide.yml` à chaque poussée, `matlab-libre-nuit.yml` chaque nuit), l'étiquette CTest `lent`, `outils/couverture.sh`, le test `outils_doublons`. |
| `85efe68` | **P7** : `venir-de-matlab.md` ; en vérifiant chaque écart, trois documents qui disaient faux (héritage, paquets, `.slx`, coût d'une instruction). |
| `639d0b7` | **P3** : l'édition de la ligne de commande (`EditionLigne.h`) — flèches, historique filtré et gardé, Tab, Échap, la correction du « Did you mean » posée dans la saisie —, éprouvée sous un pseudo-terminal (`console_terminal`). |
| `5abfd63` | **P5** : LAPACK et BLAS facultatifs (`MATLIBRE_LAPACK`) pour le produit, `A\b` carré, `svd` et `eig` — `eig` symétrique 300×300 de 0,31 s à 6 ms ; le paquet `.deb` déclare ses dépendances. Il a fait trouver trois défauts : `zp2sos` (sections du premier ordre fausses, `cf549b6`), `lasso` (premier modèle du chemin non nul, `df83dd8`), Daubechies d'ordre élevé (`f4c1cca`). |
| `f3629df` | **P9** : `test_simulink` en quatre parts (la section 26, la moitié du temps, coupée elle-même) ; `test_aide` non coupé : deux exemples de `flou` en faisaient l'essentiel (`222a7ee`, 18 → 4 min). |
| `8c08b70`, `11fc163`, `66086a5` | **P40** : une poignée de fonction n'est plus écrite en `double` dans un `.mat` (avertissement, variable laissée) ; **P42** : `dbstop in f at 3` ; **P41** : les 77 dernières erreurs en français passent en anglais. |
| `075f958`, `4d97f45`, `c551dd2`, `abfefae`, `f0ba0c2`, `1f737f1`, `3b828d0`, `2aecde8` | Ce que la première intégration continue a montré : Windows ne compilait plus (`Systeme.cpp`) ; `tempdir` sans séparateur final ; la fusion FMA de clang sur ARM64 ; `fopen` en mode texte par défaut (Windows) ; un chemin symbolique de macOS dans `test_langage` ; un seuil de réactivité du bureau trop serré ; le test du bureau écrit sa console quand la bibliothèque échoue, ce qui a montré qu'il laissait le bureau dans un dossier effacé. |
| `4f12d7d`, `d0ade9d`, `bbb50f1`, `6b0f75f`, `68aa25d`, `3beca73`, `d590b4e` | Ce que la première nuit sur `main` a montré : sous macOS, l'interpréteur ne connaissait pas son chemin (`/proc` n'y existe pas), et le lanceur de `mcc` était vide ; sous Windows, `path` séparait ses dossiers par « : » au lieu de `pathsep`, et le test du bureau ne trouvait pas le greffon `offscreen` (le `qt.conf` de `windeployqt` envoie Qt dans `greffons/`, où n'est que `windows`) et restait suspendu sans rien écrire ; des seuils et des commandes de test (pôle double, Misra1a, `/tmp` en dur, `./prog` que `cmd.exe` ne lit pas, une minute d'attente pour un script qui en prend plus sous Windows). |
| `b5ff50a` | Le bureau : « Nouveau modèle » ouvre aussitôt un modèle vide, `untitled`, comme Simulink (il écrivait un script d'exemple dans l'éditeur, caché derrière la fenêtre), et un bloc glissé sur la feuille sans modèle ouvert en ouvre un (il était refusé) ; `matlibre_sl_nouveau` crée le modèle. |
| `224bcef`, `3f87b06`, `47c5229` | Ce que les nuits suivantes sur `main` ont montré : `parfor` recollait une concaténation dans l'ordre des travailleurs et non des itérations (`[v, k]` rendait 2 11 3 4 8…), défaut que seul ASan faisait paraître ; ASan, d'un seul tenant, dépassait son délai de 5 h 30 et passe en quatre parts parallèles, sans la détection des retours de pile qui coûtait un tiers du temps ; l'installation sous Windows n'emportait ni les DLL ni les greffons de Qt, et le bureau installé ne démarrait pas. |
| `3d71ad6`, `f26b7c1` | OpenBLAS sous Windows, pour qui construit avec le Qt de l'installateur officiel et son MinGW : la construction le cherche dans `C:\OpenBLAS` (l'archive `OpenBLAS-<version>-x64.zip` de ses versions) ou par `construire.ps1 -OpenBLAS`, copie sa DLL à côté des exécutables, et l'installation l'emporte avec sa licence BSD et celle de LAPACK ; la nuit Windows construit avec `OpenBLAS-0.3.28-x64.zip`. |
| `c29d6b4` | **`ecarts-clone.md`** : ce qui sépare MatLibre d'un clone de MATLAB et Simulink, soixante-trois écarts classés, et l'ordre (accordé). |
| `d3f1765`, `67c2fa3`, `5e17673` | **E59, la lenteur sous Windows** : chaque appel d'une native demandait au système le dossier courant puis un fichier absent ; la liste du dossier courant est gardée par « génération des fichiers ». Mesuré par la nuit sur les trois systèmes (banc ajouté, `numel` 200 000 fois : Windows 1,63 → 0,31 s, macOS 4,22 → 0,25 s, Linux 0,43 → 0,13 s). |
| `744a37f`, `66054c5`, `3059ec9`, `c93cd82`, `3e41981`, `e3308c0` | **L'éditeur Simulink, premier lot** : la bibliothèque sous les noms et familles de Simulink, avec recherche ; l'insertion rapide (double-clic sur le fond) ; copier, couper, coller ; tourner, retourner (et l'orientation gardée par le `.slx`, en `BlockRotation`/`BlockMirror`) ; le Scope qui s'ouvre sur ses courbes, et le menu du bloc. |
| `1872745`, `0cf7e34`, `fe2e3f8` | `isequal([], 16)` rendait vrai (un scalaire comparé à chaque élément) ; **le PNG** en lecture et en écriture, sans dépendance, avec un vrai compresseur DEFLATE ; ses fichiers de référence écrits par Pillow. |
| `b26ee14`, `a7652f2`, `5dd7636` | `run` d'un chemin relatif et `mfilename` ; **les dossiers `private/`** ; **`schur`, `hess`, `sylvester`**. |
| `315d420`, `3fe0bb8`, `d66912d` | **E59, fini** : la boucle d'attente du test du bureau tournait à vide et prenait un cœur au calcul (15,2 → 8,9 s) ; une table de `matlibre_sl_physique` rebâtie à chaque appel coûtait 2,7 s sur 8,7 ; la durée lue par la nuit était prise pendant la batterie. Sous Windows, le bureau seul fait le script en 8,1 s (58,4 s le 5 décembre), la console en 8,7 s, avec le profil de Linux. `outils/profil.m` et `MATLIBRE_ESSAI_BLOCS` : le script rejoué sous le profileur, chaque nuit, sur les trois systèmes. |
| `c17da46`, `79e2bdf` | Trouvés en route : `toc(t)` ignorait son argument (`sim` lance un `tic`) ; `xlim('auto')` posait les bornes [97 117], et `zoom out` avec lui — `xlim`, `ylim`, `zlim` prennent `'manual'` et `'mode'` ; `figure(f)` refusait l'objet figure. |
| `e9884d7` | `plot(Y)` d'une matrice ne traçait qu'une courbe (les colonnes bout à bout), `plot(x,Y)` aussi pour `x` en ligne, et le style se perdait : une courbe par colonne (ou par ligne), comme MATLAB. |
| `6e90420` | **E64 : les poignées de figure** — `figure` rend l'objet `matlab.ui.Figure` ; numéro et objet s'emploient l'un pour l'autre (`get(1,'Name')`, `double(f)`, `f == gcf`) ; `groot` ; Color (peint), NumberTitle (« Figure 1: Nom »), Visible (pas de fenêtre), Tag ; une poignée s'affiche par ses propriétés, comme MATLAB (`crochetVueGraphique`). `ishghandle`. |
| `24a501f` | **E8 : `format short`** — dix colonnes par nombre, facteur commun dès 1000, entiers mêlés de `NaN`, complexes `1.0000 + 2.0000i`, `1e10` en exponentielle ; `num2str` d'un tableau par l'algorithme de MATLAB. |
| `94a0994` | **E15 : la souris dans les figures** — molette, glisser (déplacer un axe plan, tourner un axe en perspective), double-clic, la barre d'outils (loupe, loupe arrière, main, rotation, restaurer la vue) ; `zoom on`, `pan on`, `rotate3d on` choisissent l'outil ; le geste entre dans la figure du moteur (`Moteur::reglerVue`), `xlim` et `view` le rendent. Le dessin dit où il pose chaque axe (`Toile::cadreAxe`). `view(30,40)` à la console repeint enfin la fenêtre. |
| `1e6745f`, `4dac3dd`, `4bf8175` | La nuit du 9 décembre était rouge : `test_simulink_modeles` et `test_simulink_domaines` écrivaient et lisaient le même `untitled.mat` (blocs To File et From File) dans le dossier commun de `ctest -j4`. Chaque script de ctest a désormais son dossier, `build/essais/<nom>` (créé à la configuration : reconfigurer si on l'efface). LAPACK écrivait « illegal value » sur une matrice vide (`zeros(0)\zeros(0,1)`, `svd(zeros(0,3))`) : dimension directrice au moins 1, et la SVD complète d'une matrice vide garde ses bases unitaires (test dans `test_matrices`). |
| `97a87d0` → `7285161` | **E16 : l'export des figures en PNG**, sans dépendance — `print -dpng`, `saveas`, `exportgraphics`, la toile tramée sans Qt, une police de traits Hershey embarquée, l'anticrénelage ; **E10** : les couleurs relues en triplet ; `UserData` des figures, des axes et des objets. Deux écritures hors bornes trouvées par la revue de sécurité. (Équipe B.) |
| `5557ae6` → `fa722f4` | **E21 : `uicontrol`**, `uipanel`, `uibuttongroup`, vrais widgets du bureau, rappels dans le fil de calcul, `uiwait`/`uiresume`/`waitfor`, `guidata`, `findobj` sur tout l'arbre ; **E22 : les boîtes standard**. La nuit macOS a fait trouver une figure publiée à moitié construite (`7050dab`). (Équipe C, PR 15, qui remplace la PR 11.) |
| `3830086` → `753903d` | **P43, troisième étape** : cumuls, tris, ensembles, `mod`/`rem`/`idivide`, opérations sur les bits, `typecast`, deux-points exacts sur les entiers de 64 bits ; **E3** : attributs d'accès des classes ; **E4** : événements et écouteurs ; **E5** : `matlab.unittest`, en langage MATLAB (`toolbox/matlab/+matlab/+unittest`), et `matlibre --test`. Trouvé par la nuit : la pile manquait avant la limite de 400 appels (plantage sous Windows, dont la pile est de 2 Mo, et sous ASan) — `exigerPile` et `FilPile` (`src/coeur/Pile.cpp`), fils de calcul à 64 Mo, réserve de 64 Mo des exécutables Windows. Une revue `code-review` au niveau max puis une xhigh y ont trouvé 22 défauts, tous corrigés. (Équipe A, PR 13, fusionnée le 14 décembre en `62a50f3`.) |
| `15ff432` → `6091cc0` | **E67** : `figure`, `gcf` et `clf` laissent la figure sans axe, qui naît au premier tracé ; `title(ax,…)`, `xlim(ax,…)`, `legend(ax,…)`… visent leur axe sans en créer ailleurs, `title(ax,…)` rend le titre de `ax`, `delete` d'un axe garde l'axe courant. Le test des gestes du bureau, qui échouait au hasard sous charge, attend que la vue montre le moteur (la vue était parfois redimensionnée par la mise en page). (Équipe B, PR 17, fusionnée le 14 décembre en `a216a8b`.) |
| `ed36766` → `418766c` | **E17** : `shading interp` en vrai dégradé (mailles découpées en triangles unis, même image en SVG, PNG et fenêtre) ; l'éclairage — `light`, `lighting`, `material`, `camlight`, FaceLighting, AmbientStrength…, normales —, couleurs vérifiées contre NumPy ; `lighting phong` lu `gouraud` avec un avertissement (pages Surface et Patch). **E18** : `ginput` au bureau (Suppr et Retour arrière retirent le dernier point, choix propre à MatLibre), `datatip`, `datacursormode`, le bouton du curseur de données ; un clic sans outil **ajoute** une bulle (la page montre des bulles persistantes), le curseur remplace sauf avec Maj. **E72** : `plot(ax,…)`, `surf`, `hold(ax,…)`, `cla(ax)`… visent `ax` sans en faire l'axe courant. Une relecture `code-review` (high) a trouvé sept défauts, tous corrigés avec un test (`00a28a8`, `4ee3230`, `418766c`). (Équipe graphiques, PR 19, fusionnée le 20 décembre en `e4ec01a`.) |
| `524c577` (PR 20) | **E68**, **E70** et `'noemptymatch'` : les valeurs par défaut des propriétés évaluées une fois par classe (100 000 constructions : 0,51 → 0,21 s), `\<` et `\>`, les cellules de motifs dans `regexprep`, `path(p)` qui remplace. |
| `9ead305` (PR 21) | **E35, E37, E39, E38 réduit, E65** : brancher un fil, Ctrl+G, renommer sur la toile, annotations et zones, simulation pas à pas (une seule simulation suspendue, au bit près celle de `sim`). |
| `79f9965` (PR 23) | **Le point 11** : `jsondecode` et `jsonencode` natifs, messages d'erreur de MATLAB, `animatedline`, `colororder`, `textscan`, `tcpclient`, `serialport`, `dictionary`, `missing`, JPEG, `VideoReader` et `VideoWriter` ; au bureau, l'éditeur de variables, les fichiers modifiés ailleurs, les colonnes de l'espace de travail. |
| `6ef7798` (PR 24), `2137d1a` (PR 25), `ec735c7` (PR 26), `6ee2802` (PR 27) | **Le moteur Simulink** : E44 (`Simulink.Mask`), E45 (`operpoint`, `findop`, `linearize`, et l'optimisation qu'ils demandent), E43 (signaux de taille variable), E42 (blocs arithmétiques en C++, 823 simulations identiques au bit près). |
| `4a662c2` (PR 28) | **E60** : `return`, `break` et `continue` sans exception C++, scalaires sans allocation ; l'affectation indexée garde la classe du tableau. |
| PR 29 | **E47** : diode, interrupteur, MOSFET canal N, transistor NPN, butées et frottements ; le réseau résolu en C++ par la méthode de Newton. |
| PR 30 | Un moteur d'expressions régulières propre (`std::regex` n'est plus employé par `regexp`), creux qui restent creux, `onCleanup` qui suit la vie de l'objet, égalité et tri des poignées. |
| PR 31 | **E69** et les blocs `arguments` (jusque-là lus sans être appliqués), validateurs, `import`, options de `max`, `min` et des cumuls. |
| PR 32 | **E71** : tests en fonctions, sections d'un script, paramètres, contraintes de `verifyThat`, `log` ; `err.stack` porte toute la pile. |
| PR 33 | **Les petits défauts** : causes, rapport et pile d'une `MException` ; destructeur `delete` d'un objet handle ; `unique` et `fieldnames` d'une table ; littéraux `0x…` et `0b…` entiers ; entiers de 64 bits exacts dans les arrondis, `find`, `repmat`, `median`, `sprintf('%x')`… ; le débogueur (conditions, `if error`, `dbstep n`, `dbquit`, un script lancé d'une fonction) ; gain matriciel d'une matrice, période de Signal Specification (`SigSpecEnsureSampleTimeMsg`). |
| PR 36 | **La fin d'E71** : fixations (`Fixture`, `applyFixture`, `SharedTestFixtures`), `onFailure`, `TestRunner` et ses greffons (arrêt au premier échec, journal, avertissements, greffons à soi), rapports JUnit, TAP et HTML ; `diary`, qui n'écrivait rien, tient son journal ; les avertissements et `fprintf(2, …)` arrivent dans la fenêtre de commandes du bureau ; `mkdir`, `rmdir`, `setenv` et les formats de `datetime` suivent leurs pages. |
| PR 34 | **E23** : `uifigure` et une vingtaine de composants (`src/bibliotheque/ComposantsApp.cpp` pour le modèle, `src/bureau/CoucheApp.cpp` et `WidgetsApp.cpp` pour la fenêtre), la grille, les onglets, `uiaxes`, `uialert` et `uiconfirm`. |
| PR 35 | **Le reste d'E38** : `Simulink.sdi` (passages, signaux, canaux, comparaison avec tolérances, archivage, export), et sa fenêtre (`src/bureau/FenetreInspecteur.cpp`) ; `mlock` et les variables persistantes, `inputname` dans une méthode. |
| PR 37 | **E73, E74 et E75** : `f(ax, …)` et `'Parent'` pour tous les tracés ; un tracé sans `hold on` remet l'axe à neuf ; chaque tracé rend l'objet de sa page. Une série (`Serie`, dans `include/matlibre/Graphique.h`) porte sa `sorte`, ses propriétés communes et les siennes ; `src/bibliotheque/ObjetsTraces.cpp` tient les classes et les propriétés communes, `ProprietesTraces.cpp` ce que chaque sorte ajoute et refait, `GraduationsAxes.cpp` les graduations. Un objet fait de plusieurs séries (un contour) a une série maîtresse, les autres la nomment (`maitre`). `histcounts`, `histcounts2` et `accumarray` d'après leurs pages. |
| la suivante | **E77** : `src/bibliotheque/ListeProprietes.cpp` tient la table des propriétés et de leurs valeurs, où `get(h)`, `set(h)` et `set(h,nom)` puisent : une propriété neuve s'y ajoute, et `test_get_set` l'éprouve (chaque valeur annoncée doit s'écrire et se relire). `AspectTextes.cpp` tient l'aspect des textes (`AspectTexte` et `TexteAxe` dans `Graphique.h`). Ce que la page d'un objet n'a pas se refuse : tables de `ProprietesTraces.cpp` (`proprieteAdmise`, `communeAbsente`). |
| la même | **E76** : `src/graphique/PlaceAxes.cpp` tient toute la place d'un axe — `placeDemandee` (ce que l'axe demande, sans rien mesurer), `disposerAxe` (ce que ses textes, sa légende et sa barre lui laissent), `conteneurAxe` (la zone du panneau qui le porte) ; `dessinerAxe`, `Position`, `OuterPosition` et `TightInset` y puisent, l'écran et l'export donnent donc la même place. Un axe a un `conteneur` ; au bureau, chaque panneau qui en porte a sa `VueFigure`, sous ses contrôles (`poserAxesConteneurs`). |
| celle d'après | **E78** : une disposition (`Mosaique` dans `Graphique.h`) est un `Axes` d'une sorte à part (`cadre`), rangée dans `Figure::mosaiques` et non parmi les axes ; le titre de `sgtitle` aussi, dans `titresCommuns`. `src/graphique/PlaceMosaiques.cpp` calcule la grille et la boîte de chaque tuile (`placerMosaiques`), `src/bibliotheque/Mosaiques.cpp` tient `tiledlayout`, `nexttile`, `sgtitle` et leurs propriétés. Un axe, une barre ou une légende posés dans une disposition portent une `Tuile` ; `disposerAxe` prend alors la boîte que la disposition lui tient. |
| celle de `timer` | **Les minuteries** : `toolbox/matlab/timer.m` tient les propriétés, `src/bibliotheque/Minuteries.cpp` l'heure et les rappels. Tout ce qui attend (`pause`, `uiwait`, `wait`, l'invite de la console par `LecteurLignes::definirRepos`, le bureau au repos par `Moteur::programmerRappels`) passe par `traiterRappels` et `prochainRappel`, qui réunissent les minuteries et les liaisons TCP/série : un rappel d'une nouvelle sorte s'ajoute là. **`get` et `set` des classes** `matlab.mixin.SetGet` : `src/bibliotheque/ProprietesObjets.cpp`. |
| PR 41 | **La suite d'E23** : un fichier par famille dans `src/bibliotheque` (`ArbreApp.cpp`, `DateApp.cpp`, `MenusApp.cpp`, `StylesApp.cpp`, `TableauApp.cpp`, `DefilementApp.cpp`) pour le modèle ; dans `src/bureau`, `CoucheApp.cpp` pose les composants, `WidgetsApp.cpp`, `TableauApp.cpp`, `MenusFigure.cpp` et `PinceauStyle.cpp` les dessinent. Les gestes de souris s'éprouvent par `tests/bureau/test_uifigure_*.cpp`, sur `BancUifigure.h`. |
| PR 43 et 44 | **Les dates écrites** : `toolbox/types/datetime.m` lit un tableau de textes colonne par colonne (`motifDe`, `lire`) ; une date impossible y est un texte illisible. **Les formats** : `formatMatlab` (`EntreeSortie.cpp`) sert `sprintf`, `fprintf`, `error`, `warning` et `compose` ; un opérateur neuf s'ajoute là. |
| PR 46 | **Images, liens et barres d'outils** : `ImagesApp.cpp` (`uiimage`, `uihyperlink`) et `BarresApp.cpp` (`uitoolbar`, `uipushtool`, `uitoggletool`) dans `src/bibliotheque` pour le modèle, `ImagesApp.cpp` et `BarresFigure.cpp` dans `src/bureau` pour la fenêtre. Un événement qui change l'état d'un composant incrémente sa `revision`, sans quoi la fenêtre garde l'ancien dessin. |
| PR 45 | **E79** : un `char` range des unités UTF-16, une par élément ; `Valeur::texte` les lit d'un UTF-8, `versTexte` les rend en UTF-8, et une `string` reste en UTF-8. Le code commun est dans `include/matlibre/Unites.h`. Une fonction qui compte ou rend une position compte des unités (`versUnites`), jamais `texte.size()` ; `isletter` et `isstrprop` prennent toute lettre : pour un nom ou une adresse, écrire `[A-Za-z0-9_]`. Un `.mat` d'avant se reconnaît à son en-tête (`MATLIBRE,` contre `MATLIBRE-UTF16,`). |

**La session du 7 au 12 décembre** a travaillé en équipes : un
coordinateur (Opus, effort high) et trois sous-sessions dans le nuage,
chacune sur sa branche et sa PR — A langage (Opus, xhigh), B graphiques
(Opus, high), C interfaces (Opus, high). `get_session` a confirmé le
modèle servi. Ce qu'on en retient :

- Trois sous-sessions Opus en parallèle atteignent la limite d'usage de
  cinq heures en une vingtaine de minutes : trois équipes au plus, et
  prévoir la reprise après la remise à zéro.
- Les agents `critique-code`, `critique-interface` et `suggestion` de
  `.claude/agents/` sont écrits pour le simulateur de circuits et
  tournent par défaut sur Sonnet : prendre `general-purpose` en donnant
  le modèle (`opus`) et la consigne de relecture.
- Le filtre de permissions d'une sous-session refuse
  `git push --force-with-lease`, donc le rebase de sa branche. Deux
  issues sans réécrire la branche d'un autre : si la fusion est propre,
  comparer l'arbre que l'équipe a testé (`git rev-parse <tête>^{tree}`)
  à celui de la fusion (`git merge-tree --write-tree origin/main
  <branche>`) et fusionner la PR telle quelle s'ils sont égaux (PR 12) ;
  sinon, l'équipe pousse son rebase sur une nouvelle branche, ce qu'elle
  ne fait qu'avec l'accord de l'utilisateur donné dans sa propre
  session, et une PR nouvelle remplace l'ancienne (PR 15 pour la 11).
- Le dépôt n'a pas GraphQL : `gh api` en REST. Sortir une PR du
  brouillon : `gh api -X POST repos/Addjellal/yo/pulls/<n>/ccr/ready_for_review`.
- Le quota : deux sous-sessions Opus en parallèle épuisent la limite de
  cinq heures en une trentaine de minutes, et la limite de sept jours
  s'en ressent (elle était presque atteinte le 14 décembre, avec une
  remise à zéro le vendredi 18). Depuis le 12 décembre, une seule équipe
  tourne à la fois ; une équipe arrêtée par la limite se relance après la
  remise à zéro, d'un message.
- La nuit d'une branche se lance par `gh api -X POST
  repos/Addjellal/yo/actions/workflows/matlab-libre-nuit.yml/dispatches
  -f ref=<branche>` ; une nouvelle demande sur la même branche annule la
  nuit en cours. Elle dure deux heures (ASan, couverture) : la lancer une
  fois la branche stable. La nuit seule trouve ce qui ne se voit que sous
  Windows ou macOS (la pile de 2 Mo de MinGW, la mesure de pile de macOS).

**La session du 19 au 21 décembre** : un coordinateur et trois
sous-sessions Opus — graphiques (effort high), langage (xhigh), Simulink
(high) —, deux à la fois au plus, puis trois quand les deux premières
attendaient leur nuit. Ce qu'on en retient de plus :

- Chaque équipe atteint la limite de cinq heures en trois à quatre
  heures de travail ; elle s'arrête sans prévenir (`get_session` le dit :
  « You've hit your 5-hour limit · resets … »). On la relance d'un
  `send_message` après l'heure annoncée. Un rappel programmé
  (`send_later`, toutes les deux heures) est le filet : une équipe qui
  finit ou s'arrête n'écrit pas toujours.
- **Relire chaque PR avant de proposer la fusion** : `code-review` au
  niveau high, sur le numéro de la PR, a trouvé sept défauts réels dans
  la PR 19 et quatre dans la PR 20, que leurs équipes avaient laissés
  passer, batterie verte. Renvoyer les constats à l'équipe, qui vérifie
  chacun sur le code et la page MathWorks avant de corriger (l'un d'eux
  était à moitié faux).
- Repasser ici la batterie sur la **fusion** des PR entre elles
  (`git merge-tree`, puis un worktree où l'on fusionne), pas seulement
  sur chaque branche : la PR suivante n'est plus testée par la CI une
  fois `main` avancé.
- **La fusion d'une PR demande l'accord explicite de l'utilisateur** :
  le filtre de la session refuse `gh api -X PUT …/pulls/<n>/merge` sur un
  accord vague (« fais au mieux ») ; l'utilisateur l'autorise pour la
  commande exacte, une PR à la fois.
- La nuit seule a trouvé un écart de `std::regex` entre la libc++ de
  macOS et la libstdc++ de Linux (correspondances vides) : une
  bibliothèque standard n'est pas la même partout.

**La session du 21 au 23 décembre** : un coordinateur Opus qui a écrit
lui-même une bonne part des lots, avec deux équipes au plus. Ce qu'on en
retient de plus :

- **Empiler les PR** : chaque lot part de la branche du précédent, sa PR
  le dit (« à fusionner après… »). Tant que `main` n'avance que par ces
  fusions, `git merge-tree --write-tree origin/main <tête>` rend l'arbre
  de la tête : la batterie et la nuit de la branche valent pour la
  fusion, sans rien repasser.
- **Ne plus pousser sur une branche dont la nuit tourne** : la nuit
  repart de zéro. Un correctif trouvé après coup part avec le lot suivant.
- **Les machines macOS de GitHub** manquent souvent : la tâche est
  annulée au bout d'un quart d'heure sans avoir commencé. Relancer les
  seuls échecs : `gh api -X POST
  repos/Addjellal/yo/actions/runs/<id>/rerun-failed-jobs`.
- **La relecture trouve toujours quelque chose** : sept défauts
  importants ou plus par lot, batterie verte. Elle passe avant la nuit.
- **Lire la page avant de l'écrire dans un commit ou une fiche** : deux
  fiches d'aide écrites de mémoire disaient faux, et une citation
  attribuée à une page n'y était pas. Une phrase citée se copie de la
  page ; quand la page se tait, `hors-fonctions.md` le dit.
- `\b` n'est pas une borne de mot dans `regexp` : c'est un retour
  arrière, comme dans MATLAB (`\<` et `\>` bornent les mots).
- **Windows refuse d'effacer le dossier courant**, et sous macOS le
  dossier temporaire passe par un lien (`/var`, qui est `/private/var`) :
  un test qui compare `pwd` à un nom tiré de `tempname` y échoue.
  `TMPDIR` posé sur un lien reproduit le second cas sous Linux.
- **Une branche confrontée à une autre se fusionne passage par passage** :
  `git checkout --ours <fichier>` jette aussi les changements de l'autre
  qui n'étaient pas en conflit ; `git merge-file --ours` ne tranche que
  les conflits.
- `long` n'a que 32 bits sous Windows : `std::int64_t` pour ce qui
  compte des éléments ou des octets.

**La session du 1er janvier** : un coordinateur et deux équipes, Opus,
la limite de la semaine suivie à chaque réveil. Ce qu'on en retient de
plus :

- **Un constat de relecture se reproduit avant d'être renvoyé** : un
  arbre construit sur la tête de la PR, un script de dix lignes par
  constat. L'équipe reçoit la cause, la ligne et l'essai, et ne cherche
  pas ce qui est déjà trouvé.
- **Une équipe à 300 000 jetons se remplace** au lieu de corriger : sa
  relève lit un fichier et un message, pas toute l'histoire.
- **L'accord de fusionner ne se transmet pas** d'une conversation à
  l'autre : le filtre a refusé la fusion de la PR 47 tant qu'elle ne
  s'appuyait que sur la section 7 de cette fiche. Le coordinateur le
  demande à l'utilisateur, dans sa propre conversation, PR par PR.
- **Seule la nuit essaie Windows et macOS**, et elle y trouve des
  défauts : `_popen` y garde un verrou, et un `webread` en parallèle
  bloquait `system`.
- **Un test du bureau attend ce qui distingue le nouvel état de
  l'ancien** : « une boîte est là et la console est libre » était déjà
  vrai avec la boîte d'avant, entre deux commandes, et
  `bureau_uifigure_progres` échouait parfois.
- Un objet `handle` copié « sur place » (un seul ouvrier) vit dans
  l'interpréteur de l'appelant : son `delete` y ferme les fichiers de
  l'original. Les boucles à un seul ouvrier s'essaient à part.

## 4. Les pièces récentes, et où elles sont

- **Rendu graphique** — `include/matlibre/Toile.h` déclare la toile
  (traits, polygones, rectangles, cercles, textes en morceaux, découpe).
  `src/graphique/Dessin.cpp` dessine un axe plan ; `Espace.cpp` un axe en
  perspective (projection de `viewmtx`, boîte étirée, tri du peintre) ;
  `Tex.cpp` coupe un texte en morceaux selon le TeX de MATLAB ;
  `ToileSVG.cpp` écrit le SVG ; `src/bureau/VueFigure.cpp` contient la
  toile Qt. `src/graphique/Commun.h` partage les aides entre plan et
  espace. Le modèle (séries, axes, figure) est dans
  `include/matlibre/Graphique.h` ; les fonctions de tracé dans
  `src/bibliotheque/TracesGraphiques.cpp` ; les poignées et leurs
  propriétés dans `src/bibliotheque/PoigneesGraphiques.cpp`.
- **Les tests du SVG lisent des formes précises** : la boîte d'un axe
  s'écrit `<rect ... fill="white" stroke="#222"/>`, une ligne `<path`,
  la couleur d'un texte est son dernier attribut (`fill="#FFFFFF">blanc`),
  un exposant `<tspan baseline-shift="super"`. `ToileSVG` les garde ;
  les changer casse `test_graphique`.
- **Générateur aléatoire** — `include/matlibre/Aleatoire.h` et
  `src/coeur/Aleatoire.cpp` ; `rng`, `rand`, `randn`, `randi`,
  `randperm` dans `src/bibliotheque/Base.cpp`.
- **Copie sur écriture** — `include/matlibre/Tampon.h`. Une fonction
  native qui ne fait que lire son argument le prend par référence const
  (`const Valeur& v = args[0]`) : lu par une copie non const, `v.re[k]`
  détache le tampon (voir `architecture.md`).
- **Calcul parallèle** — `src/coeur/Parallele.cpp` (`analyserParfor`, les
  fils sont créés à chaque `parfor`), `src/bibliotheque/Parallele.cpp`.
- **Expressions régulières** — `src/bibliotheque/ExpressionReguliere.cpp` :
  l'analyse du motif et la recherche, pour `regexp`, `regexpi` et
  `regexprep` ; `std::regex` n'y entre plus.
- **Simulink en C++** — `src/bibliotheque/SimulinkNatif.cpp`
  (`matlibre_sl_natif`) avance dans la liste des blocs et rend la main au
  premier qu'il ne connaît pas ; `matlibre_sl_executer('natif', false)`
  le coupe, et `test_simulink_natif` compare les deux calculs au bit près.
- **Simscape** — `src/bibliotheque/ReseauPhysique.cpp` résout les
  équations du réseau à chaque étape (Newton, tangente exacte).
- **Blocs `arguments`** — `src/coeur/Validation.cpp` applique tailles,
  classes et validateurs aux entrées d'une fonction et aux propriétés
  d'une classe.
- **`matlab.unittest`** — `toolbox/matlab/+matlab/+unittest` :
  `TestCase.m`, `TestRunner.m` (l'exécution, étape par étape, à travers
  les greffons), `+fixtures`, `+plugins`, `+constraints` pour
  `verifyThat`, `+internal` pour la découverte, le filtrage, les
  paramètres et ce que les greffons partagent (`Session`, `retenir`) ;
  `src/bibliotheque/Tests.cpp` lit les fonctions et les sections d'un
  fichier de tests.
- **Base de données** — `toolbox/base-de-donnees/` : des tables en
  mémoire (`dbTable`, `dbSelect`...) sauvées en CSV.

## 5. L'audit de reprise

**L'audit des 21 et 22 novembre 2026 est fait** : `audit-reprise.md`.
Ce qui suit en reste la méthode, pour le prochain ; les faits cités sont
ceux d'avant cet audit, et le rapport dit ce qu'ils sont devenus.

Avant d'ajouter quoi que ce soit, une session qui reprend fait le point
sur tout ce qui peut profiter à l'application, et le rend écrit dans
`documentation/audit-reprise.md`. Chaque constat y porte : ce qui a été
vu, la preuve (commande, mesure, capture, scénario qui le déclenche), la
gravité, et ce qui a été fait — corrigé, avec le commit, ou proposé, avec
un coût estimé.

### Outils d'analyse disponibles dans le conteneur

ASan, UBSan et TSan (`-fsanitize=address,undefined`, `-fsanitize=thread`
avec gcc), `valgrind` (memcheck, callgrind pour le profil), `clang-tidy`,
`clang-format`, `gcov`, Xvfb et ImageMagick (`import`), Playwright et
Chromium (`outils/capturer.js`). Absents : `cppcheck`, `lcov`, `perf`,
la chaîne MinGW (la construction pour Windows ne s'éprouve donc pas ici).
Le CMake a ses options pour les assainisseurs et la couverture
(`-DMATLIBRE_ASSAINIR=ON` ou `thread`, `-DMATLIBRE_COUVERTURE=ON`), et
`outils/fuzz/` ses fuzzeurs. L'exécution de code MATLAB téléchargé a été
refusée par le garde-fou de la session pendant l'audit : du code réel se
passe dans `analyseSeule` (analyse sans exécution).

### Les douze volets

1. **Construire** et vérifier qu'aucun avertissement nouveau n'apparaît
   (ceux de `Base.cpp`, `Mat.cpp`, `Math.cpp`, `Statistiques.cpp` sont
   connus), puis la même chose avec `-Wall -Wextra -Wshadow
   -Wconversion` pour mesurer la dette, sans tout corriger.
2. **La batterie complète** (81 tests) et le bureau (`ctest -R bureau`).
   Un test rouge est le premier travail : en trouver la cause — défaut
   réel, ou test qui ne tenait qu'au hasard — avant toute autre chose.
3. **La santé de la mémoire et des fils** : construire avec ASan et
   UBSan et repasser la batterie (au moins le cœur, les graphiques,
   Simulink et le bureau) ; TSan sur `test_parallele.m` et `parfor` ;
   `valgrind` sur quelques scripts longs pour les fuites. Toute lecture
   hors bornes, tout comportement indéfini, toute course est un défaut à
   corriger.
4. **La robustesse** : `outils/eprouverNatives.sh` (chaque native appelée
   avec des arguments absurdes : une erreur MATLAB est juste, un plantage
   jamais) ; un fuzzeur maison de l'analyseur et de l'interpréteur
   (fichiers `.m` tronqués, mutés, imbriqués à l'excès, très longs) ;
   les cas limites (vide, NaN, Inf, complexe, entiers, tailles énormes,
   chaînes Unicode) ; des fichiers abîmés en lecture (`.mat`, `.csv`,
   `.json`, `.slx`, images, audio) ; l'application de bureau devant un
   calcul qui ne finit pas, une figure de dix millions de points, un
   fichier qui disparaît.
5. **Le banc** (`outils/banc.m`) : comparer aux références ; une mesure
   plus lente d'un facteur 1,5 se regarde, d'un facteur 3 se cherche
   (régression, ou machine différente : le dire). Puis profiler les
   points chauds (`valgrind --tool=callgrind`) et dire ce qui les
   accélérerait. Le banc du 21 novembre 2026 montre déjà où MatLibre est
   lent face à MATLAB :
   - l'algèbre linéaire dense est écrite à la main, sans LAPACK : `eig`
     d'une matrice symétrique 300×300 prend 0,27 s, `svd` 0,44 s, quand
     MATLAB y met quelques millisecondes ;
   - `jsondecode` de 4000 nombres prend 0,6 s ;
   - un `parfor` coûte 0,23 s de démarrage, même vide (section 6) —
     l'audit l'a ramené à 0,012 s : c'était l'indexation quadratique du
     chemin, non la création des fils ;
   - une boucle scalaire tourne à 0,4 µs le tour : c'est un interpréteur
     à parcours d'arbre, sans compilation à la volée.
   La durée de la batterie elle-même (`test_simulink` : 25 minutes) freine
   chaque correction : la raccourcir sans rien perdre est un gain.
6. **Les conflits** :
   - avec la branche par défaut : `git fetch origin main` puis
     `git rev-list --left-right --count origin/main...HEAD` et
     `git merge-tree --write-tree origin/main HEAD` (le 21 novembre :
     0 commit de retard, 29 d'avance, fusion sans conflit) ;
   - de noms : `outils/verifierDoublons.m` (doublons, masquages du
     natif), et les collisions de casse que `test_aide.m` refuse ;
   - de comportements : deux chemins qui devraient s'accorder et ne le
     font pas. Un exemple, réglé depuis (décision D1) : un modèle
     Simulink créé par `m = new_system('m')` partait en `ode1` au pas de
     0,01, quand `new_system('m')` partait, comme Simulink, en
     `VariableStepAuto` — d'où un intégrateur faux de 5e-3 sur un sinus,
     là où ode45 donne 3e-10. Les deux partent désormais en
     `VariableStepAuto`.
7. **La fidélité à MATLAB sur du vrai code** : faire tourner des
   programmes MATLAB réels — les exemples de la documentation publique
   de MathWorks, des projets libres sous licence permissive — et relever
   ce qui échoue ou diffère ; confronter les résultats numériques à des
   références indépendantes (NumPy, SciPy, statsmodels) ; relire des
   fichiers produits par MATLAB et Simulink (`.mat` v5 et v7, `.slx`).
   MatLibre est sous licence MIT : rien ne se copie d'un code GPL (les
   tests d'Octave, par exemple) ni de MathWorks — on s'en sert comme
   référence de comportement, on n'en reprend pas une ligne.
8. **Le logiciel** : relire le code des grands ajouts récents (`Toile`,
   `Dessin.cpp`, `Espace.cpp`, `Tex.cpp`, `Tampon.h`, `Aleatoire.cpp`)
   en cherchant les défauts réels, avec le scénario qui les déclenche ;
   `clang-tidy` sur ces fichiers ; mesurer la couverture des tests
   (`gcov`) pour trouver le code que rien n'exerce ; repérer les fichiers
   devenus trop gros (`TracesGraphiques.cpp` dépasse trois mille lignes)
   et le code mort ; vérifier la couverture fonctionnelle
   (`outils/manques.m`, `outils/audit.m`).
9. **Le design** :
   - les figures : rendre en PNG un corpus varié (tracés plans, barres,
     images, contours, légendes, sous-figures, 3D, TeX) et le regarder
     face à ce que MATLAB montre (couleurs, polices, marges, graduations,
     vues 3D) ; comparer la fenêtre (`outils/vueFigure.sh`) au SVG ;
   - l'application de bureau : capturer la fenêtre principale, l'éditeur,
     la console, l'aide, l'éditeur Simulink, et juger lisibilité,
     cohérence visuelle, encombrement, contrastes, tailles de police,
     thème sombre, écrans à haute densité.
10. **L'ergonomie pour l'utilisateur** : se mettre à la place de trois
    personnes — l'utilisateur de MATLAB qui change d'outil, l'étudiant
    qui découvre, l'ingénieur qui lance des scripts en ligne de
    commande — et parcourir ce qu'elles font, en notant chaque friction :
    - **premier contact** : installer, lancer la console et le bureau,
      trouver de l'aide (`help`, `doc`, le navigateur d'aide, la
      recherche), comprendre ce qui manque par rapport à MATLAB ;
    - **le travail courant** : écrire un script dans l'éditeur,
      l'exécuter, lire une erreur et aller à la ligne fautive, déboguer
      (points d'arrêt, pas à pas, espace de travail), tracer et
      retoucher une figure, l'exporter, bâtir et simuler un modèle
      Simulink, ne rien perdre si l'application se ferme ;
    - **les messages** : une erreur dit-elle quoi, où, et comment s'en
      sortir ? MATLAB propose « Did you mean: plot? » pour une faute de
      frappe (`plt(1:3)`) ; MatLibre aussi, désormais. Les messages de
      MATLAB sont en anglais, ceux propres à MatLibre en français : le
      mélange se voit, et se discute ;
    - **la ligne de commande** : options, codes de retour, sortie lisible
      dans un terminal et dans un journal, historique et complétion de
      la console ;
    - **la rapidité ressentie** : démarrage de la console (0,2 à 0,26 s
      le 21 novembre, 0,03 s depuis l'audit), premier tracé, première simulation, ouverture du
      bureau, réactivité pendant un long calcul, possibilité de
      l'interrompre ;
    - **l'accessibilité** : clavier seul, contrastes, agrandissement,
      lecteur d'écran.
    Un défaut était déjà trouvé : `matlibre -q` (et `--quiet`), annoncé
    par `matlibre --help`, n'était pas lu — corrigé par l'audit
    (`81ee733`).
11. **La documentation** : le README et les comptes qu'il annonce sont-ils
    justes ? Manque-t-il un guide de démarrage pour qui vient de MATLAB,
    un guide de migration (ce qui diffère, ce qui manque), des tutoriels
    par domaine ? Les fiches d'aide ont-elles des exemples utiles, et
    pas seulement exécutables ? Le vocabulaire français est-il le même
    d'une fiche à l'autre ?
12. **La distribution et la maintenance** : construire depuis zéro en
    suivant `installation.md`, avec et sans Qt ; regarder ce que donnent
    l'installation et la désinstallation ; l'intégration continue
    (`.github/workflows` à la racine, depuis P6) tourne-t-elle, et
    ses nuits sont-elles vertes sur les trois systèmes ? un journal des
    versions, un guide de contribution ; ce qui touche au système, au
    réseau et aux fichiers (`system`, `webread`, l'écriture de fichiers)
    se fait-il sans surprise et sans danger pour l'utilisateur ?

### Rendre compte

Corriger tout de suite ce qui est un défaut avéré — test rouge, résultat
faux, plantage, lecture hors bornes, course, conflit, régression du
banc, option ou commande qui ne fait pas ce qu'elle annonce —, chacun
dans son commit, la batterie repassée avant de pousser. Pour le reste —
améliorations du logiciel, de la performance, du design, de
l'ergonomie, de la documentation, de la distribution —, un tableau
classé par intérêt pour l'utilisateur, par coût et par risque, à
soumettre avant de s'y mettre. Ce qui ajoute une dépendance (LAPACK,
SQLite, HDF5), change un comportement que l'utilisateur voit, ou
remanie un gros fichier se décide avec l'utilisateur. À la fin, mettre
à jour cette fiche et `etat.md`.

## 6. Ce qui reste, par ordre d'intérêt

### Où l'on en est au 1er janvier

**En pause quand la semaine atteint 50 %** : plafond donné par l'utilisateur
le 1er janvier au soir (« fait jusqu'à 50 % », après 40 %), avec un bilan
final. Rien ne reprend, pas même un rappel programmé, avant qu'il le dise.

**L'utilisateur confie la gestion du projet au coordinateur**, le 1er janvier
(« je te fais entièrement confiance pour tout gérer à partir de maintenant
concernant ce projet ») : une PR qui remplit les quatre conditions de la
section 7 se fusionne sans redemander. Le plafond de la semaine reste.

**Le soir du 1er janvier, cinq PR de code, de 56 à 60** (leur état dit si elles
sont fusionnées ; la dernière, la 59, se pose sur les quatre autres) :

- **56** : la fin de la branche oubliée — dictionnaires `.sldd`,
  `Simulink.LookupTable` et `Breakpoint`, objets de bloc, de ligne et de port,
  boucle algébrique des sous-systèmes virtuels, API de Stateflow (`sfnew`,
  `sfroot`, `Stateflow.Chart`…) ;
- **57** : les classeurs Excel réels (`.xlsx`), lus et écrits ; `.flac` refusé
  au lieu d'un WAV sous un faux nom ;
- **58** : trois défauts anciens. Sur un système en français, le bureau passait
  le point décimal en virgule (`strtod("2.5")` rendait 2) ; `c{i,2} = v`,
  `s(i).a = v`, `a(i,j,k) = v` recopiaient tout le tableau à chaque écriture ;
  sous macOS, deux commandes lancées au même instant se volaient leur tube ;
- **60** : les grandes matrices creuses sans matrice pleine (100 000 × 100 000
  et 500 000 non-nuls : de 0,01 à 120 ms, contre 74 Go demandés), et l'algèbre
  qui rend un `single` pour un `single` ;
- **59** : les fonctions courantes qui manquaient (plus bas).

L'ordre de `ecarts-clone.md` est fait, sauf E61 et ce qui suit ; `uihtml`
est laissé de côté, décision de l'utilisateur du 1er janvier (il
demanderait Qt WebEngine) : ne plus reposer la question.

**Ce que les petits défauts ont laissé :**

- `startat` retarde encore la minuterie dont le propre `StartFcn` est lent : son
  délai part de la fin du `StartFcn` ; et aucune page lue ne dit si `datestr`
  arrondit la seconde (notre choix) ou la tronque ;
- un écouteur dont le rappel capture sa source, ou une poignée de fonction
  imbriquée rangée dans une variable qu'elle cite, reste en mémoire : il
  faudrait un ramasse-miettes des cycles ;
- les tableaux de modèles linéaires (`sys(:,:,k) = ...`, `stack`) n'existent
  pas ; ils se refusent au lieu de se perdre ;
- un signal [1 N] vaut un vecteur dans un gain `Matrix(K*u)` : MatLibre ne
  distingue pas un vecteur sans orientation d'une matrice d'une ligne ;
- `dbstop if naninf` et `if unsuppressed output` se refusent ;
- quelques fonctions calculent encore en double au-delà de 2^53 (liste
  dans `hors-fonctions.md`).

**D'abord, ce qu'a montré la mesure du 1er janvier** (`couverture-reelle.md`,
faite sur les listes de MathWorks, et non sur les nôtres) :

1. les fichiers qui mentent sans rien dire : il reste `save -v7.3`, qui écrit
   un fichier de niveau 5 sous ce nom ;
2. les fonctions de MATLAB absentes, environ 650 hors matériel avant la PR 59,
   qui a fait les plus courantes : Bessel, Airy, `expint`, `legendre`, `fftn`,
   les changements de coordonnées, `bsxfun`, `clip`, `rmse`, les motifs de texte
   (`digitsPattern`, `extract`), `verLessThan`, `smoothdata`, `RandStream`,
   `daspect`, `polarhistogram`, `isosurface`, `streamline`, `dde23` et `ddesd`.
   Corriger d'abord E85 (`groupsummary` rend ses sorties dans le mauvais
   ordre), refaire la mesure, puis suivre la liste ; `readtimetable` et
   `writetimetable` manquent aussi.

**La branche oubliée est reprise** : `claude/matlab-open-source-clone-b1vz9m`
(`88a73c38`), dix-huit commits d'octobre et novembre jamais venus dans `main`.
Les PR 54 et 56 en ont repris tous les lots, sauf les masques (lot 99) et
l'inspecteur de données (lot 104), refaits autrement dans `main` (PR 24 et 35).
Elle n'a été ni modifiée ni effacée : ne pas l'effacer. Les 73 fusions des PR 4
à 51, rejouées, n'ont rien perdu d'autre.

**Puis, par intérêt :**

1. **Ce qui manque au calcul parallèle** : `parallel.pool.DataQueue`,
   `afterEach`, `parallel.pool.Constant`, une table de fichiers ouverts
   par ouvrier. Et de petits défauts : `for x = zeros(0,3)` ne fait
   aucun tour au lieu de trois (le corriger dans `TypeN::Pour` casse
   deux boucles de la toolbox qui reçoivent un vide 0x1,
   `matlibre_sl_compiler.m` vers 2845 et `TestRunner.m` vers 369 : voir
   la taille du vide que rendent `unique` et `setdiff` ; et `find` rend 0x1
   sans résultat depuis la PR 60 : « for k = find(colonne) » ferait un tour).
2. **Ce qui manque à l'éditeur de masque** (E41, PR 38) : la disposition
   des contrôles (`Layout`), les conteneurs, boutons, textes et tables de
   la palette (`Simulink.dialog`), le volet des contraintes.
3. **Simulink, hors de la boucle en C++** : les solveurs implicites et à
   pas multiples, les réseaux physiques, `MATLAB Function` et les remises
   externes restent à leur vitesse d'avant (PR 50).
4. **E61**, l'algèbre écrite à la main : OpenBLAS étant livré sous Linux
   et Windows, son intérêt a baissé.
5. **Un `single` qui devient un double** dans `fft`, `conv`, `filter`,
   `polyfit`, `polyval`, `roots`, `poly`, `std`, `trapz`, `interp1`,
   `normalize`, `gmres`.
6. **Les matrices creuses** : `prod`, `cumsum`, `mean`, `reshape` et `sort`
   passent encore par une matrice pleine ; `S(:)` est refusé au-delà de
   2^31 - 1 éléments ; `sprand` visite chaque case ; `S\b` rend du plein.
7. **Stateflow et l'API de Simulink** : la liste est à E80 et E81.
8. **Les formats** : le codec FLAC (E58), `save -v7.3` (HDF5), un champ de CSV
   entre guillemets qui contient un saut de ligne.

**Ce que la soirée a appris.** Comparer au hasard deux chemins qui doivent
donner le même résultat (creux et plein, avec et sans la boucle C++) trouve en
une minute ce que les essais écrits à la main laissent passer : un complexe
perdu dans un creux vide, que 180 tirages sans ce cas n'avaient pas vu. Et une
tâche macOS « annulée » sans machine se relance seule
(`actions/runs/<id>/rerun-failed-jobs`), une fois la nuit finie.

### Le détail, du 14 décembre

**Depuis décembre 2026, la suite est le tableau `ecarts-clone.md`**, dans
l'ordre de sa dernière section, accordé par l'utilisateur. Ses points 1 à
6 sont faits, et E64 (section 3) ; le point 8 (E21, E22) et E16 en entier
le 11 décembre, avec E10 et `UserData` ; la troisième étape du point 7
(P43) et le point 10 (E3, E4, E5) le 14 décembre (PR 13), avec E67
(`figure` sans axe d'office, PR 17). Les lots suivants de l'équipe
graphiques, E17 (éclairage 3D, `shading interp`) et E18 (`datatip`,
`ginput`), attendent la remise à zéro du quota de la semaine. Accordé le
14 décembre, lot à part : E68 (les valeurs par défaut des propriétés,
évaluées une fois par classe comme dans MATLAB). Trouvés par l'équipe
langage, à reproduire : E69 à E71 ; par la relecture de la PR 17 : E72. Ce qui reste de P43 (fonctions encore
en double) est listé dans `hors-fonctions.md`. Le détail qui suit date
du 6 décembre. Le **point 7, P43** (`int64` exacts,
accordé) a fait sa première étape le 6 décembre : le stockage
(`Entiers64.h`, des 64 bits exacts dans le tampon, effacés par toute
écriture), l'affichage, l'arithmétique et les comparaisons sur 128 bits,
les déplacements (indexation, écriture, concaténation, transposée, par
une « ombre » numérotée), le texte et les `.mat` ; puis `sum` et `prod`
(`'native'` exact, un `single` qui reste `single` — un entier donne un
double par défaut, comme dans MATLAB), `max`, `min`, `abs`. La suite :
`cumsum`, `cumprod`, `sort`, `unique`, `idivide`, `bitshift` et les
`bit*`, `typecast`, les deux-points — chacun lit `entierExact` et rend
`valeurEntiers64` ; le test est dans `test_numerique` (section « int64 et
uint64 exacts »). Puis le second lot de l'éditeur Simulink, etc. Un
reste d'E64 : les valeurs par défaut de `groot`, qui avertissent sans
rien faire (`UserData` est fait, `8b38c3c`). Une piste de performance vue au profileur :
lire une cellule `persistent` de 416 éléments coûte encore 0,1 ms (la
table de `matlibre_sl_physique`, 4 681 lectures) — une cellule semble
recopiée élément par élément au lieu d'être partagée ; à regarder avec
P13 (E60).

Ce qui suit, d'avant décembre, reste vrai pour le détail des sujets ; le
tableau dit où chacun se place.

**Les quatre décisions de l'audit sont appliquées** (`audit-reprise.md`,
section 14, dit ce qui a été fait) : D1, un modèle Simulink neuf part en
`VariableStepAuto`, par valeur comme par nom ; D2, MatLibre démarre en
`format short` ; D3, les erreurs et avertissements des fonctions de
MATLAB et des toolboxes sont en anglais — l'aide, l'interface et les
identifiants `MatLibre:` restent en français —, et les tracés de
l'automatique portent les titres de MATLAB ; D4, ni invite ni bannière
quand l'entrée n'est pas un terminal. Un test qui vérifie un message
cherche un fragment de l'anglais, ou l'identifiant.

**Puis les propositions de l'audit**, classées dans son tableau. Sont
faites P2, P4, P6, P7, P3, P9, P5 et les constats P40, P41, P42 (section
3, et la fin d'`audit-reprise.md`).

**L'intégration continue est verte.** La nuit lancée sur `main` après la
fusion de la PR #6 (`efd6066`, le 30 novembre) passe ses dix tâches :
batterie entière avec LAPACK, construction sans Qt avec l'installation
et les archives, TSan, couverture, macOS et Windows — bureau et
installation compris —, et ASan en quatre parts, qui tiennent de 45 min
à 1 h 50 (d'un seul tenant, ASan dépassait 5 h 30) ; depuis la PR #7, la
tâche Windows construit avec l'archive Windows d'OpenBLAS. Une tâche rouge
désormais est un défaut, non un réglage. Chaque nuit écrit dans son
résumé, pour les trois systèmes, la durée du script du bureau qui pose et
simule tous les blocs — pendant la batterie, puis le bureau seul — et ce
même script rejoué à la console sous le profileur (`outils/profil.m`) :
c'est là qu'on lit ce qui serait lent sur un système et pas sur un autre
(E59, `ecarts-clone.md`).

**La suite du tableau** : P10 (le PNG sans dépendance), P11
(`jsondecode` natif), P13 (un scalaire sans allocation), P38, P12, P15…
et **P43** (`int64` et `uint64` exacts), accordé mais non commencé : les
entiers sont rangés en `double` partout — opérations, indexation,
concaténation, affichage, conversions, réductions, `.mat`, `sprintf` —,
et un stockage exact sur 64 bits est un chantier de plusieurs sessions.
Le plan : un tampon d'entiers à côté de `re` pour les seules classes
`int64` et `uint64`, une couche d'accès, puis les opérations une à une,
chacune avec son test (`intmax('int64')` s'affiche
`9223372036854775807`, `int64(2)^62 + 1` reste exact, la saturation,
`idivide`, `bitshift` sur `uint64`, `typecast`, l'aller-retour en `.mat`).
P22, les détails de l'affichage en `format short`, reste haut dans la
liste.

Les suites d'avant l'audit restent, avec ce qu'il en a appris :

1. **Un pool de travailleurs persistant pour `parfor`.** Le coût fixe
   d'un `parfor` vide est tombé de 0,23 s à 0,012 s quand l'audit a
   supprimé l'indexation quadratique du chemin (`c16566f`) : il venait de
   là, non de la création des fils. Un pool garde un intérêt — un état et
   une table des fichiers propres à chaque travailleur, comme les
   processus de MATLAB —, mais il n'est plus pressé (P1 de l'audit).
2. **L'algèbre linéaire écrite à la main**, le repli quand OpenBLAS
   manque. LAPACK est employé quand il est là (P5), sous Windows aussi
   désormais. Sans lui, mesuré le 1er décembre sur la même machine :
   produit 1000×1000 0,37 s (OpenBLAS 0,025 s), `A\b` 1000 0,62 s
   (0,020 s), `inv` 500 0,18 s (0,007 s), `eig` symétrique 300 0,33 s
   (0,004 s), `eig` quelconque 300 0,17 s (0,038 s), `svd` 300 0,29 s
   (0,016 s). L'égaler n'est pas en vue (ses noyaux sont en assembleur),
   mais l'essentiel de l'écart tient aux algorithmes : `eig` symétrique
   par Jacobi (la réduction tridiagonale puis QR le diviserait par 10 à
   30), le LU de `A\b` parcouru par lignes dans un rangement par colonnes
   (par colonnes puis par blocs : 5 à 10), le produit ni découpé en blocs
   ni réparti sur les cœurs (3 à 6), `svd` par Jacobi (Golub-Kahan :
   environ 5). Remanie `AlgebreLineaire.cpp` : à décider avec
   l'utilisateur, la batterie passée avec et sans LAPACK.
3. **L'interface SQL de la Database Toolbox** : `sqlite`, `database`,
   `fetch`, `sqlread`, `sqlwrite`, `execute`, `close`. `libsqlite3-dev`
   est installé dans le conteneur ; la construction pour Windows
   (`outils/mingw.cmake`) devra soit trouver SQLite, soit embarquer
   l'amalgame `sqlite3.c`, soit construire sans ces fonctions en le
   disant. Les tables en mémoire existantes (`dbTable`...) restent.
4. **`get(h,'Color')` rend un code `'#FF0000'`** là où MATLAB rend le
   triplet `[1 0 0]` (idem `MarkerFaceColor`, `FaceColor` quand c'est
   une couleur). Les deux s'écrivent déjà ; changer la lecture touche
   `findobj` et des tests qui comparent des chaînes.
5. **L'API d'acquisition de MATLAB** : `addinput`, `read`, `write`,
   `start` manquent ; `addAnalogInput`, `readData`, `writeData` en
   tiennent lieu (`toolbox/acquisition`).
6. **Les limites du rendu**, toutes écrites dans `hors-fonctions.md` :
   - perspective : deux faces qui se traversent ne sont pas découpées
     (algorithme du peintre) ; `shading interp` donne la moyenne d'une
     maille au lieu d'un dégradé ; pas d'éclairage ; `bar3h` garde des
     barres verticales ; `slice` coupe sur le plan de grille le plus
     proche au lieu d'interpoler ;
   - texte : l'interprète `'latex'` n'est que du TeX sans dollars
     (`\frac`, `\sqrt{}` ne sont pas mis en page) ; un texte en cellule
     s'écrit sur une ligne ;
   - légende : `AutoUpdate` et `NumColumns` acceptés sans effet ; une
     légende de surface montre un trait ;
   - les étiquettes de graduation ne s'inclinent pas d'elles-mêmes quand
     elles se chevauchent ;
   - axes polaires sans graduation angulaire du cadre, `histogram2` en
     carte et non en barres, bandes de `contourf` posées en champ
     continu ;
   - pas d'interaction à la souris (zoom, rotation 3D, curseur), pas de
     format `.fig`.
7. **Interface utilisateur** : App Designer et GUIDE absents.

## 7. Pour démarrer un nouveau chat

Pour **la suite du clone**, coller ce message :

> Reprends le projet MatLibre : dépôt `addjellal/yo`, dossier
> `matlab-libre`, branche `main`. Tu es le coordinateur : travaille de
> façon autonome. Lis d'abord, en entier,
> `matlab-libre/documentation/reprise.md`, puis `ecarts-clone.md` (le
> tableau de ce qui sépare MatLibre d'un clone de MATLAB et Simulink),
> `etat.md`, `architecture.md`, `venir-de-matlab.md` et `developpeur.md`.
>
> Regarde d'abord les PR ouvertes et les derniers résultats de
> l'intégration continue (rapide et nuit : Linux, macOS, Windows, ASan,
> TSan, couverture) ; finis ce qui est ouvert, corrige ce qui est rouge.
> Ensuite, suis la section 6 (« Où l'on en est au 1er janvier »), la
> liste par intérêt. Pose-moi en une seule fois,
> au début, les questions qui demandent mon accord, chacune avec ta
> recommandation.
>
> Pour chaque PR : la relire avec `code-review` au niveau high et
> corriger ; la batterie complète (`ctest -j4 --timeout 7000`, dans un
> git worktree, en Release), sans avertissement, sur sa fusion avec
> `main` ; la nuit lancée sur la branche, et verte ; la CI rapide verte.
> Une PR qui remplit ces quatre conditions est prête : fusionne-la, et
> dis-le-moi en la nommant. Je t'autorise à changer un comportement
> visible quand la page de MathWorks citée le montre (à noter dans
> `hors-fonctions.md`).
>
> Répartis les tâches dans de nouvelles conversations, deux à la fois au
> plus, chacune sur sa branche et sa PR, en donnant toujours le modèle
> explicitement (`opus`, jamais Fable), à l'effort `high`, ou `xhigh` pour
> le cœur du langage ; surveille-les, relance celle que la limite de cinq
> heures arrête ; ce qu'on en a appris est à la section 3. Quand ta propre
> conversation devient longue (vers 200 000 jetons), ouvres-en une qui te
> remplace et t'archive, au lieu de compacter. À 60 % d'utilisation de la
> semaine, arrête le projet, sauf indication contraire : arrête les
> équipes dès 57 %, et publie d'abord les fiches de reprise, qui passent
> avant le reste. Dis-moi de temps en temps, en quelques mots, ce que tu
> fais. Un commit par sujet,
> en français sans accents. Un défaut d'algèbre se vérifie avec et sans
> LAPACK. Ne dis jamais un comportement de MATLAB de mémoire : lis la page
> de MathWorks et cite-la dans le commit ; un résultat numérique se
> vérifie contre une implémentation indépendante. Demande-moi avant
> d'ajouter une dépendance, de découper un gros fichier ou de t'écarter
> volontairement de MATLAB. Réponds en français, simplement. À la fin,
> mets à jour `reprise.md`, `etat.md`, `ecarts-clone.md` et
> `venir-de-matlab.md`.

Pour **un nouvel audit complet**, la méthode est à la section 5 ; le
message de l'audit précédent :

> Reprends le projet MatLibre (dépôt `addjellal/yo`, dossier
> `matlab-libre`). Lis d'abord `matlab-libre/documentation/reprise.md` en
> entier, puis `etat.md` et `architecture.md`, et fais l'audit complet de
> la section 5, en ses douze volets : corrige les défauts avérés, un
> commit par correction, la batterie repassée avant de pousser ; écris le
> rapport dans `documentation/audit-reprise.md`, chaque constat avec sa
> preuve, et propose-moi le reste dans un tableau classé par intérêt,
> coût et risque. Demande-moi avant d'ajouter une dépendance, de changer
> un comportement visible ou de remanier un gros fichier. À la fin, mets
> à jour `reprise.md` et `etat.md`.
