# Ce qui sépare MatLibre d'un clone de MATLAB et Simulink

Le but : qu'un utilisateur de MATLAB fasse tourner ses scripts et ses
modèles **sans retouche**, et retrouve dans le bureau **la même façon de
travailler**. Ce document classe, domaine par domaine, ce qui l'en
sépare encore. Il s'appuie sur `venir-de-matlab.md`, `manques.md`,
`couverture.md`, `reference-matlab/hors-fonctions.md`, sur le tableau de
l'audit (`audit-reprise.md`, section 14), et sur des essais refaits sur
l'interpréteur le 1er décembre 2026.

Il se tient à jour à chaque session : un écart comblé est marqué
**fait**, avec son commit.

**État au 1er janvier 2027.** Le soir, les PR 56 à 60 : E57, la suite
d'E80, et E81 à E83. Faits depuis le 25 décembre : la fin
d'E23 (PR 47), la fin d'E71 (PR 48), E62 et P15 (PR 49), les objets
copiés par le calcul parallèle et la boucle du solveur de Simulink en
C++, la suite d'E42 (PR 50). Ce qui vient ensuite est dans `reprise.md`,
section 6.

État au 25 décembre 2026. Faits depuis le 21 : E68 et E70 (PR 20) ;
E35, E37, E39, E38 réduit et E65 (PR 21) ; le point 11 en entier — E11,
E12, E13, E25, E26, E27, et E54 pour le JPEG (PR 23) ; le moteur
Simulink — E44 (PR 24), E45 (PR 25), E43 (PR 26), E42 (PR 27) ; la
performance, E60 (PR 28) ; Simscape, E47 (PR 29) ; un moteur
d'expressions régulières propre et des défauts divers (PR 30) ; les blocs
`arguments`, qui étaient lus sans être appliqués, `import` et l'essentiel
d'E69 (PR 31) ; la suite de `matlab.unittest`, E71 (PR 32) ; les petits
défauts, et la quatrième étape de P43, E1 (PR 33) ; la fin d'E71 — les
fixations, `onFailure`, les greffons et les rapports de
`matlab.unittest` (PR 36) ; `uifigure` et ses composants, E23 (PR 34) ;
le Simulation Data Inspector, le reste d'E38 (PR 35) ; l'éditeur de
masque, E41 (PR 38) ; un axe donné en
tête, un tracé qui remet l'axe à neuf et le modèle des objets graphiques,
E73 à E75 (PR 37) ; `get`, `set` et les textes, E77, et la place d'un
axe, E76 (PR 39) ; les dispositions en tuiles, E78 (PR 40) ; `timer`, et
`get` et `set` des classes `matlab.mixin.SetGet` (PR 42) ; les dates
écrites de `datetime` (PR 43) ; la suite d'E23, `uitree`, `uidatepicker`,
`uiknob`, menus, styles, défilement (PR 41) ; `compose` et les opérateurs
de `sprintf` (PR 44) ; `uiimage`, `uihyperlink` et les barres d'outils
(PR 46) ; les lettres accentuées, E79 (PR 45). L'ordre de la dernière section
est donc fait jusqu'au point 13, E60 compris. Ce qui vient ensuite est
dans `reprise.md`, section 6.

État au 21 décembre 2026. Fusionnée le 20 décembre (PR 19, `e4ec01a`), la
PR de l'équipe graphiques : E17 (`shading interp` en vrai dégradé,
l'éclairage), E18 (`ginput` au bureau, bulles de données, curseur de
données) et E72 (un axe donné en tête est visé).

État au 14 décembre 2026. Fusionnée le 14 décembre (PR 13,
`62a50f3`), la PR de l'équipe langage : la troisième étape de P43 (E1 :
cumuls, tris, ensembles, `idivide`, opérations sur les bits, `typecast`,
deux-points exacts sur les entiers de 64 bits), E3 (attributs d'accès
des classes), E4 (événements et écouteurs) et E5 (`matlab.unittest`).
Trouvé en route et corrigé : la pile manquait avant la limite de 400
appels récursifs (plantage sous Windows et sous ASan) ; une fonction
anonyme qui se rappelle s'arrête maintenant sur `MATLAB:recursionLimit`.
Puis, fusionnée le même jour (PR 17, `a216a8b`), E67 de l'équipe
graphiques : une figure naît sans axe, comme dans MATLAB. Le test des
gestes de souris du bureau, qui échouait au hasard, attend désormais que
la fenêtre montre ce que le moteur a calculé. Ajoutés au tableau : E68
(accordé le 14 décembre, lot à part) à E72.

Faits dans la session du 7 au 12 décembre,
par trois équipes en parallèle : E16 jusqu'au bout (l'export des figures
en PNG, sans dépendance), E10 (les couleurs relues en triplet), le
`UserData` des objets graphiques, E21 (`uicontrol`, `uiwait`) et E22 (les
boîtes standard). Trouvés en route et corrigés : deux scripts de la
batterie qui se disputaient le même fichier `untitled.mat` (la nuit du
9 décembre était rouge), LAPACK qui écrivait « illegal value » sur une
matrice vide, et une figure publiée à moitié construite par le bureau.
Ajouté au tableau : E67.

Faits le 6 décembre : E59 jusqu'au bout
(la lenteur du bureau sous Windows : la boucle d'attente du test, une
table Simscape rebâtie à chaque appel, la charge de la batterie) et E15
(zoom, déplacement et rotation à la souris). Trouvés en route et
corrigés : `toc(t)` qui ignorait son argument, `xlim('auto')` qui posait
les bornes [97 117] (et `zoom out` avec lui), `figure(f)` qui refusait
l'objet figure, `view(30, 40)` qui ne repeignait pas la fenêtre,
`plot(Y)` d'une matrice qui ne traçait qu'une courbe. Puis, accordés le
même jour, E64 (les poignées de figure de MATLAB) et E8 (`format short`
au plus près).

Faits dans la session des 1er-4 décembre :
E59 (la lenteur sous Windows), E32, E33, E34, E36 (le premier lot de
l'éditeur Simulink), E16 et E54 pour le PNG des images (`imread`,
`imwrite`), E2 (`private/`), E9 (`schur`, `hess`, `sylvester`). Trouvés en
route et corrigés : `isequal([], 16)` qui rendait vrai, `run` d'un chemin
relatif et `mfilename`, l'orientation des blocs perdue par le `.slx`.
Ajoutés au tableau : E64 à E66.

## Comment lire le tableau

