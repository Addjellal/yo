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

Les compteurs disent que les 2 407 fonctions de la liste de référence
sont toutes présentes (`manques.md`) ; ce tableau mesure autre chose :
**ce qu'un vrai script ou un vrai modèle rencontre**.

## 1. Langage

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E1 | **P43 — `int64`/`uint64` exacts** : rangés en `double`, ils perdent leur dernier chiffre au-delà de 2⁵³ (`int64(2)^62+1` faux, `intmax('int64')` affiché `1.0e+18 * 9.2234`). Plan sujet par sujet (`reprise.md` §6) | ●● | XL (par étapes S/M) | moyen (cœur) | accordé |
| E2 | **Dossiers `private/`** : leurs fonctions ne sont pas reconnues. Courant dans les projets et les toolboxes tierces | ●●● | S | faible | |
| E3 | **Attributs d'accès des classes** (`Access = private`, `SetAccess`, `Hidden`, `Constant`, `Abstract`, `Sealed`) lus et ignorés : rien n'est privé, aucune erreur où MATLAB en lève | ●● | M | moyen (code qui en profitait) | visible |
| E4 | **Événements et écouteurs** : `addlistener`, `notify`, `event.EventData`, `PostSet` sur les propriétés `SetObservable` | ●● | M | faible | |
| E5 | **`matlab.unittest`** : `TestCase`, `verifyEqual`, `runtests` sur des classes de test, `TestSuite`. Beaucoup de projets ont leurs tests ainsi | ●● | L | faible | |
| E6 | **Tolérances que MATLAB refuse** (P23) : `zeros(2)(1)`, `zeros(2.7)`, anonyme appelée avec trop peu d'arguments. Un script qui marche ici peut échouer dans MATLAB | ● | S | moyen | visible |
| E7 | Interfaces externes : MEX, Python (`py.`), Java, moteur C++ | ● | XL | élevé | dépendance |

## 2. Fonctions de base

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E8 | **P22 — `format short` au plus près** : entiers mêlés de `NaN`/`Inf` sans décimales, quatre blancs entre colonnes, facteur d'échelle commun d'une matrice (`1.0e+03 *`), `num2str` d'un vecteur. C'est ce que l'œil voit à chaque commande | ●●● | M | moyen (tests qui lisent l'affichage) | visible |
| E9 | **`schur`, `hess`, `sylvester`** (et `ordschur`, `qz`, `lyap` exact par Schur) | ●● | M | faible | |
| E10 | `get(h,'Color')` rend `'#0072BD'` au lieu du triplet `[0 0.447 0.741]` | ●● | S | moyen (`findobj`, tests) | visible |
| E11 | Fonctions courantes absentes trouvées en essayant : `animatedline`, `colororder`, `waitbar`, `msgbox`, `questdlg`, `uigetfile`/`uiputfile`, `camlight`, `VideoReader`, `serialport`, `tcpclient` | ●● | M (par lot) | faible | |
| E12 | Messages d'appel sans argument faux : `readtable`, `uitable` sans argument → « Unrecognized … 'nomFichier' » au lieu de « Not enough input arguments » ; `dictionary` s'affiche en français | ● | S | faible | |
| E13 | **P11 — `jsondecode` natif** : 0,5 s pour 4 000 nombres (écrit en langage) | ●● | M | faible | |
| E14 | `webread` d'un `.csv` rend une matrice et non une table (P21) ; histogrammes aux bords de MATLAB (P29) | ● | S–M | faible | visible |

## 3. Graphiques et interaction avec les figures

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E15 | **Zoom, déplacement et rotation 3D à la souris** dans la fenêtre de figure, la barre d'outils de figure de MATLAB (loupe, main, rotation, curseur de données), `zoom on`, `rotate3d on` effectifs | ●●● | M | faible | |
| E16 | **P10 — PNG sans dépendance** : `print -dpng`, `saveas(…,'png')`, `exportgraphics`, `imwrite`/`imread` en PNG. Aujourd'hui SVG et PGM/PPM seulement — c'est le premier refus que voit un script qui exporte une figure | ●●● | M | faible | |
| E17 | **Éclairage 3D** (`light`, `lighting`, `material`, `camlight`) et **`shading interp`** en vrai dégradé | ●● | M | faible | |
| E18 | Curseur de données (`datatip`, clic sur une courbe), `ginput` | ●● | M | faible | |
| E19 | Limites du rendu (`hors-fonctions.md`) : faces sécantes non découpées, `latex` sans `\frac`, textes multilignes en cellule, `NumColumns` de la légende, graduations qui s'inclinent d'elles-mêmes, axes polaires sans graduation angulaire | ● à ●● | M chacun | faible | |
| E20 | Format `.fig` (non public : on ne lira pas celui de MathWorks) ; un `savefig`/`openfig` dans un format libre propre à MatLibre | ● | M | faible | |

