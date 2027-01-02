# État des lieux de MatLibre

Ce document dit ce qui est fait, comment on le sait, et ce qui reste. Il
est écrit à la main ; `documentation/audit.md`, lui, est produit par
`outils/audit.m` et donne les chiffres bruts. Pour reprendre le travail
d'une session à l'autre — règles du dépôt, commandes, derniers ajouts,
la suite —, voir `documentation/reprise.md` ; pour l'audit de reprise des
21 et 22 novembre 2026 — ses constats, ses preuves, les corrections et les
propositions —, `documentation/audit-reprise.md`. Ses quatre décisions
sont appliquées : un modèle Simulink neuf part en `VariableStepAuto`,
l'affichage démarre en `format short`, les erreurs des fonctions de
MATLAB et des toolboxes sont en anglais, et la console n'écrit ni invite
ni bannière quand son entrée n'est pas un terminal. Plusieurs de ses
propositions sont faites aussi : les valeurs qu'annoncent les fiches
d'aide sont vérifiées dans la batterie (P2) ; une faute de frappe dans
une commande fait proposer la commande corrigée, « Did you mean: »
(P4) ; l'intégration continue tourne à la racine du dépôt, à chaque
poussée et chaque nuit, sous Linux, macOS et Windows (P6) ; un guide dit
à qui vient de MATLAB ce qui diffère et ce qui manque
(`venir-de-matlab.md`, P7) ; la console édite sa ligne de commande —
flèches, historique filtré et gardé, complétion (P3) ; `test_simulink`
est coupé en quatre parts (P9) ; LAPACK et BLAS, facultatifs, font
l'algèbre linéaire dense quand ils sont là (P5) — sous Windows aussi,
l'archive d'OpenBLAS dépliée dans `C:\OpenBLAS` étant trouvée et sa DLL
livrée avec les exécutables ; une poignée de
fonction n'est plus écrite en `double` dans un `.mat`, `dbstop in f at 3`
pose bien son point, et les dernières erreurs en français sont passées
en anglais (P40 à P42). Dans l'éditeur Simulink du bureau, « Nouveau
modèle » ouvre un modèle vide, et un bloc glissé sur la feuille s'y pose,
comme dans Simulink.