- **Intérêt pour l'utilisateur** : ●●● ce qui bloque un script ou un
  modèle ordinaire, ou que l'on cherche dès la première heure ; ●● ce
  qu'un utilisateur régulier rencontre ; ● ce qui ne gêne qu'un usage
  particulier.
- **Coût** : S quelques heures ; M une demi-session ; L une à deux
  sessions ; XL davantage.
- **Risque** : ce qui peut casser (faible, moyen, élevé).
- **Accord** : ce qui demande votre accord avant de commencer — une
  dépendance nouvelle, un comportement visible qui change, un gros fichier
  remanié.
- Les numéros `E…` sont propres à ce tableau ; les `P…` renvoient à
  l'audit de reprise.

Les compteurs disent que les 2 413 fonctions de la liste de référence
sont toutes présentes (`manques.md`) ; ce tableau mesure autre chose :
**ce qu'un vrai script ou un vrai modèle rencontre**.

## 1. Langage

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E1 | **P43 — `int64`/`uint64` exacts. Première étape faite** (6 décembre) : les 64 bits exacts portés par le tampon à côté des doubles (`Entiers64.h`) ; `intmax`, `intmin`, `int64(…)`, l'affichage, `+ - * / ^` et les comparaisons sur 128 bits, `isequal`, l'indexation, l'écriture, la suppression, la concaténation, la transposée, `sprintf('%d')`, `num2str`, `int2str`, `mat2str`, les `.mat`. **Deuxième étape faite** : `sum` et `prod` (`'native'` exact, `'double'`, et un `single` qui reste `single`), `max`, `min`, `abs`. **Troisième étape faite** (PR 13, `6652173` à `f0f24ba`, fusionnée le 14 décembre) : `cumsum`, `cumprod`, `cummax`, `cummin`, `sort`, `sortrows`, `unique`, `ismember`, `union`, `intersect`, `setdiff`, `mod`, `rem`, `idivide`, les opérations sur les bits, `typecast`, les deux-points, `colon`, `diff`. **Quatrième étape faite** (PR 33) : les arrondis, `repmat`, `triu`, `tril`, `diag`, `kron`, `find`, `median`, `mode`, `sprintf('%x')`, `dec2bin`, `dec2hex`, les littéraux `0x…s64`. **Reste** en double : la courte liste de `hors-fonctions.md` | ●● | XL (par étapes S/M) | moyen (cœur) | accordé |
| E2 | **Fait** (`a7652f2`). Dossiers `private/` : visibles des fichiers du dossier parent et entre eux, avant le chemin | ●●● | S | faible | |
| E3 | **Fait** (PR 13, `4624ca5` à `d7a1028`, puis les relectures ; fusionnée le 14 décembre, accordé le 7 décembre). **Attributs d'accès des classes** : `Access`, `GetAccess`, `SetAccess` (listes `{?A,?B}` comprises), `Constant`, `Hidden`, `Abstract`, `Sealed` appliqués, avec les messages de MATLAB là où ils sont publiés (les autres textes sont dans `hors-fonctions.md`) | ●● | M | moyen (code qui en profitait) | visible (accordé) |
| E4 | **Fait** (PR 13, `422bb4a`, `ef6276f`, fusionnée le 14 décembre). **Événements et écouteurs** : `events`, `addlistener`, `listener`, `notify`, `event.EventData`, `event.listener`, `event.proplistener`, `PreSet`/`PostSet`/`PreGet`/`PostGet`. Manques listés dans `hors-fonctions.md` (sources en tableau, `AbortSet`, `ObjectBeingDestroyed`…) | ●● | M | faible | |
| E5 | **Fait** (PR 13, `2c31c6c`, `9f2f797`, `910bc44`, puis les relectures ; fusionnée le 14 décembre). **`matlab.unittest`** en langage MATLAB : `TestCase` et ses blocs, 22 qualifications sous 4 formes, `runtests`, `testsuite`, `TestSuite.from*`, `TestResult` ; `matlibre --test` pour l'intégration continue. Reste : E71 | ●● | L | faible | |
| E6 | **Tolérances que MATLAB refuse** (P23) : `zeros(2)(1)`, `zeros(2.7)`, anonyme appelée avec trop peu d'arguments. Un script qui marche ici peut échouer dans MATLAB | ● | S | moyen | visible |
| E7 | Interfaces externes : MEX, Python (`py.`), Java, moteur C++ | ● | XL | élevé | dépendance |

## 2. Fonctions de base

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E8 | **Fait** (`24a501f`, accordé le 6 décembre). **P22 — `format short` au plus près** : entiers mêlés de `NaN`/`Inf` sans décimales, dix colonnes par nombre, facteur d'échelle commun d'une matrice (`1.0e+03 *`), complexes `1.0000 + 2.0000i`, entiers d'un milliard et plus en exponentielle, `num2str` d'un tableau. Reste à confronter à MATLAB la largeur des colonnes d'entiers de plus de cinq chiffres | ●●● | M | moyen (tests qui lisent l'affichage) | visible |
| E9 | **Fait** (`5dd7636`) pour `schur` (réelle et complexe), `hess`, `sylvester`, écrits à la main. Restent `ordschur`, `qz`, `rsf2csf` | ●● | M | faible | |
| E10 | **Fait** (`1c66cd8`, accordé le 7 décembre). `get(h,'Color')` rend le triplet `[0 0.4471 0.7412]`, plus `'#0072BD'`. La couleur est rangée sur 8 bits : relue à 1/255 près (`[0.85 0.55 0]` rend `[0.8510 0.5490 0]`, accordé le 11 décembre). `findobj` trouve une couleur sous toutes ses formes (`'r'`, `'red'`, `'#FF0000'`, `[1 0 0]`) | ●● | S | moyen (`findobj`, tests) | visible |
| E11 | **Fait** (PR 23, `79f9965`). Fonctions courantes absentes trouvées en essayant : `animatedline`, `colororder`, `waitbar`, `msgbox`, `questdlg`, `uigetfile`/`uiputfile`, `camlight`, `VideoReader`, `serialport`, `tcpclient` | ●● | M (par lot) | faible | |
| E12 | **Fait** (PR 23, `79f9965`). Messages d'appel sans argument faux : `readtable`, `uitable` sans argument → « Unrecognized … 'nomFichier' » au lieu de « Not enough input arguments » ; `dictionary` s'affiche en français | ● | S | faible | |
| E13 | **Fait** (PR 23, `79f9965`). **P11 — `jsondecode` natif** : 0,5 s pour 4 000 nombres (écrit en langage) | ●● | M | faible | |
| E14 | `webread` d'un `.csv` rend une matrice et non une table (P21) ; histogrammes aux bords de MATLAB (P29) | ● | S–M | faible | visible |