## 4. Interfaces (uicontrol, uifigure, App Designer)

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E21 | **`uicontrol`** (boutons, curseurs, champs, listes, cases) dans une `figure`, avec leurs rappels (`Callback`), `uiwait`/`uiresume`, `guidata`. Beaucoup de scripts d'enseignement et d'outils maison en dépendent | ●●● | L | moyen (fil de calcul ↔ fil de l'interface) | |
| E22 | Boîtes standard : `msgbox`, `questdlg`, `errordlg`, `warndlg`, `inputdlg` graphique, `uigetfile`, `uiputfile`, `waitbar` | ●● | M | faible | |
| E23 | **`uifigure`** et ses composants (`uibutton`, `uislider`, `uieditfield`, `uiaxes`, `uigridlayout`) — aujourd'hui `uifigure` rend une figure ordinaire | ●● | L | moyen | |
| E24 | App Designer (`.mlapp`, format non public) et GUIDE : un concepteur graphique d'interfaces | ● | XL | élevé | |

## 5. Éditeur et bureau

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E25 | **Éditeur de variables** : double-clic sur une variable de l'espace de travail ouvre un tableau éditable (MATLAB `openvar`) | ●●● | M | faible | |
| E26 | **P36 — fichiers modifiés ailleurs** : proposer de recharger au lieu d'écraser | ●● | S | faible | |
| E27 | **P31** — colonnes de l'espace de travail, scripts neufs numérotés (`untitled2.m`) | ●● | S | faible | |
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
| E32 | **P32 — la bibliothèque sous les noms de Simulink** : familles « Sources, Sinks, Continuous, Discrete, Math Operations, Signal Routing… » et blocs « Sine Wave », « Transfer Fcn », « Repeating Sequence Interpolated », au lieu des identifiants internes (`repeatingsequenceinterpolated`) et de familles en français. On ne trouve pas ce qu'on ne reconnaît pas | ●●● | S | faible | visible |
| E33 | **Le Scope qui s'ouvre** : double-clic sur un Scope montre ses courbes (une fenêtre par Scope, axes par entrée), comme dans Simulink ; aujourd'hui la simulation ouvre une figure `simplot` de tous les signaux | ●●● | M | faible | visible |
| E34 | **Copier, couper, coller, dupliquer** (Ctrl+C/X/V, Ctrl+glisser), **pivoter et retourner** un bloc (Ctrl+R, Ctrl+I) | ●●● | M | faible | |
| E35 | **Brancher un fil** depuis un fil existant (clic droit-glisser ou Ctrl), relier deux blocs en choisissant l'un puis Ctrl+clic sur l'autre | ●●● | M | moyen (toile) | |
| E36 | **Insertion rapide** : double-clic sur le fond, taper « gain », Entrée — le geste le plus employé des habitués | ●● | S | faible | |
| E37 | **Créer un sous-système à partir de la sélection** (Ctrl+G), renommer un bloc en cliquant son nom, nom affiché sous le bloc | ●● | M | moyen | |
| E38 | Bouton Lecture / Pas à pas / Arrêt, temps courant de la simulation dans la barre d'état, valeurs affichées sur les fils (`Port Value Display`), Simulation Data Inspector | ●● | L | moyen | |
| E39 | **Annotations** (texte libre sur le schéma), zones (`Area`) | ●● | S (éditeur) + S (moteur et `.slx`) | faible | |
| E40 | Navigateur de modèle (arborescence des sous-systèmes), bibliothèques d'utilisateur, recherche de blocs par mot | ● | M | faible | |
| E41 | Masques édités à la souris (éditeur de masque, icône du masque) — voir E44 | ● | L | moyen | |

## 7. Simulink — le moteur

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E42 | **P38 — simuler par le programme engendré** au lieu de bloc par bloc : 0,17 ms par pas et onze millions d'allocations pour deux petites simulations | ●● | L | moyen | |
| E43 | **Signaux de taille variable** | ●● | L | moyen | |
| E44 | **`Simulink.Mask`** (`Simulink.Mask.create`, `get`, paramètres, code d'initialisation, icône) — les masques ne se lisent aujourd'hui que pour leurs paramètres | ●● | M | faible | |
| E45 | **Point de fonctionnement** : `operpoint`, `findop`, `linearize` autour d'un point trouvé | ●● | M | faible | |
| E46 | Ce que la lecture d'un `.slx` perd (annotations, masques au-delà des paramètres, tailles variables) | ●● | suit E39, E43, E44 | faible | |

## 8. Simscape

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E47 | **Composants non linéaires** : diode, transistor, interrupteur, saturation mécanique, frottement de Coulomb — la résolution DAE de Newton existe pour les boucles algébriques, à étendre au réseau | ●● | L | moyen | |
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
| E54 | **PNG** (voir E16) ; **JPEG** en lecture (décodeur de base, sans dépendance) | ●●● / ●● | M / M | faible | |
| E55 | **MAT v7.3** (HDF5) : le format par défaut de MATLAB pour les grosses variables ; un lecteur HDF5 minimal écrit à la main | ●● | L | moyen | |
| E56 | Objets MCOS (`table`, `datetime`, `string`, poignées de fonction) dans un `.mat` écrit par MATLAB : format non public, reconstruit au mieux | ●● | L | moyen | |
| E57 | Excel `.xlsx` réel (archive OOXML, format publié) en lecture et en écriture | ●● | M | faible | |
| E58 | Audio et vidéo : WAV fait ; MP4 et AVI non | ● | L | moyen | |

## 11. Performance

| # | écart | intérêt | coût | risque | accord |
|---|---|---|---|---|---|
| E59 | **Le dossier courant interrogé à chaque appel de fonction** — la cause de la lenteur sous Windows (détail ci-dessous). Un cache du dossier courant | ●●● | S | moyen (un fichier écrit puis appelé aussitôt doit rester trouvé) | |
| E60 | **P13 — un scalaire sans allocation** : un quart d'une boucle scalaire | ●● | L | moyen (cœur) | gros fichier |
| E61 | **L'algèbre écrite à la main**, le repli sans OpenBLAS : `eig` symétrique par tridiagonalisation et QR, LU par colonnes et par blocs, produit par blocs et sur les cœurs, SVD de Golub-Kahan (mesures en `reprise.md` §6) | ● (OpenBLAS est désormais trouvé et livré sous Linux et Windows) | L | moyen | gros fichier (`AlgebreLineaire.cpp`) |
| E62 | **P12** — l'interpréteur sur un fil à pile explicite (même profondeur de récursion sous Windows que sous Linux) | ● | M | moyen | |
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
au lieu de dix secondes. **La mesure sous Windows reste à faire** : un
petit banc dans la nuit de l'intégration continue (le même script,
avant et après), lancée à la main sur la branche.

Un second défaut, voisin : une fonction **du dossier courant** n'est
jamais mise en cache, si bien qu'elle est **relue et réanalysée à chaque
appel** (le test du bureau appelle ainsi `essaiReseauPhysique.m` une
fois par bloc Simscape).

La correction proposée : retenir la liste des `.m` du dossier courant et
la date de modification du dossier ; la relire quand on change de
dossier (`cd`) ou que le dossier a changé. Le piège à éviter — un fichier
écrit par le script puis appelé aussitôt doit être trouvé, ce que font
plusieurs tests — se garde par la date du dossier et par une
invalidation explicite dans les fonctions qui écrivent des fichiers.

## Ordre proposé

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
    OpenBLAS étant livré sous Windows, son intérêt a baissé), E62 (P12).
14. Le reste de l'audit : P15 (mot de passe de `webread`), P38, P12, et
    les points ● des tableaux.