Depuis décembre 2026, le but est un clone de MATLAB et de Simulink, et
`ecarts-clone.md` classe ce qui l'en sépare. Faits depuis : un appel de
fonction ne demande plus rien au système (le bureau était six fois plus
lent sous Windows ; une native y coûte cinq fois moins) ; l'éditeur
Simulink range sa bibliothèque sous les noms et familles de Simulink,
avec recherche, offre l'insertion rapide par double-clic, copier, couper,
coller, tourner et retourner un bloc, et ouvre un Scope sur ses courbes ;
`imread` et `imwrite` lisent et écrivent le PNG sans dépendance ; les
dossiers `private/`, `schur`, `hess` et `sylvester` sont là ; `isequal`
ne confond plus un vide ou un scalaire avec un tableau. Le 6 décembre :
la fenêtre d'une figure se zoome, se déplace et se tourne à la souris,
comme dans MATLAB — molette, glisser, double-clic, barre d'outils, `zoom
on`, `pan on`, `rotate3d on` —, et `xlim` ou `view` rendent ensuite ce
qu'on voit ; le script du bureau qui pose et simule tous les blocs prend
sous Windows 8,1 s au bureau seul (58,4 s le 5), le profil de Linux (la lenteur qui
restait était celle du test et de la charge de la batterie) ; `toc(t)`,
`xlim('auto')`, `figure(f)` et `plot(Y)` d'une matrice ne se trompent
plus. Avec l'accord de l'utilisateur, `f = figure` rend l'objet figure
de MATLAB (`f.Name`, `groot`, une poignée affichée par ses propriétés),
et `format short` écrit les matrices comme MATLAB (facteur commun,
colonnes, `NaN` parmi des entiers, complexes). Enfin, `int64` et
`uint64` deviennent exacts sur leurs 64 bits — `intmax('int64')`
s'affiche `9223372036854775807`, `int64(2)^62 + 1` garde son dernier
chiffre — pour le calcul, la comparaison, l'indexation, le texte et les
`.mat`, `sum(…, 'native')`, `prod`, `max`, `min`, `abs` ; le
14 décembre, `cumsum`, `sort`, `unique`, les ensembles, `idivide`, les
opérations sur les bits, `typecast` et les deux-points les rejoignent ; le
23 décembre, les arrondis, `find`, `diag`, `repmat`, `median`, `mode`,
`dec2bin`, `sprintf('%x')` et les littéraux `0x…s64`. Le même jour, une
`MException` porte ses causes et garde sa pile, `delete` détruit un objet
handle avec sa dernière référence, et le débogueur tient ce qu'il
annonçait : conditions, `dbstop if error`, `dbstep n`, scripts lancés
d'une fonction (PR 33).

Du 7 au 12 décembre : une figure s'exporte en PNG sans dépendance
(`print -dpng`, `saveas`, `exportgraphics`, avec une police de traits
embarquée et l'anticrénelage) ; `get(h,'Color')` rend un triplet, comme
MATLAB, et `findobj` trouve une couleur sous toutes ses formes ; les
objets graphiques portent un `UserData`. Une figure porte des
`uicontrol` — boutons, curseurs, champs, listes, cases, panneaux,
groupes de boutons —, vrais widgets dans le bureau, dont les rappels
tournent dans le fil de calcul ; `uiwait` attend vraiment un geste,
`uiresume` ou la fermeture ; `guidata`, `gcbo`, `gcbf` et `findobj` sur
tout l'arbre sont là, et les boîtes standard aussi (`msgbox`, `questdlg`,
`inputdlg`, `uigetfile`, `waitbar`...). Sans écran, elles écrivent dans
le terminal ou y posent leur question.

Le 14 décembre : les classes appliquent leurs attributs d'accès
(`Access`, `SetAccess`, `Constant`, `Hidden`, `Abstract`, `Sealed`), avec
les messages de MATLAB ; les événements et les écouteurs sont là
(`addlistener`, `notify`, `PostSet`…) ; et les tests écrits pour
`matlab.unittest` (`TestCase`, `verifyEqual`, `runtests`) tournent tels
quels, `matlibre --test` rendant un code d'échec à l'intégration
continue. Une récursion profonde s'arrête sur l'erreur de MATLAB à
500 appels, partout la même : l'interpréteur tourne sur un fil à pile de
64 Mo. Et `figure` ouvre une
figure sans axe, comme MATLAB : l'axe naît au premier tracé.

Le 20 décembre : les surfaces s'éclairent — `light`, `lighting`,
`material`, `camlight`, avec le modèle de MATLAB — et `shading interp`
donne un vrai dégradé, le même en SVG, en PNG et dans la fenêtre ;
`ginput` lit des clics dans les figures du bureau ; les bulles de
données (`datatip`, `datacursormode`, le bouton de la barre d'outils)
s'y posent et s'exportent ; une fonction de tracé qui reçoit un axe en
tête (`plot(ax,…)`, `hold(ax,…)`, `cla(ax)`) agit sur lui.

Du 21 au 23 décembre : les valeurs par défaut des propriétés s'évaluent
une fois par classe ; `regexp` et `regexprep` ont leur propre moteur, qui
suit la page de MATLAB (`\<`, correspondances vides ignorées, jetons
imbriqués, conditions) ; les blocs `arguments`, jusque-là lus sans être
appliqués, vérifient tailles, classes et validateurs, et `import` existe.
Une instruction scalaire coûte six fois moins cher, et l'affectation
indexée garde la classe du tableau. Le bureau a son éditeur de variables
et signale les fichiers modifiés ailleurs ; `jsondecode` est natif, le
JPEG se lit et s'écrit. Dans Simulink : brancher un fil, Ctrl+G,
annotations, simulation pas à pas, masques (`Simulink.Mask`), points de
fonctionnement (`findop`, `linearize`), signaux de taille variable, et
les blocs arithmétiques calculés en C++. Simscape résout diodes,
transistors, interrupteurs, butées et frottements. `matlab.unittest`
lance les tests en fonctions, un test par section d'un script, les tests
à paramètres, connaît les contraintes de `verifyThat`, les fixations, les
greffons du lanceur, et écrit des rapports JUnit, TAP et HTML. `diary`
tient vraiment son journal, et les avertissements s'affichent dans la
fenêtre de commandes du bureau.

Les 24 et 25 décembre : `uifigure` et ses composants, le Simulation Data
Inspector et l'éditeur de masque de Simulink sont là. Côté tracés, un axe
donné en tête est lu partout, un nouveau tracé remet l'axe à neuf comme
dans MATLAB, chaque fonction rend l'objet que nomme sa page, `Position`
est la boîte de l'axe et `OuterPosition` son contour, `subplot` prend
toutes ses formes, `get(h)` et `set(h)` listent les propriétés, et un axe
vit dans un panneau ou un onglet. `tiledlayout` et `nexttile` font de
vraies dispositions en tuiles, avec titres communs, barre de couleurs et
légende dans une tuile. `timer` programme des actions, qui partent aussi
pendant qu'on tape une commande ou que le bureau est au repos, et `get` et
`set` lisent et règlent les objets des classes `matlab.mixin.SetGet`.
`datetime` lit les dates écrites comme sa page le dit et refuse une date
qui n'existe pas ; `uifigure` a ses arbres, son choix de date, son bouton
rotatif, ses menus, ses styles, le défilement et des tableaux qui se
corrigent case par case ; `compose` et `sprintf` suivent leurs pages.

## 1. Ce que MatLibre est aujourd'hui

Un interpréteur du langage MATLAB écrit en C++17, et une bibliothèque de
fonctions couvrant le noyau et cinquante-trois boîtes à outils. Rien n'y
reprend de code MathWorks : chaque fonction est écrite d'après la
documentation publique et vérifiée sur la propriété qui la définit.

| partie | contenu | lignes |
|---|---|---:|
| `src/coeur` | lexeur, analyseur, interpréteur, algèbre linéaire, édition de ligne | 13 109 |
| `src/bibliotheque` | 690 fonctions natives, en C++ | 23 851 |
| `src/graphique`, `src/console`, `src/bureau` | tracé, console, application de bureau | 11 575 |
| `toolbox` | 3 239 fichiers `.m`, dont 2 233 fonctions publiques recensées par `outils/audit.m` | 188 769 |
| `tests` | 47 scripts de test `.m` (et leurs classes et fonctions d'essai), 3 fichiers C++ | 47 139 |
| `exemples` | 53 programmes d'école, un par boîte à outils | 9 389 |

(Lignes comptées le 27 novembre 2026, commentaires compris.)

Le 1er janvier, la PR 54 a repris la moitié d'une branche d'octobre et novembre
jamais fusionnée : rappels et fiche des modèles Simulink, `dsmout`, fonctions
d'événement, `datestr` en entier (E80 ; ce qui reste est dans `reprise.md`).

**La couverture réelle est dans `couverture-reelle.md`** : 46 % des noms que
MathWorks publie pour MATLAB, 66 % sans le matériel, les formats scientifiques
et les liens avec d'autres langages. Les 99 % d'`outils/manques.m` ne valent
que pour une liste courte, écrite à la main. Celle-ci est vivante : une
fonction courante qui n'y figurait pas est une fonction qui n'existait
pas, et cent trente-neuf ont été ajoutées de cette façon — la famille
moderne des chaînes, les extrema locaux et les ruptures, les méthodes de
Krylov, les estimations de norme et de conditionnement, les graphes, les
résumés par groupe, les vingt-quatre validateurs d'arguments, les solveurs d'équations aux
dérivées partielles et de problèmes aux limites, la géométrie de calcul, les
interpolants et l'interpolation sur grille (interp2, interp3, interpn), la
lecture et l'écriture du XML, les
régions du plan et leurs opérations booléennes.

## 2. Ce qui est vérifié, et comment

Trois questions différentes, trois outils.

**Est-ce présent ?** `outils/manques.m` compare l'existant à
`documentation/reference-matlab/*.txt`, une liste par domaine. Il écrit
`documentation/manques.md`.

**Est-ce documenté ?** `outils/audit.m` mesure, pour chaque boîte à
outils, la part de fonctions dont l'aide dépasse une ligne, celles qui
portent un exemple, et celles qu'un test ou un exemple nomme. Il écrit
`documentation/audit.md`. Les trois colonnes sont à **100 %**.

**Est-ce que ça marche ?** Trois niveaux de contrôle :

- `outils/verifierExemples.m` exécute le bloc « Exemple » de chaque fiche
  `.m`, chacun dans une portée à lui. Il sert à écrire ; il a trouvé
  quatre-vingt-onze exemples cassés dans douze boîtes à outils, presque
  tous employant une variable que personne n'avait définie.
- `tests/scripts/test_aide.m` fait le même contrôle dans la suite de
  tests, sur les 655 fiches natives et les 2 198 fiches de toolbox, et
  exige de surcroît un « Voir aussi » sur chacune.
- `outils/verifierValeurs.m` compare aux valeurs qu'ils annoncent en
  commentaire (« `num2str(pi) % '3.1416'` ») les exemples des fiches :
  1 417 valeurs, 34 écarts au premier passage — un défaut de
  `histcounts`, corrigé, et une trentaine de fiches à reprendre. Il
  tourne dans la batterie (test `aide_valeurs`) et lit aussi les
  tableaux : 1 730 valeurs, aucun écart.
- Sous ASan, UBSan, TSan et valgrind (`-DMATLIBRE_ASSAINIR`), avec deux
  fuzzeurs (`outils/fuzz/`) et `outils/eprouverNatives.sh`, l'audit de
  reprise a trouvé et corrigé une lecture hors bornes, dix-huit courses
  entre les fils de `parfor`, quatorze plantages de fonctions natives et
  un lexeur qui bouclait sans fin ; `valgrind` ne trouve aucune fuite.
- `tests/scripts/test_exemples.m` exécute les 53 programmes d'école, qui
  ne se contentent pas d'appeler les fonctions : chacun vérifie ce que la
  théorie prédit.
- **L'intégration continue** (`installation.md`) refait ces contrôles
  sans qu'on y pense : à chaque poussée, une construction qui doit être
  sans avertissement et tous les tests de moins d'une minute ; chaque
  nuit, la batterie entière, puis sous ASan et UBSan, en couverture
  (`outils/couverture.sh`), sans Qt avec l'installation, et sur macOS et
  Windows. Les premières nuits sur `main` ont trouvé deux défauts propres
  à macOS et Windows (le chemin de l'interpréteur, le séparateur de
  `path`) et, sous ASan, un défaut de `parfor` (une concaténation
  recollée dans le désordre), corrigés ; ASan y passe en quatre parts
  parallèles. `reprise.md` (section 6) dit ce qui reste à relire.

La règle de vérification est la même partout : **on vérifie la propriété
qui définit la fonction, jamais une constante recopiée**. Le tableau
suivant en donne quelques-unes, prises dans les tests.

| ce qui est vérifié | propriété |
|---|---|
| dynamique du bras plan | matrice de masse, gravité et Coriolis contre la forme close, à 1e-15 |
| dynamique directe et inverse | l'une annule l'autre, à 1e-15 |
| séquences d'Euler | les douze font l'aller-retour à 2e-16 |
| cinématique inverse UR5 | converge en neuf itérations à 1e-7 |
| logarithme de matrice | `expm(logm(A)) = A` à 3e-15 sur un bloc de Jordan |
| matrices de Hadamard | orthogonales à zéro machine pour n ∈ {1,2,4,8,12,16,20,24,32} |
| transformations de bande | -3 dB en Wn pour Butterworth, l'ondulation pour Chebyshev I |
| ondelettes | reconstruction parfaite ; l'énergie des sous-bandes somme à 100 % |
| transformée de Hadamard rapide | conserve l'énergie et s'inverse au facteur N près |
| noyau de machine à vecteurs de support | symétrique, multiplicateurs dans la boîte, contrainte d'égalité tenue |
| couleurs | la matrice sRGB envoie le blanc sur D65 ; les aller-retours reviennent |
| code de Gray | deux symboles voisins ne diffèrent que d'un bit |
| entrelaceur | refuse ce qui n'est pas une permutation |
| Kalman | l'incertitude décroît en prédiction, décroît encore en correction |
| navigation à l'estime | l'erreur croît linéairement ; le filtre la borne |
| chaleur en 1-D (`pdepe`) | le mode propre sin(πx)e^(−π²t) retrouvé ; l'écart divisé par quatre quand les mailles doublent |
| symétries cylindrique et sphérique | les modes exacts J₀(j₀r)e^(−j₀²t) et sin(πr)/r e^(−π²t), à l'ordre deux |
| volumes finis (`pdepe`) | à flux nul aux deux bouts, l'intégrale de u se conserve à 1e-6 |
| problème aux limites (`bvp4c`) | sin retrouvé à 1e-6 ; x³ exactement, la formule étant d'ordre quatre |
| interpolation de `pdeval` | exacte sur les paraboles, valeurs et dérivées, maillage inégal compris |
| triangulation de Delaunay | aucun point dans un cercle circonscrit, à 1e-9 ; les triangles pavent exactement l'enveloppe convexe |
| enveloppe convexe de l'espace | Euler V − E + F = 2 ; 2n − 4 facettes quand tous les points y sont ; volume exact du cube et du tétraèdre |
| forme alpha | à rayon infini, l'aire est celle de l'enveloppe convexe ; deux amas éloignés font deux régions |
| interpolant dispersé | exact sur tout plan, et repasse par les données |
| `pchip` contre `spline` | sur une marche, l'un ne dépasse jamais, l'autre ondule de 0,128 |
| `makima` contre `akima` | sur un palier suivi d'une pente, l'un reste plat, l'autre ondule de 0,074 |
| héritage de classe | une dérivée reçoit propriétés et méthodes, la redéfinition l'emporte, `isa` remonte la chaîne |
| formats d'échange | écrire puis relire rend ce qu'on avait — lignes, XML, JSON, attributs et caractères réservés compris |
| courbe de l'espace | `plot3` garde ses trois coordonnées ; sur une hélice, les points tombent sur le cylindre à 1e-16 |
| opérations booléennes | l'union vaut la somme moins l'intersection ; un carré ôté d'un autre laisse un trou, et le centre du trou n'est plus dedans |
| factorisation symbolique | le produit des facteurs vaut l'expression de départ, en six points choisis |
| racines rationnelles | trouvées exactement par le théorème qui les borne : 6x²−5x+1 rend 1/3 et 1/2, x²+1 n'en rend aucune |
| réécriture symbolique | Euler, Weierstrass et les logarithmes : la forme change, la valeur reste, à la précision machine |
| éléments simples | le produit des termes vaut la fraction de départ, en quatre points choisis |
| dérivées hyperboliques et réciproques | comparées à une différence finie, jamais recopiées d'une table |
| une poignée graphique | dit sa vraie classe ; deux sortes concaténées restent des poignées |
| `onCleanup` | la tâche part au retour normal, au `return` anticipé et sur une erreur ; l'ordre est celui d'une pile ; un échec n'arrête pas les autres |
| magasins de données | la boucle « tant qu'il reste, lire » se termine, ne saute rien et ne compte rien deux fois ; la réunion des morceaux redonne le tout |
| magasins appariés et transformés | `combine` s'arrête sur le plus court des magasins, jamais sur le plus long ; `transform` n'évalue sa fonction qu'à la lecture, et sur le morceau lu — le dernier, plus court, lui arrive tel quel |
| calcul différé (`tall`) | `gather` rend exactement ce qu'aurait rendu la même chaîne sur le tableau ordinaire, et une chaîne bâtie sur un calcul qui échoue ne se manifeste qu'au `gather` — preuve qu'aucune étape n'a eu lieu avant |
| matrices symboliques | `A*inv(A)` développé puis évalué en un point rend l'identité, sans qu'aucun pivot n'ait été supposé non nul |
| échange des niveaux d'une table | `inner2outer` appliqué deux fois redonne la table de départ : aucune donnée ne bouge, seule la façon de la nommer change |
| Parquet | la table relue porte les mêmes valeurs et les mêmes classes ; et le fichier de référence de `tests/donnees`, écrit par une autre implémentation, se lit ici — sans quoi l'aller-retour ne prouverait que la cohérence de MatLibre avec lui-même |
| lettres accentuées | un texte compte des caractères : `numel('été')` rend 3, `upper('été')` rend `ÉTÉ`, `fliplr`, `strfind` et `regexp` donnent des positions de caractères ; `test_accents` éprouve une centaine d'appels |
| encodages de caractères | `native2unicode(unicode2native(t))` rend `t`, et l'aller-retour par les points de code conserve jusqu'aux caractères à quatre octets |
| spline « not-a-knot » | elle reproduit exactement tout polynôme de degré trois, et à trois points la parabole qui passe par eux |
| réponse impulsionnelle | `y(0)` vaut `C*B`, non zéro : une impulsion charge l'état, et la réponse est la réponse libre qui suit |
| programme linéaire | le point rendu respecte les contraintes, une par une ; un problème sans solution est annoncé comme tel plutôt que résolu de travers, et `intlinprog` s'y appuie pour ne rendre que des entiers admissibles |
| drapeaux des solveurs | ils disent la vérité : `quadprog` et `fmincon` rendent -2 et un résultat vide quand aucun point n'est admissible, `fsolve` -2 quand le résidu n'est pas nul, `fminsearch` 0 quand c'est le compteur d'itérations qui l'a arrêté |
| légende et barre de couleurs | leur chaîne est la leur : écrire dans la légende ne touche pas au titre de l'axe, et le relire ne rend pas le titre à sa place |
| arbre graphique | une figure a ses axes pour enfants, un axe a sa figure pour parent, et `delete` retire vraiment l'objet du tracé |
| aller-retour de `squareform` | il est exact pour deux points comme pour mille : un scalaire est le vecteur de distances d'une paire, non la matrice d'un point unique |
| cycles d'un graphe | chaque cycle est énuméré une fois et une seule — le graphe complet à quatre sommets en a sept, quatre triangles et trois quadrilatères ; la base de cycles en compte E − N + C |
| condensation | elle est toujours sans circuit : s'il en restait un, les composantes qu'il relie n'en feraient qu'une |
| réduction transitive | elle a la même fermeture transitive que le graphe de départ, avec le moins d'arcs possible |
| isomorphisme de graphes | la permutation rendue transporte effectivement les arêtes ; deux graphes de même suite de degrés ne sont pas pour autant isomorphes — le cycle à six sommets n'est pas la réunion de deux triangles |
| schéma-bloc | le rang d'un bloc est le plus long chemin qui y mène, non le plus court : une sommation alimentée par deux branches attend la plus longue ; un lien qui referme une boucle est mis à part, et tracé en retour à sa propre profondeur |
| ordre de calcul d'un schéma | un bloc à transmission directe est calculé après son entrée, fût-il déclaré avant elle : le carré d'une rampe vaut t², non t² d'un pas plus tôt |
| intégrateur discret | les trois méthodes de Simulink se distinguent exactement d'un demi-pas d'échantillonnage sur une entrée constante — Euler avant l'intègre juste, Euler arrière avance d'un pas, le trapèze d'un demi |
| batteries croisées sur le catalogue | chaque type de bloc est simulé seul, sur un scalaire et sur un vecteur, refermé sur lui-même dans une boucle sous trois solveurs, placé seul dans un sous-système activé, déclenché, itéré ou masqué, puis en amont et en aval des autres : plus de deux mille modèles, dont aucun ne tombe sur une erreur interne — chacun se simule, ou il est refusé par une erreur `Simulink:…` dont le message nomme le bloc par son chemin, comme le ferait Simulink. Les paires complètes — treize mille modèles — ont trouvé une Transfer Fcn réduite à un gain qui ne se simulait pas, et une MATLAB Function qui ne se laissait pas refermer dans une boucle |
| le modèle par son nom | le même modèle bâti par la forme de MATLAB — noms, chemins, poignées — et par valeur se simule de même : la boucle fermée de 1/(s+1)² tend vers 1/2, vers 2·4/5 avec un gain de 4 posé dans un sous-système par son chemin, vers 2·9/10 une fois ce gain réglé à 9 par `set_param('m/regul/k',…)` ; la ligne d'un port, ses bouts, `LineHandles` et `PortConnectivity` se recoupent ; enregistré sous un autre nom, fermé et relu, le modèle rend la même sortie à 1e-12 |
| « end » dans une chaîne | `out.yout{1}.Values.Data(end)` : au bout d'une chaîne qui traverse un objet à `subsref` surchargé, `end` vaut la taille de ce que la chaîne rend à cet endroit, que le pas d'avant soit un point, des accolades ou des parenthèses |
| appels en instruction | `pkg.f(x);`, `Classe.statique(x);` et `obj.methode(x);` s'appellent sans sortie demandée, comme toute fonction écrite en instruction : une sortie que la fonction ne pose que sur demande n'est pas due, et celle qu'elle pose va dans `ans` — `Simulink.BlockDiagram.arrangeSystem('m');` échouait faute de sortie |
| tracés logarithmiques | un Bode de 1e-4 à 1e4 rad/s en quatre mille points : la réduction aux points visibles se fait par colonne de l'écran, égale en décades, dans le SVG comme dans la fenêtre du bureau — elle se faisait en abscisse linéaire, gardait quatre points de tout ce qui est sous 20 rad/s, et le Bode devenait un segment |
| marges de stabilité | `margin` lit les traversées sur la réponse exacte, par dichotomie : la boucle d'Ogata K/(s(s+1)(s+2)) a une marge de gain de 6 à √2 rad/s et une marge de phase de 53,4107862° à 0,4457480 rad/s, au dernier chiffre près celles de SciPy — la grille seule donnait 6,0000109 |
| instants inégaux | `step`, `impulse` et `lsim` calculent à pas fixe : des instants inégalement espacés sont refusés, comme dans MATLAB — ils donnaient une réponse fausse, sans le dire : dix d'écart sur un échelon de dix |
| blocs commentés | sur la chaîne 3 → ×2 → ×5, la sortie vaut 30, puis 15 le premier gain traversé, 0 une fois retiré, 3 les deux traversés ; `linmod` rend de même 7, 1 puis 0 ; un sous-système se commente entier ou bloc par bloc ; un bloc qui n'a pas autant d'entrées que de sorties ne se traverse pas, un port de sous-système ne se commente pas, et l'erreur nomme le bloc ; le réglage survit à l'aller-retour en `.slx` |
| restructurer un modèle | regroupé, déplié, regroupé tout entier — ses Inport et ses Outport compris, que des ports de même nom et de même rang remplacent dehors —, le modèle garde sa linéarisation [3 ; 1] à chaque étape ; un nom pris passe au rang suivant ('g' devient 'g1'), les priorités partent au dépliage, et un sous-système masqué, lié, commenté, atomique, conditionnel ou à variantes ne se déplie pas, comme dans Simulink |
| cas de la littérature | cinq modèles bâtis sous la forme de MATLAB, chacun contre sa référence publiée et contre un calcul indépendant (SciPy) : le moteur à courant continu de *Control Tutorials for MATLAB and Simulink* — pôles −2,0025 et −9,9975, montée de 1,1350 s, établissement de 2,0652 s, écart de 3·10⁻⁷ à la solution exacte — ; l'oscillateur de Van der Pol sous deux jeux de configuration — période 6,6632869 s, amplitude 2,0086199 — ; la boucle d'Ogata — marges 6 et 53,41°, oscillation à 2π/√2 pour K = 6 — ; le régulateur de vitesse du même tutoriel, blocs commentés — 10 (1 − e^(−0,8 t)) exactement, 9,4118 m/s pour le P seul — ; le moteur en boucle PI regroupé en sous-système puis déplié — dépassement de 30,49 %, pôles −1,99978 et −5,00011 ± 13,22954 j |
| nom=valeur | `f(x, Tol=1e-3)`, la forme de MATLAB depuis R2021a, passe `"Tol", 1e-3` : le nom en chaîne ; un argument ordinaire qui suit un nom=valeur est refusé à l'analyse avec le message de MATLAB, et la forme n'indexe pas une variable — `v(a=1)` et `v(a=1) = 4` sont refusés en le disant |
| options en chaîne | `figure("Name", …)`, `figure(Position=…)`, `surf(Z, EdgeColor="none")` : un nom d'option en chaîne vaut un nom en char, comme dans MATLAB ; `surf` et `imagesc` ne prennent plus la dernière option pour leurs données — `surf(Z,'EdgeColor','none')` dessinait les codes de caractères de 'none' — ni `histogram` le nom d'une option pour des bords — `histogram(x,'BinWidth',1)` rendait sept effectifs nuls, et le refuse désormais en le disant ; `histcounts` lit NumBins et BinEdges |
| points d'analyse | sur la boucle fermée de C = 4 et P = 1/(s+1)², chaque point rend sa formule à 1e-8 près sur trois pulsations : la boucle fermée 4P/(1+4P), le procédé seul par une coupure posée dans le sous-système du régulateur, le régulateur seul (D = 4), le transfert de boucle −4P avec le signe du schéma, la sensibilité 1/(1+4P) et sa complémentaire ; deux points sur le même signal se suivent dans l'ordre donné ; un signal vecteur compte une voie par élément ; un retard qui hérite sa période du signal la garde quand un point s'y pose, et le point qui la changerait est refusé en nommant le bloc |
| jeux de configuration | régler le jeu actif règle le modèle, et réciproquement ; un jeu attaché n'y change rien tant qu'il n'est pas actif ; activé, `sim` s'arrête à son StopTime avec son pas — 13 instants pour 3 s à 0,25 — et l'ancien jeu, réactivé, revient entier : 11 instants pour 5 s à 0,5 |
| paramètres fautifs | chaque paramètre de chaque bloc reçoit une valeur qu'on pourrait taper par erreur — une variable qui n'existe pas, NaN, vide, une matrice, un nombre négatif, un complexe, une expression mal formée : 1 808 essais, et chacun se simule ou tombe sur une erreur de Simulink qui nomme le bloc. Une erreur imprévue pendant la compilation nomme le bloc qu'on compilait ; pendant la simulation, `sim` la rejoue en notant chaque bloc calculé, pour nommer celui où elle tombe et le paramètre qui paraît fautif |
| réseaux physiques tirés au hasard | des échelles électriques, mécaniques, thermiques et électromécaniques d'éléments idéaux, dont la transmittance se calcule par les impédances complexes sans passer par la mise en équations : LINMOD la retrouve à 1e-8 près, et SIM, sous un solveur tiré au hasard parmi douze, la réponse indicielle exacte que donne EXPM. Chacune reçoit ensuite une faute tirée au hasard — référence ou Solver Configuration absents, second Solver Configuration, domaines mêlés, paramètre ou unité fautifs —, que Simulink refuse en la nommant. La batterie a trouvé un ode113 qui s'effondrait aux tolérances fines — il baisse désormais l'ordre d'Adams après un pas refusé, et repart de l'ordre un après trois — et un Solver Configuration isolé qu'on disait « singulier » |
| blocs et types | chaque type de bloc du catalogue nourri de chacun des neuf types de données — double, single, int8, uint16, int32, booléen, virgule fixe, énuméré, complexe — : 2 232 modèles, dont chacun se simule ou est refusé en nommant le bloc, et la classe de chaque sortie suit les règles de Simulink — le type de l'entrée pour un aiguillage, un retard ou une conversion de signal, l'entier ou la virgule fixe gardés par un calcul, un booléen pour une comparaison. Chaque type de bloc est aussi nourri d'un scalaire, d'une ligne, d'une colonne et d'une matrice : un calcul élément par élément garde la forme de son entrée. Les batteries ont trouvé Real-Imag to Complex qui perdait sa partie imaginaire en virgule fixe, Magnitude-Angle to Complex qui arrondissait un complexe en entier, des booléens soustraits comme des booléens, Trigonometric Function qui refusait la simple précision, un Switch Case qui choisissait d'après un vecteur, et des signaux de Simulink qu'on reliait directement aux blocs de signaux physiques |
| cadences et solveurs | chaque type de bloc nourri de signaux échantillonnés se simule sous FixedStepDiscrete, ode1, ode3 et ode4 : un modèle discret rend exactement les mêmes valeurs sous chacun — 351 comparaisons —, un état continu refuse FixedStepDiscrete, une période qui n'est pas un multiple du pas est refusée en nommant le bloc |
| types énumérés | une machine à états — un retard dont la condition initiale est un membre, une MATLAB Function qui rend l'état suivant — parcourt rouge, vert, orange dans l'ordre, et To Workspace comme le journal rendent des membres, non des nombres ; un Multiport Switch, un Switch Case désignés par des membres choisissent la branche du membre, et le programme engendré aiguille comme SIM ; vingt-deux fautes — un calcul sur un membre, un membre donné à un gain, deux énumérations mêlées, une condition initiale numérique, une énumération inconnue ou sans valeurs entières, une valeur qui n'est celle d'aucun membre — sont refusées en nommant le bloc |
| retard pur | il décale sans déformer : sur une rampe, la sortie est la rampe elle-même translatée du retard, à 1e-12 |
| linéarisation | sur un modèle linéaire, LINMOD rend exactement les matrices que la théorie donne, valeurs propres comprises ; sur une saturation, la pente locale — un dans la bande, zéro au-delà |
| point d'équilibre | TRIM rend la dérivée qu'il a atteinte, non seulement le point : un équilibre se reconnaît à ce que DX y est nul |
| modèle enregistré | SAVE_SYSTEM puis LOAD_SYSTEM redonnent le même câblage, les mêmes paramètres — matrices comprises — et le même comportement sous LINMOD |
| taille d'une figure | `figure('Position',…)` la fixe vraiment : le SVG porte la largeur et la hauteur demandées, et une unité que MatLibre ne mesure pas est refusée plutôt qu'ignorée |
| espace de travail partagé | un paramètre de bloc écrit `'K'` vaut ce que vaut K au moment où l'on simule : changer K et relancer `sim` change le résultat sans que le modèle ait bougé, et le modèle porte toujours l'expression, non sa valeur |
| échanges avec l'espace de travail | un bloc « vers l'espace de travail » y crée sa variable, et un bloc « depuis l'espace de travail » relit la sienne — aux instants donnés, la valeur donnée ; entre eux, la droite qui les joint ; au-delà, la dernière tenue |
| bibliothèque du bureau | chacun des quarante blocs que la fenêtre Simulink propose est posé puis simulé par le test : elle ne peut donc pas offrir au clic un bloc que `sim` ne connaîtrait pas |
| l'éditeur suit l'espace de travail | un bloc ajouté au modèle depuis la console paraît sur la toile de l'éditeur sans qu'on y touche : le test le vérifie en comptant les blocs et les liens que l'explorateur montre |
| `int64` exacts | `sprintf('%d', intmax('int64'))` rend 9223372036854775807 ; `int64(2)^62 + 1` en diffère de 1, et `intmax - 1` de `intmax` ; la saturation (intmax + 1, intmin − 1, −intmin), l'arrondi de la division loin de zéro, un demi ajouté à 2^62 + 1 qui donne 2^62 + 2, 3^39 au dernier chiffre ; une valeur écrite au bout d'un tableau, supprimée, concaténée, transposée garde ses 64 bits, et un `.mat` les relit tels quels — les octets du fichier portent 2^63 − 1, non le double 2^63 |
| les poignées de figure | `f = figure` est un `matlab.ui.Figure` égal à `gcf` ; `f.Name` écrit se relit par `get(f.Number,'Name')`, et réciproquement ; `double(f)` rend le numéro ; `groot` porte la figure courante et ses enfants ; une propriété inconnue est refusée sous `MATLAB:hg:InvalidProperty` ; l'affichage d'une figure ou d'un axe ne montre plus de champ interne ; au bureau, le titre est « Figure 5: Mesures », le fond suit Color, une figure Visible 'off' n'ouvre pas de fenêtre |
| la souris dans une figure | un cran de molette au centre d'un tracé de 0 à 10 rapproche de 15 % — `xlim` rend une largeur de 8,5 exactement ; glisser de soixante pixels à droite fait venir ce qui est à gauche ; la loupe arrière double la largeur ; « Restaurer la vue » rend les bornes automatiques (`xlim('mode')` : 'auto') ; sur une surface, glisser de (40, 20) pixels tourne la vue de −37,5° / 30° à −57,5° / 40° ; `zoom on` et `rotate3d on` cochent l'outil dans la fenêtre — chaque geste vérifié par des événements de souris, puis relu par le programme |
| la toile et le SVG s'accordent | une surface remplie est peinte de la même façon des deux côtés — la toile figeait l'opacité à 0,4 et prenait le contour sur la couleur de fond, si bien qu'un polygone blanc au bord noir y perdait son bord ; c'est mesuré en comptant des pixels |
| la toile se travaille | prendre un bloc et le déplacer pose sa POSITION dans le modèle, tirer depuis son bord droit jusqu'à un autre bloc pose un lien, « Suppr » retire ce qui est choisi : chaque geste devient une commande, et le test la vérifie en événements de souris puis en relisant le modèle |
| un fil ne revient pas sur ses pas | quand la cible n'est pas devant la source — ce qu'un bloc déplacé à la souris rend courant —, le fil contourne par un couloir et entre par la gauche ; une liaison directe aurait rebroussé chemin, la pointe de flèche à l'envers |
| une place tenue | un bloc qui porte POSITION garde sa place : le rangement par couches ne le déplace plus, et la figure d'OPEN_SYSTEM le montre là où l'éditeur l'a laissé — une seule géométrie pour les deux |
| les réglages d'un bloc | un double-clic les ouvre ; seuls les champs touchés ressortent en `set_param`, et le renommage vient en dernier — quand l'ancien nom désigne encore le bloc |
| renommer un bloc | `set_param(m,'k','Name','correcteur')` le renomme au lieu de poser un réglage nommé Name, les liens le suivent — ils désignent les blocs par leur rang — et le modèle se simule encore |
| défaire et refaire | chaque modification met l'état d'avant en réserve, et `Ctrl+Z` le rend ; un chemin neuf efface ce qu'on pouvait refaire, et défaire quand il n'y a rien à défaire rend le modèle tel quel plutôt que d'échouer |
| choisir plusieurs blocs | un rectangle tracé sur le vide prend ce qu'il touche, `Ctrl+A` prend tout, `Échap` lâche tout ; les déplacer les déplace tous, en une seule commande |
| du schéma au programme | le `.m` que MATLIBRE_SL_PROGRAMME écrit rend les mêmes nombres que `sim`, au bit près — écart maximal nul sur tous les signaux —, sans appeler Simulink : des variables, une boucle sur les instants, de l'arithmétique |
| un réglage figé vaut sa valeur | un gain écrit `'K'` devient `4 * ecart` dans le programme engendré, et la lettre n'y paraît plus : le programme ne peut pas dépendre d'un espace de travail qu'il n'a pas, et changer K après coup ne le change plus |
| un bloc qui ne s'écrit pas est nommé | ce que le traducteur ne sait pas rendre est refusé sous `Simulink:programme:BlocNonEcrit`, le bloc nommé, plutôt que traduit de travers |
| l'aller-retour du schéma | `save_system` puis relecture redonnent le même câblage et les mêmes réglages — l'expression, non sa valeur ; c'est le seul des deux chemins qui revienne, on ne remonte pas d'un calcul au schéma qui l'aurait produit |
| un sous-système est le schéma qu'il abrège | un modèle où un correcteur est enfermé dans un bloc rend, au bit près, ce que rend le même schéma écrit à plat — deux niveaux d'emboîtement compris ; le relevé porte ses blocs sous le nom « sousSysteme/bloc », et le sous-système lui-même la valeur de sa sortie |
| les entrées d'un sous-système se raccordent par leur rang | le lien qui arrive sur la deuxième entrée va au bloc INPORT dont Port vaut 2, quel que soit l'ordre où les INPORT ont été écrits ; un lien sur une entrée qui n'existe pas est refusé en nommant le bloc |
| un schéma emboîté s'écrit et se relit | le `.m` qu'écrit `save_system` bâtit le modèle du sous-système dans sa propre variable avant de le donner au bloc, et le modèle relu se simule à l'identique |
| descendre et remonter | un double-clic sur un sous-système ouvre son schéma dans la toile ; ce qu'on y modifie en sort, est modifié, et y est reposé — en une seule commande, si bien que `Ctrl+Z` le défait d'un coup |
| un retard est porté ou refusé, jamais oublié | `InputDelay`, `OutputDelay` et `IODelay` sont des propriétés du modèle : la réponse temporelle est la même décalée — écart nul après le décalage —, la réponse fréquentielle vaut exactement `H(jw)·e^(-jwD)`, et le module n'en bouge pas d'un ulp |
| un retard mange la marge | un double intégrateur n'a pas de marge de gain finie ; un retard de 0,3 s lui en donne une — c'est ce que `margin` doit voir, et ne voyait pas quand le retard était rangé sans être lu |
| ce qui ne sait pas porter un retard le nomme | `lqr`, `kalman`, `rlocus`, `feedback` et `connect` refusent un modèle retardé sous `Control:ltiobject:delayNotSupported` ; un retour d'état calculé sur (A,B,C,D) aurait ignoré le temps de transport, et le correcteur aurait eu l'air réglé sans l'être |
| Padé serre le retard à chaque ordre | l'écart de phase au retard exact décroît strictement de l'ordre 1 à 3 à 6, et vaut moins d'un millionième de degré à l'ordre six : c'est la propriété qui définit l'approximation, non une tolérance choisie |
| une réponse à plusieurs voies se superpose | `lsim` sur deux entrées rend la somme des réponses à chacune, et chaque sortie la somme des voies qui y arrivent ; `step` et `impulse` rendent NT × NY × NU, `bode` NY × NU × NW, et chaque case égale la voie prise seule par `sys(i,j)` |
| le bloqueur d'ordre zéro est exact, intégrateurs compris | un échelon sur `1/s²` donne `t²/2` exactement aux instants de la grille ; l'ancienne formule se rabattait sur `B·dt` dès que A n'était pas inversible, et rendait 12,475 au lieu de 12,5 à cinq secondes |
| une marge ne se mesure que sur une voie | `margin`, `allmargin` et `bandwidth` refusent une matrice de transferts sous `Control:analysis:RequiresSISO`, au lieu de rendre un nombre calculé sur un tableau aplati |
| la norme d'un modèle | `norm(sys)` rendait 0 — la norme numérique appliquée à l'objet ; c'est la norme H2, égale à `sqrt(trace(C·Wc·C'))` par le grammien, et `norm(sys,Inf)` la norme H∞ |
| valeurs propres généralisées, B singulière | `eig(A,B)` rendait des nombres quelconques par `B\A` ; les valeurs finies annulent à présent `det(A − λB)`, il y a autant de valeurs infinies que B a perdu de rang, et un faisceau singulier rend NaN, comme MATLAB |
| zéros de transmission à plusieurs voies | la matrice de Rosenbrock perd son rang au zéro rendu : `(s+3)/(s+1)` apporte son zéro en −3, exactement |
| une propriété qu'une classe ne déclare pas est refusée | l'écrire la posait sur l'objet, où personne ne la lisait : `sys.InputDelay = 2` avait l'air pris et ne valait rien. L'interpréteur la refuse à présent en nommant la classe et ses propriétés |
| un clic n'est pas un déplacement | choisir un bloc sans le bouger n'écrit plus sa POSITION dans le modèle : la pile d'annulation ne grossit plus d'un état identique, et la commande qui suit le clic ne se perd plus, refusée pendant ce calcul inutile |
| l'ordre d'un solveur se mesure | l'erreur d'ode1, ode2, ode3 et ode4 décroît comme le pas à la puissance 1, 2, 3 et 4 : halver le pas la divise par 2, 4, 8 et 16 — c'est mesuré sur `x' = −x`, dont la solution est connue, et non recopié d'une table |
| un oscillateur non amorti | Euler en enfle l'amplitude, ode4 le suit : au même pas, l'écart au cosinus passe de 5·10⁻² à 7·10⁻¹⁰ ; c'est la différence qui compte en pratique, non la pente asymptotique |
| un état qui n'est pas continu ne s'intègre pas à mi-pas | un modèle portant un retard ou un bloc échantillonné est refusé sous ode2, ode3 ou ode4 en nommant le bloc, et se simule sans rien dire sous ode1 |

## 3. État par boîte à outils

Les trois colonnes de mesure sont à 100 % partout ; la colonne
« profondeur » dit ce qui est réellement couvert, et c'est elle qui
distingue une boîte complète d'une boîte esquissée.

| boîte à outils | fonctions | profondeur |
|---|---:|---|
| statistiques | 272 | complète : lois, tests, régression, classification, mélanges, HMM |
| signal | 205 | complète : conception RIF et RII, analogique et numérique, spectres, mesures d'impulsion |
| matlab | 290 | noyau du langage, en complément des 673 natives |
| finance | 148 | complète : indicateurs techniques, portefeuille, actualisation |
| images | 138 | complète : morphologie, filtres, couleur, segmentation, texture |
| ondelettes | 129 | complète : DWT, paquets, MODWT, CWT, débruitage |
| communications | 115 | complète : modulations, codage, canaux, mesures |
| automatique | 108 | complète : représentations, réponses, lieux, correcteurs |
| apprentissage-profond | 76 | couches, entraînement, différentiation automatique |
| robuste | 73 | valeurs singulières, marges, incertitude |
| flou | 70 | Mamdani et Sugeno, ANFIS, partitionnement |
| robotique | 62 | arbre de corps rigides, RNEA, cinématique inverse, mobiles |
| vision | 60 | points d'intérêt, appariement, géométrie épipolaire, flot optique |
| instruments-financiers | 55 | obligations, options, courbes de taux, arbres |
| types | 42 | tables, temps, durées, catégories, séries temporelles (`timeseries`) |
| econometrie, gestion-risques | 31 | ARIMA, GARCH, valeur en risque, grilles de score |
| identification | 27 | ARX, ARMAX, OE, BJ, sous-espace |
| symbolique | 44 | dérivation, intégration, simplification, limites |
| ajustement-courbes | 23 | modèles nommés, surfaces, lissage |
| virgule-fixe | 17 | `fi`, `numerictype`, `fimath`, `fixdt` : meilleure précision, six arrondis, saturation ou repli, calcul en pleine précision ou à taille imposée, `bin`, `hex`, bornes |
| optimisation, optimisation-globale | 35 | linéaire, quadratique, non linéaire, génétique, recuit |
| interface | 15 | composants et rappels, sans boucle d'événements modale |
| stateflow | 16 | machines à états : hiérarchie, régions parallèles, historique, logique temporelle, langage d'action, jonctions, fonctions et tables de vérité, événements d'entrée et de sortie |
| simulink | 28 | schémas-blocs : deux cent cinquante-cinq types de blocs, signaux vecteurs, boucles algébriques, pas fixe et pas variable avec passages par zéro, linéarisation, équilibre, simulations en série (`parsim`) |
| les 29 autres | 2 à 9 | esquisses : les fonctions les plus employées du domaine |

Les boîtes de deux à neuf fonctions — acquisition, aérospatial, audio,
lidar, maintenance prédictive, radar, RF, véhicule… — ne prétendent pas
couvrir leur domaine. Elles en donnent le rouage central, vérifié, et un
programme d'école qui montre à quoi il sert.

## 4. Ce qui reste à faire

| sujet | état | ce qu'il faudrait |
|---|---|---|
| Interface graphique | `uicontrol`, `uipanel`, `uibuttongroup` et les boîtes standard dans une figure du bureau ; `uiwait` attend vraiment ; `uifigure` et une trentaine de composants dans une fenêtre d'application, menus, `uiprogressdlg` et `uicolorpicker` compris | `uihtml`, laissé de côté (il demanderait Qt WebEngine) ; App Designer ; `Interruptible`, `BusyAction`, `KeyPressFcn` (`hors-fonctions.md`) |
| Simulink | deux cent cinquante-cinq types de blocs — sources, opérations, logique, non-linéarités, aiguillage, continus, discrets, sous-systèmes, sorties — sur des signaux scalaires, vecteurs et matrices, avec des blocs à plusieurs sorties ; chaque modèle est compilé comme dans Simulink — paramètres, ports, dimensions, périodes vérifiés, chaque erreur nommant le bloc par son chemin — puis ordonné ; les boucles algébriques sont résolues par Newton ; tous les solveurs de Simulink : ode1 à ode5, ode8, ode1be et ode14x (implicites), odeN (la formule que choisit sa méthode d'intégration) et FixedStepDiscrete à pas fixe ; ode45, ode23, ode113 (Adams, ordre variable), ode15s (NDF, ordre variable), daessc (BDF, ordre variable), ode23s, ode23t et ode23tb (raides) à pas variable, avec détection et localisation des passages par zéro, arrêt exact sur les instants d'échantillonnage et les cassures des sources ; les sous-systèmes conditionnels — Enable, Trigger, If, Switch Case, Merge —, avec la tenue ou la remise à zéro de leurs sorties et de leurs états, le sous-système remettable — son port Reset, au front montant, descendant ou aux deux, ou au niveau, remet tous les états du dedans, continus, discrets, diagrammes et itérations compris — et le sous-système atomique, dont SystemSampleTime impose la période aux blocs qui l'héritent et refuse en les nommant ceux qui en ont une autre ou sont continus ; le Goto Tag Visibility ouvre à son système la portée d'un Goto « scoped », et le Floating Scope n'a pas d'entrée ; le Probe mesure son entrée — largeur, période et décalage, complexité, dimensions —, le Data Type Duplicate exige que ses entrées soient d'un même type, et le Data Type Conversion Inherited convertit sa première entrée dans le type de la seconde ; les sous-systèmes appelés par un Function-Call Generator ; les sous-systèmes itérés — For Iterator, While Iterator —, qui calculent plusieurs fois par pas ; le sous-système For Each, qui calcule une fois par tranche de ses entrées découpées — dimension, largeur — chaque tranche avec ses propres états, et concatène ses sorties ; les Simulink Function — fonctions faites de blocs, leurs arguments d'entrée et de sortie, « scoped » ou globales — que les Function Caller appellent par leur nom et leur prototype (y = f(u), [s, d] = sd(a, b), A.f qualifiée), chaque appel portant le corps de la fonction ; les blocs de code — Fcn, MATLAB Function avec ses variables persistantes, propres à chaque bloc — deux blocs au même code ne partagent pas leur mémoire —, Interpreted MATLAB Function, S-fonctions de niveau 1 et de niveau 2 (Level-2 MATLAB S-Function : setup, ports dynamiques, paramètres, états continus, vecteurs de travail, Outputs, Update, Derivatives, sur le bloc `Simulink.MSFcnRunTimeBlock`) — et le bloc Chart, qui fait tourner une machine Stateflow un pas par instant — états emboîtés, régions parallèles, historique, logique temporelle en réveils ou en secondes, étiquettes et actions écrites dans le langage d'action (« en: du: ex: », « evenement[condition]{action} », after(3, tick)), jonctions de connexion avec leurs chemins et leurs retours en arrière, fonctions et tables de vérité, événements d'entrée qui le réveillent par un port de déclenchement (fronts montants, descendants, les deux, appels) et événements de sortie qui appellent un sous-système ou basculent ; le pas fixe automatique (FixedStep 'auto') est, comme dans Simulink, le pas fondamental du modèle — le plus grand commun diviseur de ses périodes d'échantillonnage et de leurs décalages —, ou sans période la durée en cinquante pas (0,2 s sans fin), au plus le tiers de la période du sinus le plus rapide ; en multitâche (EnableMultiTasking), un bloc discret qui lit un bloc d'une autre cadence sans Rate Transition — ou Zero-Order Hold, du rapide au lent — est refusé en nommant les deux blocs, à travers les blocs virtuels (MultiTaskRateTransMsg, et SingleTaskRateTransMsg en monotâche), et AutoInsertRateTranBlk pose les Rate Transition qui manquent, sous-systèmes compris ; la contrainte des périodes à pas fixe (SampleTimeConstraint) : un modèle indépendant des périodes (STIndependent) refuse un bloc qui fixe la sienne et un pas donné, un modèle aux périodes imposées (Specified) n'admet que celles de SampleTimeProperty, dont le plus grand commun diviseur fait son pas automatique ; la tolérance absolue automatique suit ou non le plus grand module de chaque état (AutoScaleAbsTol), deux passages par zéro se suivent sous la tolérance en temps (ConsecutiveZCsStepRelTol), et le jacobien, la remise du solveur, la préservation de la forme et les réglages de la génération de code sont acceptés, rangés et relus d'un .slx ; une source discrète à période -1 — un compteur, un Repeating Sequence Stair par défaut — prend en arrière la période de ce qu'elle alimente, comme dans Simulink, et un bloc source à période -1 est signalé (InheritedTsInSrcMsg) ; la boîte « Paramètres de configuration » (Ctrl+E) règle le solveur, les tolérances, l'import et l'export des données — entrées, état initial, temps, états et sorties relevés sous les noms qu'on veut (SaveTime, SaveState, SaveOutput et leurs noms), décimation, derniers instants seuls (LimitDataPoints, MaxDataPoints), et à pas variable l'affinage entre deux pas sur l'état interpolé (Refine) ou des instants de sortie que le solveur atteint, ajoutés à ses pas ou seuls relevés (OutputOption, OutputTimes), que `simset` porte aussi (Refine, OutputPoints, Decimation, MaxDataPoints) — et les diagnostics : boucle algébrique, entrée ou sortie non reliée, pas minimal qui ne tient pas la tolérance (MinStepSizeMsg, MaxConsecutiveMinStep — MinStep borne aussi le pas proposé), passages par zéro de suite (MaxConsecutiveZCs, MaxConsecutiveZCsMsg : l'arrêt, ou l'avertissement et le seuil suivant franchi sans le localiser — ou l'algorithme adaptatif, ZeroCrossAlgorithm 'Adaptive', qui cesse de localiser un bloc qui bascule sans cesse et ignore la bande ZcThreshold), sortie de bloc Inf ou NaN (SignalInfNanChecking, qui nomme le bloc d'où l'infini part), signal hors de la plage [OutMin, OutMax] de son bloc (SignalRangeChecking — OutMin et OutMax bornent la sortie des blocs de calcul et l'entrée d'un Outport, élément par élément, et la valeur d'un Constant doit s'y tenir dès la compilation), entier ou virgule fixe qui déborde de son type, replié ou saturé (IntegerOverflowMsg, IntegerSaturationMsg), produit matriciel qui inverse une matrice singulière (CheckMatrixSingularityMsg), paramètre rangé dans un type entier ou à virgule fixe — la valeur d'un Constant, le gain d'un Gain dont ParamDataTypeStr est dit, arrondis au plus proche — qui se rétrécit, déborde et sature, s'annule ou perd en précision (ParameterDowncastMsg, ParameterOverflowMsg, ParameterUnderflowMsg, ParameterPrecisionLossMsg), chacun à none, warning — une fois par bloc et par simulation — ou error ; les blocs courants de la bibliothèque — Chirp, Signal Generator, Band-Limited White Noise, compteurs, Repeating Sequence Stair, Saturation et Dead Zone Dynamic, Wrap To Zero, Interval Test, Manual Switch, mémoires partagées (Data Store Memory, Read, Write — lecture avant écriture, écriture après lecture, double écriture dans un pas signalées comme dans Simulink : ReadBeforeWriteMsg, WriteAfterReadMsg, WriteAfterWriteMsg), Rate Transition, IC, Width, intégrateur du second ordre, Discrete Derivative, Difference, Tapped Delay, Discrete Zero-Pole, XY Graph, To File et From File, qui relit ce que To File écrit, Assignment, Combinatorial Logic, Signal Specification ; Divide, Subtract, Sum of Elements, Product of Elements, Signed Sqrt, Reciprocal Sqrt, Index Vector et Integrator Limited réglés comme dans la bibliothèque ; les détections de front (Detect Rise Positive, Rise Nonnegative, Fall Negative, Fall Nonpositive), Interval Test Dynamic, les opérations bit à bit sur les entiers (Bitwise Operator, Bit Set, Bit Clear, Shift Arithmetic), Sine Wave Function, Permute Dimensions, Squeeze, Increment Real World, Decrement Real World, Increment Stored Integer et Decrement Stored Integer — un entier ou une virgule fixe qui débordent se repliant —, Decrement To Zero et Decrement Time To Zero, Descriptor State-Space — E dx/dt = A x + B u, E singulière ramenée, à l'indice 1, à ses équations différentielles —, Transfer Fcn Direct Form II, Data Type Scaling Strip, Function-Call Split, qui partage l'appel d'un générateur entre plusieurs sous-systèmes appelés, Check Discrete Gradient et Check Input Resolution, la bibliothèque Matrix Operations — Transpose, Hermitian Transpose, Create Diagonal Matrix, Extract Diagonal, Matrix Square, Cross Product, Identity Matrix, Expand Scalar, IsHermitian, IsSymmetric, IsTriangular, Permute Matrix (indices comptés de 1 ou de 0, ramenés dans leurs bornes, avec ou sans avertissement, ou refusés), Submatrix (lignes et colonnes choisies par indice, par écart à la dernière ou au milieu) —, Lookup Table Dynamic, Prelookup et Interpolation Using Prelookup, Sine, Cosine, Discrete FIR Filter, les transmittances discrètes Transfer Fcn First Order, Lead or Lag et Real Zero, Environment Controller, Rate Limiter Dynamic, Weighted Sample Time Math, MinMax Running Resettable, Variable Transport Delay et Variable Time Delay — qui coupent une boucle comme le retard pur, et dont le tampon, comme le sien, grandit au besoin ou, figé (FixedBuffer), extrapole ce qu'il a perdu —, First-Order Hold, Repeating Sequence Interpolated, From Spreadsheet (tableurs en texte), Signal Editor (un scénario, Dataset d'un fichier MAT, une sortie par signal), Bus to Vector, Bus Assignment (éléments désignés par leur chemin, bus emboîtés compris), le Selector de Simulink en entier — une option d'indices par dimension, tout, indices ou plage donnés ou lus sur un port, comptés de 1 ou de 0 — ; les signaux complexes — une constante, un gain, une donnée de l'espace de travail, un scénario, une MATLAB Function complexes rendent un signal complexe, que les calculs transmettent (racine, logarithme, arcs trigonométriques d'un complexe sont complexes, Dot Product conjugue, Math Function conj, hermitian, magnitude^2, Trigonometric Function cos + jsin), Complex to Real-Imag, Real-Imag to Complex, Complex to Magnitude-Angle et Magnitude-Angle to Complex passent d'une forme à l'autre, et un bloc qui ne calcule qu'en réel refuse un complexe en se nommant ; les réseaux électriques de Simscape — Resistor, Capacitor, Inductor, Electrical Reference, Solver Configuration, sources de tension et de courant constantes, sinusoïdales ou commandées, capteurs de tension et de courant, convertisseurs Simulink-PS et PS-Simulink, unités (kOhm, uF, mH...) —, reliés par leurs ports physiques (`add_line(m, 'R/RConn1', 'C/LConn1')`) et mis en équations par l'analyse nodale modifiée : chaque réseau devient une représentation d'état que tous les solveurs intègrent et que `linmod` linéarise, et l'éditeur du bureau les relie à la souris ; la mécanique en translation et en rotation — Mass, Translational Spring, Translational Damper, Inertia, Rotational Spring, Rotational Damper, leurs références, sources de force, de couple et de vitesse, capteurs de mouvement (vitesse et position) et d'effort — et le Rotational Electromechanical Converter, de quoi bâtir un moteur à courant continu ; la thermique — Thermal Mass, Conductive et Convective Heat Transfer, Thermal Reference, sources de température et de flux de chaleur, capteurs, températures en kelvins, degC ou degF — ; l'amplificateur opérationnel idéal, le transformateur idéal, les inductances couplées, les sources de tension commandées par une tension ou par un courant, le moteur linéaire, les inerteurs, le réducteur (Gear Box), la roue et l'essieu, les extrémités libres ; les éléments à état solidaires — deux inerties sur un même arbre, deux masses thermiques sur un même nœud, un ressort au bout libre, un enroulement ouvert —, dont le réseau se réduit aux états qu'il laisse libres, et dont les états initiaux contradictoires se concilient en conservant le moment cinétique ou l'énergie ; les unités des convertisseurs (mA, rpm, degC en conversion affine) et le filtrage de la commande du Simulink-PS Converter, qui donne ses dérivées à une source qui impose un état (une source de vitesse sur une masse) ; les blocs de signaux physiques — PS Gain, PS Add, PS Subtract, PS Product, PS Divide, PS Max, PS Min, PS Abs, PS Sign, les arrondis, PS Math Function, PS Constant, PS Integrator (remise, condition initiale externe, bornes), PS Saturation, PS Dead Zone, PS Switch, PS Constant Delay, PS Lookup Table (1D) et (2D) — linéaires ou lisses (Akima modifié) —, PS Terminator —, leurs paramètres dans leurs unités ; les ports de domaines différents refusant de se relier, et un signal physique ne se reliant qu'à des ports de signal physique — un signal de Simulink y entre par un Simulink-PS Converter et en sort par un PS-Simulink Converter, jusqu'à travers les ports d'un sous-système, et le refus nomme les deux blocs ; l'Algebraic Constraint, dont la boucle algébrique se résout par Newton, qui donne aux schémas leurs équations algébriques ; le PID de Simulink en entier — PID, PI, PD, P ou I, forme parallèle ou idéale, continu ou discret (Forward Euler, Backward Euler, trapèzes, pour l'intégrale comme pour le filtre), dérivée filtrée ou non, sortie bornée protégée de l'emballement par recalcul ou par blocage, remise et conditions initiales par des entrées —, et à deux degrés de liberté (PID Controller (2DOF)) : la consigne pondérée par b dans la partie proportionnelle et par c dans la dérivée ; les blocs de vérification — Check Static Range, Lower Bound, Upper Bound et Gap, et leurs pendants dynamiques dont les bornes sont des signaux —, qui arrêtent la simulation ou avertissent en nommant le bloc et l'instant ; une MATLAB Function reçoit ses entrées dans leur type ; les filtres discrets (Discrete Transfer Fcn, Discrete Filter) sur un vecteur ou une matrice, chaque élément une voie ; l'intégrateur de Simulink en entier — remise externe sur front ou sur niveau, condition initiale externe, ports de saturation et d'état, état enroulé (WrapState) —, le Second-Order Integrator de même — x et dx/dt bornés, x à sa borne y tenant et dx/dt s'y annulant jusqu'à ce que l'entrée l'en écarte, x enroulé, conditions initiales lues sur des entrées, remise, dx/dt réinitialisé quand x atteint sa borne, de quoi faire rebondir une balle —, l'intégrateur discret de même — bornes, ports de saturation et d'état, remise, condition initiale externe, intégration ou accumulation —, le Delay dont la longueur vient d'une entrée, qui s'active, se remet et lit x0 (Resettable Delay, Enabled Delay, Variable Integer Delay), de quoi bâtir la balle qui rebondit ; les masques des sous-systèmes, les bibliothèques et leurs liens ; les variantes — sous-systèmes à variantes dont seule la variante active calcule, choisie par une condition (`VariantControl`, `Simulink.Variant`, `(default)`) ou par étiquette, ports raccordés par leur nom, Variant Source et Variant Sink —, que `parsim` balaie ; les bus par nom (Bus Creator, Bus Selector), les ports d'élément de bus des sous-systèmes (In Bus Element, Out Bus Element : un port par nom, chaque bloc lisant ou écrivant un élément, chemin pointé d'un bus emboîté compris à l'entrée) et leurs types — `Simulink.Bus` et `Simulink.BusElement`, que Bus Creator, entrées, sorties et ports de sous-système prennent par 'Bus: Nom', bus emboîtés compris, avec `Simulink.Bus.createMATLABStruct` et `createObject` —, chaque élément gardant son type — celui de son signal, ou celui que déclare son `Simulink.BusElement` (entier, booléen, virgule fixe, énuméré), que Bus Creator et Bus Assignment doivent respecter, un signal nommé devant porter le nom de son élément (BusObjectLabelMismatch) —, et un bus traversant retards, mémoires, bloqueurs et aiguillages ; les types de données propagés de bloc en bloc comme dans Simulink — double, single, entiers de 8 à 32 bits, booléens, et types à virgule fixe (`fixdt(1,16,8)`, `sfix16_En8`, ou le nom d'un `Simulink.NumericType` ou d'un `Simulink.AliasType`, qui vaut son type de base, alias d'alias compris) : une constante a le type de sa valeur ou de son OutDataTypeStr, un comparateur rend un booléen, un calcul hérite du type de ses entrées et y ramène son résultat, arrondi selon RndMeth, replié ou saturé selon SaturateOnIntegerOverflow, jusqu'aux variables de To Workspace, qui rendent des `fi` ; le Data Type Override (DataTypeOverride : Double, Single ou ScaledDouble, sur tous les types numériques, les flottants ou les entiers et virgules fixes — DataTypeOverrideAppliesTo) simule un modèle entier ou à virgule fixe en double ou en simple, sans ses débordements, les booléens et les énumérations restant ce qu'ils sont ; une somme, un produit, un gain à virgule fixe dont le type n'est pas dit prennent le type qui ne perd rien (règle interne, au plus 32 bits), le paramètre du gain rangé dans son propre type ; un bloc continu refuse un entier ou une virgule fixe en le nommant ; Trigonometric Function, Polynomial et Magnitude-Angle to Complex calculent en virgule flottante — double ou single, qu'ils gardent — et refusent le reste, Math Function et Sqrt gardent la simple précision, et un booléen devient un double dans Difference, Rate Limiter et Backlash ; les types énumérés — `Enum: Couleur`, une énumération dérivée de `Simulink.IntEnumType` ou d'un entier — : Enumerated Constant et Constant rendent un membre, qui se retarde (sa condition initiale est un membre, dont le retard prend le type dans une boucle), s'aiguille (Switch, Merge, Switch Case aux cas membres, Multiport Switch commandé par des membres), se compare (Relational Operator, Compare To Constant), se convertit en entier et retour (Data Type Conversion), entre dans une MATLAB Function ou un diagramme Stateflow et en sort, et se journalise en membres ; le membre par défaut — celui de getDefaultValue — sert de sortie initiale ; un calcul sur un membre, un mélange de deux énumérations, une valeur qui n'est celle d'aucun membre sont refusés en nommant le bloc ; le Multiport Switch désigne aussi ses ports par des indices donnés (Specify indices, `{1, [2 3]}`), avec un port pour le cas par défaut — le dernier ou un port de plus — et le diagnostic qu'on veut (erreur, avertissement, rien) ; la conversion de type (entiers, simple, booléen, virgule fixe, arrondi, saturation, valeur réelle ou entier stocké) ; ce que la compilation sait d'un bloc (`get_param` de CompiledSampleTime, CompiledPortWidths, CompiledPortDimensions, CompiledPortDataTypes, CompiledPortComplexSignals), les périodes d'un modèle (`Simulink.BlockDiagram.getSampleTimes`, des `Simulink.SampleTime` D1, D2..., Cont, FiM, Inf), ObjectParameters ; `linmod`, `dlinmod` — qui linéarise aussi les états discrets à sa période, la partie continue échantillonnée par bloqueur d'ordre zéro — et `trim` ; `save_system` écrit un `.m` qui rebâtit le modèle, un `.slx`, ou un programme qui *fait ce qu'il fait* ; `load_system` lit les `.slx` et `.mdl` — un DocBlock, un Model Info, notes qui ne calculent rien, y compris —, et les blocs de bibliothèque s'y écrivent en Reference, comme Simulink les range ; le journal prend la forme que dit SaveFormat — matrice, structure, ou `Simulink.SimulationData.Dataset` de `timeseries` —, To Workspace écrit des `timeseries`, un Scope journalise ses entrées (DataLogging : ScopeData, en Dataset, structure ou matrice, décimé ou limité aux derniers instants, noms anciens SaveToWorkspace, SaveName, DataFormat compris), From Workspace et les entrées externes en lisent ; les entrées externes (`sim(m, t, opt, [t, u])`, `LoadExternalInput`, `ExternalInput`) ; l'état initial et l'état final (`LoadInitialState`, `InitialState`, `SaveFinalState`), de quoi reprendre une simulation là où elle s'est arrêtée — avec `SaveOperatingPoint`, l'état de fonctionnement complet, un `Simulink.op.ModelOperatingPoint` : états continus et discrets, sorties tenues, tampons des retards, générateurs aléatoires, diagrammes Stateflow et sous-systèmes itérés, mémoire persistante des blocs MATLAB Function, d'où la simulation reprend à son instant, exactement à pas fixe, le solveur repartant de son premier pas à pas variable, et qui ne se charge que dans le modèle d'où il vient, au même pas ; l'espace de travail de chaque modèle (`get_param(m, 'ModelWorkspace')`, `assignin`, `evalin`, `getVariable`, `reload` de son code MATLAB), dont les variables passent avant celles de base pour les blocs, les masques et les variantes, écrit par `save_system` — en .m comme en .slx, objets `Simulink.Parameter` compris — et rempli par `setVariable(..., 'Workspace', modele)` ; les objets de données — `Simulink.Parameter`, lu par les blocs comme une variable, converti dans son DataType et borné par Min et Max, et `Simulink.Signal`, qui définit une mémoire partagée globale — ; `Simulink.SimulationInput` (variables, paramètres de blocs, réglages, entrées externes, état initial, PreSimFcn et PostSimFcn le temps d'une simulation), `sim(in)` et `parsim`, qui range l'erreur de chaque simulation dans ErrorMessage sans arrêter les autres ; les références de modèle, relues à chaque simulation, dont les blocs ne voient que l'espace de travail du modèle référencé, et ses arguments (ParameterArgumentNames) que chaque bloc Model règle (ParameterArgumentValues, InstanceParameters), et les références de sous-système — un fichier de sous-système (`new_system(nom, 'Subsystem')`, qui ne se simule pas seul) que des blocs Subsystem Reference déroulent à leur place, chaque instance avec ses états, écrit et relu dans les .slx et les .m ; les rappels du modèle (`InitFcn`, `StartFcn`, `StopFcn`, `PreLoadFcn`, `PostLoadFcn`, `PreSaveFcn`, `PostSaveFcn`, `CloseFcn`) et `SimulationCommand` ; le journal des signaux : `get_param(m, bloc, 'PortHandles')` rend les poignées des ports, `set_param` sur une poignée nomme le signal et le journalise (DataLogging, nom personnalisé, décimation, limite du nombre de points), et `sim` range les signaux journalisés dans `logsout`, un Dataset de `timeseries` — y compris ceux d'un sous-système —, les noms et la journalisation passant par les `.slx`, les `.mdl` et le `.m` de `save_system` ; dans l'éditeur, le clic droit sur un lien nomme le signal ou le journalise ; `sim` rend un `Simulink.SimulationOutput` — ses variables par leur nom ou par `get`, `who`, `SimulationMetadata` (modèle, instants, solveur, arrêt, durée, `setUserString`), `ErrorMessage` —, `parsim` un tableau de ceux-ci, et `sim` sans sortie dépose `out` ; le journal en Dataset va aussi dans un fichier MAT (LoggingToFile, LoggingFileName) ; les réglages qu'emploient les scripts — FastRestart, Description, SimulationStatus, BlockDiagramType, et ceux de la génération de code, de l'affichage et de la couverture — se lisent et se règlent ; les tables n-D jusqu'à six dimensions, une entrée par dimension — interpolation multilinéaire, Flat ou Nearest, tenue ou prolongée hors des bornes —, et les tables directes jusqu'à six dimensions ; la forme de MATLAB, où le modèle est un objet de la session : `new_system('m')`, `add_block('simulink/Sources/Step','m/echelon')`, `add_line('m','a/1','b/1')`, `set_param` et `get_param` sur un nom, un chemin `m/sousSysteme/bloc` ou une poignée — de modèle, de bloc, de port, de ligne —, `find_system` avec ses options (SearchDepth, LookUnderMasks, FollowLinks, FindAll, RegExp, CaseSensitive), `delete_block`, `delete_line`, `replace_block`, `save_system`, `close_system(nom,0)`, `sim` et `linmod` par le nom ; `get_param` y répond comme Simulink, paramètres en texte, BlockType de Simulink, Position en pixels, et les réglages que tout bloc porte lus avec leur défaut ; la session tient Dirty et FileName pour chaque modèle ; les Inport et les Outport s'y numérotent de 1 à N, comme dans Simulink — un port neuf prend le rang suivant, un rang imposé s'insère, une suppression fait reculer les suivants — ; un modèle créé dans la session part des réglages d'un modèle neuf de Simulink — VariableStepAuto, sorties en Dataset —, et un bloc pris à la bibliothèque de ses défauts — période héritée, To Workspace en timeseries —, comme le fait déjà le lecteur de `.slx` ; le réglage Commented, que `sim`, `linmod` et la compilation honorent — 'on' retire le bloc, ce qu'il alimentait lit zéro ; 'through' le fait traverser — ; les jeux de configuration — `Simulink.ConfigSet`, `getActiveConfigSet`, `getConfigSets`, `getConfigSet`, `attachConfigSet`, `attachConfigSetCopy`, `setActiveConfigSet`, `detachConfigSet` —, le jeu d'un modèle de la session lui restant lié ; `Simulink.findBlocks`, `Simulink.findBlocksOfType` et `Simulink.FindOptions` — sous les noms de MATLAB récent (SearchUnderMasks, SearchInsideLibraryLinks…) comme sous les anciens, avec MatchFilter —, `getSimulinkBlockHandle` ; `linio` et `linearize`, qui linéarisent entre des points d'analyse posés sur n'importe quel signal, sous-systèmes compris — entrée, sortie, coupure, et leurs composés : openinput, openoutput, looptransfer, sensitivity, compsensitivity —, en continu par `linmod` et en échantillonné par `dlinmod` ; les modèles se restructurent par programme — `Simulink.BlockDiagram.createSubsystem`, `expandSubsystem`, `arrangeSystem`, `deleteContents` et `copyContentsToSubsystem`, `Simulink.SubSystem.deleteContents` et `copyContentsToBlockDiagram` —, les liens rebranchés comme dans Simulink ; l'éditeur du bureau pose, câble, règle et simule, sous-systèmes masqués compris | signaux de taille variable ; autour de la forme par nom, ce que les scripts emploient encore et qui manque : `Simulink.Mask`, les annotations, `add_line` par points, `Simulink.ConfigSetRef` et les jeux de configuration dans le fichier — seul le jeu actif s'enregistre ; `linearize` autour d'un autre point que l'état initial (`operpoint`, `findop`), sa réduction aux seuls états du transfert demandé, et un modèle à plusieurs périodes ; Simscape au-delà des réseaux linéaires électriques, mécaniques et thermiques (hydraulique, rayonnement, semi-conducteurs, interrupteurs, frottements, butées, sources de courant commandées par une tension ou un courant, retard variable des signaux physiques) |
| Simscape | réseaux électriques, mécaniques et thermiques, et leurs composants non linéaires — diode, interrupteur, MOSFET canal N, transistor NPN, butées et frottements —, résolus par la méthode de Newton à chaque étape, avec les passages par zéro | les autres transistors et composants, les autres domaines physiques |
| Coder | sous-ensemble scalaire et matriciel vers C et C++ | structures, cellules, fonctions imbriquées |
| Symbolique | dérivation — trigonométriques, hyperboliques, réciproques, logarithmes de toute base —, intégration des formes usuelles, limites, séries de Taylor, jacobienne et hessienne, développement, regroupement, forme de Horner, éléments simples, isolement d'une inconnue, réécriture entre familles de fonctions, factorisation sur les rationnels, résolution exacte des polynômes et numérique du reste, sortie LaTeX | factorisation au-delà des racines rationnelles — x⁴+1 reste entier —, décomposition en éléments simples, arithmétique rationnelle exacte, expressions à plusieurs variables dans COLLECT et FACTOR |
| Calcul parallèle | `parfor`, `spmd` et `parfeval` s'exécutent vraiment sur un pool de fils ; chaque travailleur est un interpréteur neuf, sans mémoire partagée ; un `parfor` vide coûte 0,012 s depuis que les travailleurs n'indexent plus le chemin en temps quadratique (il en coûtait 0,23), et ThreadSanitizer ne trouve plus de course sur l'épreuve de l'audit | tableaux distribués sur plusieurs machines, GPU ; un état — la table des fichiers ouverts — propre à chaque travailleur, comme les processus de MATLAB |
| Grandes matrices creuses | stockage, indexation, écriture, réductions, concaténation, comparaisons et produits sans matrice pleine (100 000 × 100 000, 500 000 non-nuls : 120 ms au plus) ; PCG, BICG, CGS, MINRES et GMRES résolvent sans former la matrice ; ICHOL et ILU préconditionnent, SYMRCM, SYMAMD et COLAMD réordonnent | factorisations creuses complètes — LU et Cholesky creux avec leur permutation |
| Lecture de fichiers | `.mat` v4, v6 et v7, CSV, classeurs Excel `.xlsx`, images PNG (gris, couleur, palette, alpha, 1 à 16 bits, entrelacées ; écrites comprimées) et PGM et PPM en texte, sans bibliothèque externe ; un `.mat` v7.3 est reconnu et refusé avec la raison ; un `.mat` ou un PNG abîmés sont refusés, sans lecture hors du fichier ; `imwrite` refuse un format qu'il ne sait pas écrire ; JPEG en lecture et en écriture, figures en PNG et en JPEG | HDF5, donc `.mat` v7.3 ; TIFF et BMP |
| Équations aux dérivées partielles | `pdepe` résout le cas parabolique et elliptique en 1-D, en plan, cylindrique et sphérique, par volumes finis et méthode des lignes ; `bvp4c` les problèmes aux limites par collocation d'ordre quatre | maillage adaptatif dans `bvp4c`, qui garde celui qu'on lui donne ; `bvp5c`, `ode15i`, les EDP en deux et trois dimensions |
| Classes | `classdef` complet : propriétés, méthodes, opérateurs surchargés, `subsref`/`subsasgn`, méthodes statiques, événements, attributs d'accès (`Access`, `SetAccess`, `Constant`, `Hidden`, `Abstract`, `Sealed`), héritage simple et multiple avec appel au constructeur du parent, les paquets — un dossier `+geo` fait `geo.f` et `geo.Point`, emboîtés à toute profondeur —, et la réflexion — `methods`, `properties`, `events`, `enumeration`, `metaclass`, `superclasses` — ; les énumérations : `Jour.Mardi` est un membre, qui porte sa valeur (`classdef Jour < int32`, `Simulink.IntEnumType`) ou passe ses arguments au constructeur ; les membres forment des tableaux, se comparent entre eux et à leur nom, calculent sur leur valeur dans la classe de base, se convertissent (`char`, `string`, `int32`, `double`) et se retrouvent par valeur ou par nom (`Jour(2)`, `Jour('Mardi')`) ; un tableau agrandi se comble du membre par défaut, et `feval('Jour.Mardi')` atteint un membre comme `feval('Classe.methode')` une méthode statique ; le destructeur `delete` d'une classe `handle` est appelé quand la dernière variable qui tient l'objet disparaît, puis ceux de ses superclasses ; `switch`, `ismember`, `sort`, `unique`, `max`, `isenum` et `[m, s] = enumeration(...)` les connaissent, et ils s'affichent comme dans MATLAB | un écouteur dont le rappel capture sa source la garde en mémoire, et son destructeur n'est pas appelé : MatLibre ne défait pas les cycles de références (E69) |
| Géométrie du plan | `polyshape` porte les régions percées, les mesures, les transformations et les quatre opérations booléennes par l'algorithme de Greiner et Hormann | la simplification d'un contour qui se recoupe, et le traitement exact des contacts — deux régions qui se touchent sont séparées d'un cheveu, ce qui coûte six chiffres de précision sur ces cas-là |
| Magasins de données | `datastore`, `tabularTextDatastore`, `imageDatastore` et `arrayDatastore` se parcourent par morceaux — `read`, `hasdata`, `reset`, `readall`, `preview` — et se copient par référence, comme dans MATLAB ; `combine` les apparie du même pas et `transform` applique un prétraitement morceau par morceau, sans rien évaluer avant la lecture | la lecture réellement paresseuse : le fichier est lu une fois pour toutes puis découpé, si bien que le programme est le même mais que la mémoire n'est pas économisée — ce qui est pourtant la seule raison d'employer un magasin. les tableaux répartis reposent dessus et n'en tirent donc pas plus |
| Calcul différé | `tall` diffère vraiment : arithmétique, comparaisons, réductions, indexation logique et filtrage se décrivent sans rien exécuter, et `gather` rend exactement ce qu'aurait rendu la même chaîne sur le tableau ordinaire | l'exécution hors mémoire : le `gather` calcule en mémoire, si bien que le programme est celui de MATLAB mais que la taille des données reste bornée par la mémoire |
| Matrices symboliques | `symmatrix` garde l'algèbre au niveau de la matrice — somme, produit, transposée, inverse, déterminant, trace, puissance, Kronecker — et `symmatrix2sym` descend aux coefficients par cofacteurs | les identités matricielles démontrées sans descendre aux coefficients, et les fonctions de matrice |
| Java | absent, et déclaré tel : `usejava` rend faux, `isjava` aussi, `javaclasspath` est vide, et les constructeurs échouent avec « MATLAB:Java:NoJVM » | une machine virtuelle Java, qui demanderait une dépendance d'un autre ordre |
| Parquet | `parquetwrite`, `parquetread` et `parquetinfo` écrivent et lisent le format en colonnes : protocole compact Thrift pour les métadonnées, encodage PLAIN pour les données, classes restituées par le type converti, colonnes facultatives lues par leurs niveaux de définition | la compression et l'encodage en dictionnaire, refusés par leur nom ; les colonnes répétées ; les valeurs absentes dans une colonne entière, booléenne ou textuelle, faute de valeur pour les dire |
| Graphes | `graph` et `digraph` portent les parcours, les plus courts chemins, les composantes, l'arbre couvrant, le flot maximal, la centralité, et désormais l'énumération des cycles et des chemins simples, la base de cycles, la fermeture et la réduction transitives, la condensation, la renumérotation et l'isomorphisme | la réduction transitive d'un graphe à circuits, refusée parce qu'elle n'y est pas unique ; les composantes biconnexes |
| Boîtes esquissées | 30 boîtes de 2 à 9 fonctions | les compléter domaine par domaine, en gardant la règle : rien sans test |
| Performance | l'interpréteur est un parcours d'arbre, une instruction scalaire coûte 0,1 µs, un appel de fonction 1,3 µs (PR 28) ; la console démarre en 0,03 s ; avec LAPACK (OpenBLAS), `eig` d'une matrice symétrique 300×300 prend 6 ms (0,31 s sans), `svd` 20 ms, `A\b` 500×500 4 ms ; `jsondecode` est natif, et Simulink calcule en C++ ses blocs arithmétiques, les autres étant interprétés | les blocs Simulink qui restent interprétés, puis du bytecode |
| Durée des tests | quatre-vingt-un tests — les soixante-sept scripts, les vérifications C++, le bureau, la ligne de commande sous tube et sous pseudo-terminal, `matlibre --test`, les valeurs des fiches, les doublons de noms — en 7 à 8 minutes avec `ctest -j4` dans un conteneur de session (mesuré le 23 décembre) : `test_simulink` est coupé en quatre parts de quatre à neuf minutes, `test_aide` tient en quatre ; `ctest -LE lent` laisse les scripts de plus d'une minute et tient en trois minutes, et c'est la passe de chaque poussée dans l'intégration continue | la plus longue part de `test_simulink` (la section 1 à 26) borne la batterie ; la couper plus fin ne gagne plus qu'au-delà de quatre cœurs |

Aucun de ces points n'est une régression : ce sont des limites connues,
écrites dans l'aide des fonctions concernées, qui disent ce qu'elles ne
font pas plutôt que de rendre un résultat faux.

## 5. Ce qu'on ne trouvera pas ici

Une fonction qui ment. La règle tenue tout au long est qu'une fonction
qui ne sait pas faire le dit et lève une erreur — `openfig`, `uihtml`,
`ginput` en sont les exemples — plutôt que de rendre une valeur
vraisemblable. C'est ce qui permet de se fier au reste.