## 3. Graphiques et interaction avec les figures

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E15 | **Fait** (`94a0994`). **Zoom, déplacement et rotation 3D à la souris** dans la fenêtre de figure : molette, glisser, double-clic, la barre d'outils (loupe, loupe arrière, main, rotation, restaurer la vue), `zoom on`, `pan on`, `rotate3d on` effectifs ; le geste entre dans la figure du moteur (`xlim`, `view` le rendent). Restent le curseur de données (E18) et le zoom d'un axe en perspective | ●●● | M | faible | |
| E16 | **P10 — PNG sans dépendance. Fait** : les images (`0cf7e34`, `imread` et `imwrite` en PNG, tous types, comprimé), puis l'export des figures (`97a87d0`, corrections `f6bb560`, `e4e3ffe`, `7285161`) : `print -dpng`, `saveas(…,'png')`, `exportgraphics`, la toile tramée sans Qt, avec une police de traits embarquée (Hershey, domaine public, accordée le 7 décembre) et l'anticrénelage. `print` à 150 dpi par défaut (la page ne le dit pas : doute dans `hors-fonctions.md`, accordé le 11 décembre). JPEG, TIFF, PDF, EPS, EMF et l'imprimante lèvent une erreur | ●●● | L | faible | |
| E17 | **Fait** (PR 19, `ed36766`, `07d3058`, `418766c` ; fusionnée le 20 décembre en `e4ec01a`, accordé le 19 décembre). Mailles découpées en triangles unis (même image en SVG, PNG et fenêtre) ; modèle d'éclairage des pages MathWorks, vérifié contre NumPy ; `lighting phong` lu `gouraud` avec un avertissement. **Éclairage 3D** (`light`, `lighting`, `material`, `camlight`) et **`shading interp`** en vrai dégradé | ●● | M | faible | |
| E18 | **Fait** (PR 19, `4108c1d`, `00a28a8`, `4ee3230`, accordé le 19 décembre). `ginput` au bureau, erreur sans écran ; `datatip`, `datacursormode`, bouton du curseur ; un clic sans outil ajoute une bulle, le curseur remplace sauf avec Maj ; Suppr et Retour arrière retirent un point de `ginput` (choix de MatLibre, `hors-fonctions.md`). Curseur de données (`datatip`, clic sur une courbe), `ginput` | ●● | M | faible | |
| E19 | Limites du rendu (`hors-fonctions.md`) : faces sécantes non découpées, `latex` sans `\frac`, textes multilignes en cellule, `NumColumns` de la légende, graduations qui s'inclinent d'elles-mêmes, axes polaires sans graduation angulaire | ● à ●● | M chacun | faible | |
| E20 | Format `.fig` (non public : on ne lira pas celui de MathWorks) ; un `savefig`/`openfig` dans un format libre propre à MatLibre | ● | M | faible | |

## 4. Interfaces (uicontrol, uifigure, App Designer)

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E21 | **Fait** (`5557ae6`, `8527b60`, `7b13fa3`, `188d6c6` ; corrections `f77e6aa`, `6e4d802`, `a052428`, `7050dab`, `d7020d6`). **`uicontrol`** (dix styles), `uipanel`, `uibuttongroup`, dans une `figure`, en vrais widgets dans le bureau ; les rappels (`Callback`) tournent dans le fil de calcul, jamais au milieu d'une boucle ; `gcbo`, `gcbf`, `guidata`, `guihandles` ; `findobj` sur tout l'arbre ; `uiwait`/`uiresume`/`waitfor`, qui sans écran préviennent et rendent la main (accordé le 11 décembre). Restent, notés dans `hors-fonctions.md` : `Interruptible`, `BusyAction`, `KeyPressFcn`, `ButtonDownFcn`, `CreateFcn`, `uimenu`, `uicontextmenu`, des axes dans un `uipanel`, les contrôles dans l'export | ●●● | L | moyen (fil de calcul ↔ fil de l'interface) | |
| E22 | **Fait** (`41fdf87`, corrections `c8bb841`). Boîtes standard : `msgbox`, `errordlg`, `warndlg`, `helpdlg` et `waitbar`, figures faites de contrôles ; `questdlg`, `inputdlg`, `listdlg`, `uigetfile`, `uiputfile`, `uigetdir`, boîtes modales du bureau. Sans écran, les premières écrivent dans le terminal, les secondes posent la question au clavier ou lèvent `MatLibre:dialog:NoDisplay` (accordé le 11 décembre). `msgbox(…,'modal')` n'est pas modale | ●● | M | faible | |
| E23 | **Fait** (PR 34, puis PR 41 : arbres, choix de date, bouton rotatif, menus, styles, curseur `'range'`, défilement, édition d'`uitable` ; et PR 46 : `uiimage`, `uihyperlink`, `uitoolbar`, `uipushtool`, `uitoggletool` ; et PR 47 : `uiprogressdlg`, `uicolorpicker`, `focus`, colonnes triées et déplacées d'`uitable`). **`uifigure`** et une vingtaine de composants — boutons, champs, listes, curseur, toupie, interrupteur, groupes, onglets, grille, `uiaxes`, jauge, voyant, tableau, `uialert`, `uiconfirm` —, dans une vraie fenêtre du bureau. Ce qui manque est dans `hors-fonctions.md` ; `uihtml` est laissé de côté (décision du 1er janvier : il demanderait Qt WebEngine) | ●● | L | moyen | |
| E24 | App Designer (`.mlapp`, format non public) et GUIDE : un concepteur graphique d'interfaces | ● | XL | élevé | |

## 5. Éditeur et bureau

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E25 | **Fait** (PR 23, `79f9965`). **Éditeur de variables** : double-clic sur une variable de l'espace de travail ouvre un tableau éditable (MATLAB `openvar`) | ●●● | M | faible | |
| E26 | **Fait** (PR 23, `79f9965`). **P36 — fichiers modifiés ailleurs** : proposer de recharger au lieu d'écraser | ●● | S | faible | |
| E27 | **Fait** (PR 23, `79f9965`). **P31** — colonnes de l'espace de travail, scripts neufs numérotés (`untitled2.m`) | ●● | S | faible | |
| E28 | Analyse de code dans l'éditeur (soulignement des erreurs de syntaxe et des variables inutilisées, comme `checkcode`) | ●● | M | faible | |
| E29 | Recherche dans plusieurs fichiers, repliement de code, comparaison de fichiers | ● | M | faible | |
| E30 | **P33 — thème sombre** | ● | M | faible | visible |
| E31 | Scripts vivants `.mlx` (format OPC, en partie documenté) : au moins les ouvrir en texte | ● | L | moyen | |

## 6. Simulink — l'éditeur du bureau

Ce qui marche (PR #5/#6) : « Nouveau modèle », glisser-déposer de la
bibliothèque, fils tirés à la souris, routage à angle droit, double-clic
qui ouvre la boîte de réglages, sous-systèmes ouverts, « regarder sous
le masque », annuler/rétablir, tout choisir, suppression, sélection au
lasso, durée et solveur dans la barre, configuration, enregistrement en
`.slx`, nom et journalisation d'un signal.

Ce qu'un utilisateur de Simulink cherche et ne trouve pas :

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E32 | **Fait** (`744a37f`). **P32 — la bibliothèque sous les noms de Simulink** : familles « Sources, Sinks, Continuous, Discrete, Math Operations, Signal Routing… » et blocs « Sine Wave », « Transfer Fcn », « Repeating Sequence Interpolated », au lieu des identifiants internes (`repeatingsequenceinterpolated`) et de familles en français. On ne trouve pas ce qu'on ne reconnaît pas | ●●● | S | faible | visible |
| E33 | **Fait** (`e3308c0`). **Le Scope qui s'ouvre** : double-clic sur un Scope montre ses courbes (une fenêtre par Scope, axes par entrée), comme dans Simulink ; aujourd'hui la simulation ouvre une figure `simplot` de tous les signaux | ●●● | M | faible | visible |
| E34 | **Fait** (`3059ec9`, `3e41981`, `c93cd82`) : copier, couper, coller (Ctrl+C/X/V), tourner et retourner (Ctrl+R, Ctrl+I), menu du bloc ; l'orientation s'écrit dans le `.slx` comme Simulink la range. Reste dupliquer par Ctrl+glisser | ●●● | M | faible | |
| E35 | **Fait** (PR 21, `9ead305`). **Brancher un fil** depuis un fil existant (clic droit-glisser ou Ctrl), relier deux blocs en choisissant l'un puis Ctrl+clic sur l'autre | ●●● | M | moyen (toile) | |
| E36 | **Fait** (`66054c5`). **Insertion rapide** : double-clic sur le fond, taper « gain », Entrée — le geste le plus employé des habitués | ●● | S | faible | |
| E37 | **Fait** (PR 21, `9ead305`). **Créer un sous-système à partir de la sélection** (Ctrl+G), renommer un bloc en cliquant son nom, nom affiché sous le bloc | ●● | M | moyen | |
| E38 | **Fait** (PR 21, `9ead305` ; le Simulation Data Inspector, PR 35 : `Simulink.sdi`, sa fenêtre, la comparaison de passages, l'export). Bouton Lecture / Pas à pas / Arrêt, temps courant de la simulation dans la barre d'état, valeurs affichées sur les fils (`Port Value Display`), Simulation Data Inspector | ●● | L | moyen | |
| E39 | **Fait** (PR 21, `9ead305`). **Annotations** (texte libre sur le schéma), zones (`Area`) | ●● | S (éditeur) + S (moteur et `.slx`) | faible | |
| E40 | Navigateur de modèle (arborescence des sous-systèmes), bibliothèques d'utilisateur, recherche de blocs par mot | ● | M | faible | |
| E41 | **Fait** (PR 38). Masques édités à la souris : Ctrl+M ouvre l'éditeur de masque (paramètres, code, icône, documentation, essai du code, aperçu de la boîte). Restent la disposition des contrôles, les boutons, textes et tables de la palette, et les contraintes — voir E44 | ● | L | moyen | |

## 7. Simulink — le moteur

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E42 | **Fait** (PR 27, `6ee2802` : les blocs arithmétiques se calculent en C++, 2,5 s devient 0,6 s pour cinquante blocs et quatre cents pas d'`ode4` ; puis PR 50 : la boucle des solveurs explicites aussi, 1,14 s devient 0,04 s pour dix mille pas d'une boucle du premier ordre ; les solveurs implicites, les réseaux physiques et `MATLAB Function` restent interprétés). **P38 — simuler par le programme engendré** au lieu de bloc par bloc : 0,17 ms par pas et onze millions d'allocations pour deux petites simulations | ●● | L | moyen | |
| E43 | **Fait** (PR 26, `ec735c7`). **Signaux de taille variable** | ●● | L | moyen | |
| E44 | **Fait** (PR 24, `6ef7798`). **`Simulink.Mask`** (`Simulink.Mask.create`, `get`, paramètres, code d'initialisation, icône) — les masques ne se lisent aujourd'hui que pour leurs paramètres | ●● | M | faible | |
| E45 | **Fait** (PR 25, `2137d1a` ; restent le régime périodique, la substitution de blocs et les tableaux de modèles). **Point de fonctionnement** : `operpoint`, `findop`, `linearize` autour d'un point trouvé | ●● | M | faible | |
| E46 | **Fait** avec E39 (PR 21), E44 (PR 24) et E43 (PR 26). Ce que la lecture d'un `.slx` perd (annotations, masques au-delà des paramètres, tailles variables) | ●● | suit E39, E43, E44 | faible | |

## 8. Simscape

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E47 | **Fait** (PR 29, `2c607ba`) : diode, interrupteur, MOSFET canal N, transistor NPN, butées et frottements en translation et en rotation. **Composants non linéaires** : diode, transistor, interrupteur, saturation mécanique, frottement de Coulomb — la résolution DAE de Newton existe pour les boucles algébriques, à étendre au réseau | ●● | L | moyen | |
| E48 | Domaines manquants : hydraulique, gaz, magnétique ; analyse en fréquence d'un réseau | ● | L chacun | moyen | |
| E49 | Langage Simscape (`.ssc`, `ssc_build`) | ● | XL | élevé | |

## 9. Toolboxes

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E50 | 29 modules ne sont que des esquisses (2 à 9 fonctions) : les compléter par ordre d'usage (Control et Signal sont complets ; viennent ensuite Image, Optimization, Statistics — déjà profonds —, puis Communications, Robotics…) | ●● | XL | faible | |
| E51 | Interface SQL de la Database Toolbox (`sqlite`, `fetch`, `sqlread`…) | ● | M | faible | dépendance (SQLite) |
| E52 | API d'acquisition de MATLAB (`addinput`, `read`, `start`), liaisons réelles (`serialport`, `tcpclient`, VISA) | ● | M–L | moyen | |
| E53 | Calcul symbolique général, `vpa` | ● | XL | élevé | |

## 10. Formats de fichiers

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E54 | **PNG et JPEG faits** (`0cf7e34`, voir E16 ; PR 23, lecture et écriture) ; restent BMP et TIFF | ●● | M | faible | |
| E55 | **MAT v7.3** (HDF5) : le format par défaut de MATLAB pour les grosses variables ; un lecteur HDF5 minimal écrit à la main | ●● | L | moyen | |
| E56 | Objets MCOS (`table`, `datetime`, `string`, poignées de fonction) dans un `.mat` écrit par MATLAB : format non public, reconstruit au mieux | ●● | L | moyen | |
| E57 | **Fait** (PR 57). Excel `.xlsx` réel (archive OOXML, format publié) en lecture et en écriture, par `readtable`, `readmatrix`, `readcell`, `writetable`… et le bloc From Spreadsheet ; une option inconnue de `readtable` est une erreur. Restent `readtimetable`, `writetimetable`, et un champ de CSV entre guillemets qui contient un saut de ligne | ●● | M | faible | |
| E58 | Audio et vidéo : WAV et AVI faits ; MP4 et FLAC non (un `.flac` est refusé depuis la PR 57 ; le codec reste à faire) | ● | L | moyen | |

## 11. Performance

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E59 | **Fait** (`67c2fa3`, `315d420`, `3fe0bb8`) : l'appel natif, cinq fois moins cher sous Windows (le dossier courant n'est plus interrogé à chaque appel) ; le script du bureau qui pose et simule tous les blocs prend sous Windows 8,1 s au bureau seul (58,4 s le 5 décembre) et 8,7 s à la console, avec le profil de Linux ; le reste de l'écart était la boucle d'attente du test et la charge de la batterie (détail ci-dessous) | ●●● | S | moyen (un fichier écrit puis appelé aussitôt doit rester trouvé) | |
| E60 | **Fait** (PR 28, `4a662c2` : `s = s + k*0.5` passe de 0,58 à 0,10 µs, un tour de boucle avec un test de 1,06 à 0,15). **P13 — un scalaire sans allocation** : un quart d'une boucle scalaire | ●● | L | moyen (cœur) | gros fichier |
| E61 | **L'algèbre écrite à la main**, le repli sans OpenBLAS : `eig` symétrique par tridiagonalisation et QR, LU par colonnes et par blocs, produit par blocs et sur les cœurs, SVD de Golub-Kahan (mesures en `reprise.md` §6) | ● (OpenBLAS est désormais trouvé et livré sous Linux et Windows) | L | moyen | gros fichier (`AlgebreLineaire.cpp`) |
| E62 | **Fait** (PR 49 : pile de 64 Mo partout, 500 appels au départ). **P12** — l'interpréteur sur un fil à pile explicite (même profondeur de récursion sous Windows que sous Linux) | ● | M | moyen | |
| E63 | P37 — compilation en bytecode | ● | XL | élevé | |

### E59 : la lenteur sous Windows, mesurée

Pour chaque appel d'une fonction native (`numel`, `zeros`, `isempty`…),
l'interpréteur vérifie qu'aucun fichier `numel.m` du dossier courant ne
la masque : il demande le dossier courant au système (`getcwd`), puis si
le fichier existe (`stat`). C'est l'ordre de MATLAB, mais fait sans
mémoire, deux appels au système à chaque fois.

| mesure (Linux, le conteneur) | valeur |
|---|---:|
| un appel natif (`x = numel(k)`, 200 000 tours) | 1,8 µs |
| dont `getcwd` + `stat` seuls (programme C++ isolé, même boucle) | 0,9 µs, la moitié |
| appels au système pour 200 000 appels natifs et 20 petites simulations (`strace -c`) | 290 017 `stat` (289 776 échouent : le fichier n'existe pas) et 289 723 `getcwd` |

Sous Linux ces deux appels coûtent moins d'une microseconde ; sous
Windows, `GetCurrentDirectory` et surtout `GetFileAttributes` sur un
fichier absent passent par le filtre de l'antivirus et coûtent
couramment dix à cent fois plus — de quoi expliquer qu'un script qui pose
et simule toute la bibliothèque (le moteur Simulink, écrit en langage,
appelle des centaines de milliers de natives) prenne plus d'une minute
au lieu de dix secondes. **Mesuré ensuite par la nuit de l'intégration continue**, le banc
tournant désormais sur les trois systèmes :

| 200 000 appels de `numel` | avant | après |
|---|---:|---:|
| Windows | 1,63 s | 0,31 s |
| macOS | 4,22 s | 0,25 s |
| Linux | 0,43 s | 0,13 s |

(La machine Windows de la seconde nuit était plus lente : la boucle
scalaire y prenait 0,91 s au lieu de 0,54 ; rapporté à elle, l'appel natif
passe de trois fois à un tiers de son coût.)

**Mais le script du bureau reste lent sous Windows.** La nuit du 5
décembre (`c8553e7`) lit la durée du script qui pose et simule tous les
blocs : 12,7 s dans le conteneur, 29,8 s sous macOS, **58,4 s sous
Windows** (plus d'une minute avant). Rapporté à la vitesse de chaque
machine — la machine Windows de l'intégration continue est environ 1,8
fois plus lente que le conteneur sur la boucle scalaire et sur `sim` —, il
reste sous Windows un surcoût d'environ 2,5 que l'appel natif n'explique
plus. Ni l'interpréteur ni le moteur Simulink, pris seuls par le banc, ne
le montrent : il est donc dans ce que le script fait de plus (fichiers,
avertissements écrits dans la console du bureau, rafraîchissement de
l'espace de travail…). La suite : faire tourner ce même script dans la
nuit Windows, à la console puis au bureau, sous le profileur, et lire les
fonctions qui coûtent.

**Le fin mot, le 6 décembre.** Le test du bureau garde désormais son
script (`MATLIBRE_ESSAI_BLOCS`), et `outils/profil.m` le rejoue à la
console, chronométré puis sous le profileur ; la nuit le fait sur les
trois systèmes et l'écrit dans son résumé. Trois causes, dont aucune
n'était propre à Windows :

1. **La boucle d'attente du test** tournait à vide (`processEvents` sans
   jamais dormir) et prenait un cœur entier au fil de calcul : 15,2 s au
   bureau contre 8,7 s à la console dans le conteneur. Elle dort
   désormais (`315d420`) : 8,9 s.
2. **Une table écrite en dur** dans `matlibre_sl_physique`, rebâtie à
   chaque appel : 2,7 s sur 8,7 (4 681 appels à 0,6 ms). Gardée en
   `persistent` (`3fe0bb8`) : la console passe à 5,6 s.
3. **La charge de la batterie** : la durée lue par la nuit est celle du
   test du bureau pendant que trois autres tests tournent à côté
   (`ctest -j4` sur quatre processeurs).

| script de tous les blocs | bureau, pendant la batterie | bureau, seul | console, seule |
|---|---:|---:|---:|
| conteneur | — | 5,3 s | 5,4 s |
| Linux (nuit) | 16,6 s | — | 3,9 s |
| macOS (nuit) | 27,6 s | 6,4 s | 6,7 s |
| Windows (nuit) | 48,7 s (58,4 s le 5) | **8,1 s** | 8,7 s |

(Le bureau seul, mesuré par la nuit du 6 décembre après `d66912d`, qui
le relance hors de la batterie.)

Sous Windows, le profil de la console a les proportions de Linux (`sim`
9,1 s sur 10,3, la compilation des modèles 6,7 s) : rien n'y est lent
qui ne le soit ailleurs, la machine est seulement deux fois plus lente.
La nuit relance désormais le test du bureau seul, après les autres : sous
Windows, il fait le script en 8,1 s, autant que la console. **E59 est
clos** : le bureau n'ajoute plus rien, et Windows n'est lent que de la
lenteur de la machine.

Un second défaut, voisin : une fonction **du dossier courant** n'était
jamais mise en cache, si bien qu'elle était **relue et réanalysée à
chaque appel** (le test du bureau appelle ainsi `essaiReseauPhysique.m`
une fois par bloc Simscape) ; elle l'est désormais, pour une génération.

La correction faite : retenir la liste des `.m` du dossier courant, et
les fonctions qu'on en a compilées, par « génération » des fichiers ; la
génération avance à chaque commande tapée, `cd`, `run`, `addpath`,
`rehash`, fermeture d'un `.m` écrit, `copyfile`, `movefile`, `delete`,
`unzip`, `system` ; un nom qui serait inconnu fait relire le dossier,
de même qu'`exist` et `which`. Un fichier écrit par le script puis
appelé aussitôt — ce que font plusieurs tests — est donc trouvé, et sa
nouvelle version s'il est réécrit (`test_langage` le vérifie).

## 12. Trouvés en route (décembre 2026)

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E64 | **Fait** (`6e90420`, accordé le 6 décembre). **Les poignées de figure** : `f = figure` rend l'objet `matlab.ui.Figure` (`f.Name = ...`, `f.Number`, `double(f)`), le numéro tient lieu de poignée (`get(1,'Name')`, `set(1,...)`), `groot` et `0` sont la racine, `f == gcf` compare ; Color, NumberTitle, Visible, Tag, Units, CurrentAxes ; une poignée s'affiche par ses propriétés, comme MATLAB. Restent `UserData` et les valeurs par défaut (`set(groot,'default…')`, qui avertit) | ●●● | M | moyen (tests qui lisent un numéro) | visible |
| E65 | **Fait** (PR 21, `9ead305`). Un sous-système sans Outport (un Scope dedans) avertit à tort « Input port 1 of 'm/Sub' is not connected » ; la valeur, elle, est juste | ● | S | faible | |
| E66 | Le Scope : une figure par Scope, mise à jour à chaque simulation ; manquent la mise à jour pendant la simulation, plusieurs axes (`Layout`), le zoom propre au Scope | ●● | M | faible | |
| E67 | **Fait** (PR 17, `15ff432` à `6091cc0`, fusionnée le 14 décembre en `a216a8b` ; accordé le 11 décembre). `figure`, `gcf` et `clf` laissent la figure sans axe ; l'axe naît au premier tracé, à `gca`, `axes`, `subplot`, `hold`, `title`… (pages `figure`, `newplot`, `gca` citées dans le commit) ; le contournement du premier `uicontrol` est retiré. En route : `title(ax,…)`, `xlim(ax,…)`, `legend(ax,…)`… visent leur axe sans en créer ailleurs, `title(ax,…)` rend le titre de `ax`, et `delete` d'un axe garde l'axe courant. Reste : E72 | ●● | M | moyen (tous les tests graphiques) | visible (accordé) |
| E68 | **Fait** (PR 20, `524c577`). **Valeurs par défaut des propriétés** évaluées à chaque objet construit, alors que MATLAB les évalue une seule fois (`x = rand` diffère d'un objet à l'autre, `m = containers.Map()` n'est pas partagée) ; une `Constant`, elle, l'est déjà une fois par classe (`2060483`). Détail et citation dans `hors-fonctions.md`. Vérifier d'abord les fichiers de la boîte à outils qui en dépendraient. | ●● | M | moyen (toolbox) | visible (accordé) |
| E69 | **Fait** (PR 20, 23, 25, 30 et 31), sauf le dernier point : un écouteur dont le rappel capture sa source reste en mémoire. **Objets, signalés en route par l'équipe langage** (à reproduire et à confronter à la documentation au début du lot) : les éléments d'un tableau d'objets poignées perdent leur identité (`delete(els)` échoue, `r.Hs(2).X = 5` refusé), `==` entre poignées, `@MaClasse`, `import`, une classe du dossier courant hors du chemin, `mfilename` dans une méthode, `obj = obj@Parent(args);` refusé par l'analyseur, une sous-classe d'`MException` levée par `throw`, `o'` face à `o + 1` sur des méthodes privées, un écouteur dont le rappel capture sa source qui reste en mémoire (pas de ramasse-cycles) | ●● | M | moyen (cœur) | |
| E70 | **Fait** (PR 20, `524c577`). **Divers langage, signalés en route** : `regexprep` avec une cellule de motifs, `regexp` qui ne connaît pas `\<` (début de mot), `path(p)` qui ajoute au lieu de remplacer | ●● | S | faible | |
| E71 | **Fait** (PR 32, PR 36, puis PR 48) : tests en fonctions, sections, paramètres, contraintes, `verifySameHandle`, `log` ; fixations (`applyFixture`, `SharedTestFixtures`), `onFailure`, `TestRunner` et ses greffons, rapports JUnit, TAP, HTML, PDF et Word, couverture du code, exécution parallèle. Ce qui manque encore est dans `hors-fonctions.md`. **`matlab.unittest`, la suite** : tests en fonctions (`functiontests`), paramètres (`TestParameter`), fixations, contraintes (`verifyThat`…), `verifySameHandle`, `log`, `import` ; un script de test compte pour un seul test ; `verifyWarning` ne voit que le dernier avertissement | ●● | L | faible | |
| E72 | **Fait** (PR 19, `3883e50`). **Un axe donné en tête ignoré** (trouvé par la relecture de la PR 17) : `surf(ax,…)`, `mesh(ax,…)`, `scatter(ax,…)` tracent dans la figure courante quand `ax` est dans une autre ; `plot(ax,…)`, `hold(ax,…)`, `grid(ax,…)`, `axis(ax,…)`, `cla(ax)`, `xticks(ax,…)`, `xticklabels(ax,…)` agissent sur l'axe courant ; `ishold(ax)` ne lit pas son argument. Défaut antérieur à E67 ; `title`, `xlim`, `legend`, `colorbar`, `view`… lisent déjà leur axe (PR 17) | ●● | S | faible | |
| E73 | **Fait** (`test_axe_vise`). **La suite d'E72** : `f(ax,…)` pour les tracés écrits en langage MATLAB (`errorbar`, `quiver`, `patch`, `barh`, `pie`, `fplot`, `surfc`… : une quarantaine le refusaient, ou traçaient dans l'axe courant) ; la paire `'Parent',ax`, que `plot` et `surf` ignoraient sans le dire et que les autres refusaient ; `heatmap(f,…)`, `wordcloud(f,…)`, `stackedplot(f,…)` ; `plotmatrix` et ses cinq sorties ; `line` d'après sa page (`line('XData',x,…)` traçait les lettres du mot) ; `alpha` qui règle l'opacité ; `Visible` d'un axe, `axis(0)`, `CurrentAxes` qui s'écrit ; une poignée tirée d'un tableau qui en mêle de sortes différentes, que `plot(ax(1),…)` prenait pour une donnée | ●●● | M | faible | visible |
| E74 | **Fait** (`test_nouveau_trace`). **Un nouveau tracé remet l'axe à neuf** : après `title`, `xlabel`, `xlim`, `grid on`, `xticks` ou `axis off`, un `plot` sans `hold on` gardait ces réglages ; MATLAB les rend tous à leur défaut, sauf `Position` et `Units` (pages `hold`, `newplot`). `cla` garde le titre et les réglages, `cla reset` et `clf reset` les rendent ; `NextPlot` de l'axe et de la figure ; `newplot(ax)` | ●●● | M | moyen (tous les tests graphiques) | visible |
| E75 | **Fait** (`test_objets_traces`). **Le modèle des objets graphiques** : chaque tracé rend l'objet de sa page — `Bar`, `Area`, `Stem`, `ErrorBar`, `Histogram`, `Histogram2`, `Quiver`, `Contour`, `Rectangle`, `FunctionLine`, `FunctionSurface`… —, avec sa classe, les propriétés communes (`Tag`, `Visible`, `DisplayName`, `HandleVisibility`, `DeleteFcn`…) et les siennes ; changer ses données, ses classes, ses niveaux ou sa fonction refait le dessin ; `xticks([])`, `xticklabels({})` et leurs modes ; `histcounts` et `histcounts2` selon leurs pages ; `accumarray`, qui ignorait en silence la moitié de ses arguments. Restes dans `hors-fonctions.md` | ●●● | L | moyen (tous les tests graphiques) | visible |
| E76 | **Fait** (`test_place_axes`). **La place d'un axe** : `Position` est la boîte (`[0.13 0.11 0.775 0.815]`), `OuterPosition` ce qui l'entoure (`[0 0 1 1]`), `TightInset`, `PositionConstraint` ; `subplot` et toutes ses formes (`'replace'`, `'align'`, `ax`, `'Position'`, propriétés par paires) ; un axe dans un panneau, un groupe ou un onglet (`axes(p)`, `subplot(…,'Parent',p)`, `ax.Parent = p`), à l'écran aussi ; `InnerPosition` et `TightInset` d'un `uiaxes`. Choix et approximations dans `hors-fonctions.md` | ●● | M | moyen (toutes les images de référence) | visible |
| E77 | **Fait** (`test_get_set`, `test_textes`). **`get`, `set` et les propriétés des textes** : `get(h)` rend toutes les propriétés, `set(h)` celles qui se règlent et leurs valeurs possibles, `get(h,{…})` et `set(h,{…},{…})` marchent sur plusieurs objets ; `Color`, `FontWeight`, `FontAngle`, `FontName`, `Rotation`, la boîte, `Units` et `Extent` d'un texte, l'aspect d'un titre ou d'une étiquette ; `Value`, `Label`, `Layer`… d'un `xline` ; chaque objet n'a que les propriétés de sa page. Restent les propriétés que MatLibre n'a pas (`hors-fonctions.md`) | ●●● | M | moyen | visible |
| E78 | **Fait** (`test_mosaiques`). **Les dispositions en tuiles** : `tiledlayout`, `nexttile` et `sgtitle` n'étaient que des ébauches bâties sur `subplot`. `t = tiledlayout(…)` rend un vrai objet (grille fixe, `'flow'`, `'vertical'`, `'horizontal'`, imbriquée, dans un panneau ou un onglet), `TileSpacing`, `Padding`, `TileIndexing`, `nexttile(k,[r c])`, les bords, `ax.Layout`, `cb.Layout.Tile = 'east'`, titre, sous-titre et étiquettes communs ; `sgtitle` a sa place en haut de la figure et `subtitle` son objet (`ax.Subtitle`), avec `TitleHorizontalAlignment`. Choix dans `hors-fonctions.md` | ●●● | M | moyen (la place des axes) | visible |
| E79 | **Fait** (PR 45). **Un texte compte des caractères** : un `char` range des unités UTF-16, `numel('été')` vaut 3 ; casse, positions, expressions régulières, formats, `fopen` et son encodage, `.mat` et JSON suivent. Ce que les pages taisent, et ce que MatLibre choisit, est dans `hors-fonctions.md` (« Texte et Unicode », « Encodages ») | ●●● | L | élevé (cœur, tout ce qui lit un texte) | visible |
| E80 | **Fait en partie** (PR 54, `test_simulink_api`). **Les rappels et l'API des modèles Simulink** : rappels des blocs, `gcb`, `gcbh`, `gcs`, fiche du modèle, `dsmout`, fonctions d'événement, State Reader et State Writer. Restent : une barre doublée `//` dans un nom de bloc ; `PauseFcn`, `ContinueFcn`, `ParentCloseFcn`, `UndoDeleteFcn` et `ClipboardFcn`, rangés mais pas exécutés ; Reset et Reinitialize Function, jamais déclenchées ; State Writer hors d'une fonction d'événement ; Second-Order Integrator, Outport conditionnel et S-Function comme propriétaires d'état ; les chemins de `dsmout`, en texte et non en `BlockPath`. La PR 56 ajoute les dictionnaires de données, les objets de table, de bloc, de ligne et de port. Restent : les `.sldd` écrits par Simulink (format propre à MatLibre) ; `show`, `hide`, `importEnumTypes`, `exportToVersion` ; `PortConnectivity` des ports physiques ; `add_line(sys, points)` | ●● | M | faible | |
| E81 | **Fait en partie** (PR 56). **L'API de Stateflow** : `sfnew`, `sfroot`, `sfsave`, `Stateflow.Chart`, `State`, `Transition`, `Junction`, `Data`, `Event`, `add_block('sflib/Chart',…)`. Se construisent mais se refusent à la simulation : événement local, machines de Moore et de Mealy, temps continu, super-pas, transition par défaut étiquetée ou vers une jonction, transition entre un état et un état qu'il contient, actions `on` et `bind`, données bus, énumérées ou texte, portées Data Store Memory, Temporary, Imported et Exported. Absents : `sfnew -STT` et `-TT`, les objets des boîtes, fonctions graphiques, tables et annotations ; `Range` n'est pas vérifié, et un diagramme en C s'évalue comme du MATLAB | ●● | L | moyen | |
| E82 | **Fait en partie** (PR 60). **Grandes matrices creuses et simple précision** : indexation, écriture, `find`, réductions, concaténation, `kron`, comparaisons et produits sans matrice pleine ; creux logiques ; l'algèbre garde le `single`. Restes dans `reprise.md`, section 6 | ●● | M | moyen (cœur) | |
| E83 | **Fait en partie** (PR 59). **Les fonctions courantes absentes**, d'après `couverture-reelle.md` ; restent `ddensd`, `streamslice`, `contourslice`, `coneplot`, les listes de motifs `[p q]`, les générateurs autres que `mt19937ar`, les réglages des axes polaires (`rlim`, `thetalim`…), puis la suite de la liste | ●●● | L | faible | |
| E84 | Une méthode nommée `delete` qui n'est pas un destructeur rend quand même l'objet invalide | ● | S | faible | |
| E85 | **Tables, vus par l'équipe de la PR 59, non corrigés** : `groupsummary(T,'x')` sans méthode échoue, et n'accepte ni classes (`groupbins`) ni `IncludeEmptyGroups` ; `[B,BG,BC] = groupsummary(A,…)` rend les numéros puis les groupes, au lieu des groupes puis des effectifs (`test_types.m`, vers la ligne 700, fixe ce mauvais ordre : à corriger avec la page de MathWorks) ; `discretize` refuse les `datetime` ; `T(:,@isnumeric)` échoue ; une `timetable` nomme toujours ses lignes « Time » | ●●● | S | faible | |

## Ordre proposé

Les points 1 à 12 sont faits, et E60 du point 13 (voir l'état en tête) ;
du point 7 (P43) restent quelques fonctions qui calculent encore en double,
listées dans `hors-fonctions.md`, et du point 9 le Simulation Data
Inspector. Ensuite : la fin du point 13, puis le point 14.

Par lots, chacun d'une à deux sessions, en tête ce qu'un utilisateur de
MATLAB rencontre dans sa première heure. Les chantiers longs (P43, E21)
avancent sujet par sujet, intercalés.

1. **E59 — la lenteur sous Windows** : mesurer dans la nuit Windows,
   corriger par le cache du dossier courant, remesurer. Coût S, et c'est
   vous qui la subissez.
2. **L'éditeur Simulink, premier lot** : E32 (noms de Simulink dans la
   bibliothèque), E36 (insertion rapide), E34 (copier-coller, pivoter),
   E33 (le Scope qui s'ouvre au double-clic). C'est la façon de
   travailler de Simulink, et chaque point est petit.
3. **E16/E54 — PNG sans dépendance** (P10) : export des figures et
   images ; le premier refus qu'un script rencontre.
4. **E2 — dossiers `private/`**, puis **E9 — `schur`, `hess`,
   `sylvester`** : petits, attendus, sans risque.
5. **E15 — zoom, déplacement et rotation à la souris** dans la fenêtre
   de figure, avec sa barre d'outils.
6. **E8 — `format short` au plus près** (P22) : comportement visible,
   à confirmer avant.
7. **P43 — `int64` exacts**, premier sujet : le stockage, l'affichage et
   `intmax`, puis les opérations une par une (une étape par session).
8. **E21/E22 — `uicontrol` et les boîtes standard** : le plus gros
   manque du bureau ; à découper (figure qui porte des contrôles, rappels
   dans le fil de calcul, `uiwait`).
9. **L'éditeur Simulink, second lot** : E35 (brancher un fil), E37
   (Ctrl+G, noms éditables), E39 (annotations, moteur et `.slx`), E38
   (lecture/pause, valeurs sur les fils).
10. **E3, E4 — attributs d'accès, écouteurs** ; **E5 —
    `matlab.unittest`**.
11. **E11/E12, E13 (P11), E25, E26, E27, E17** : les fonctions qui
    manquent, `jsondecode` natif, l'éditeur de variables, le bureau.
12. **Simulink moteur** : E44 (`Simulink.Mask`), E45 (`operpoint`,
    `findop`), E43 (tailles variables), E42 (P38) ; **Simscape** E47.
13. **Performance** : E60 (P13), puis E61 (algèbre de repli, à décider :
    OpenBLAS étant livré sous Windows, son intérêt a baissé). E62 (P12) est fait (PR 49).
14. Le reste de l'audit : P15 (les secrets de `webread`) et P12 sont
    faits (PR 49), P38 aussi pour les solveurs explicites (PR 50) ;
    restent les points ● des tableaux.
