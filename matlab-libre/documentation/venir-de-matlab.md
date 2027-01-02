# Venir de MATLAB

Pour qui connaît MATLAB et veut savoir, avant d'y passer une journée, ce
qui l'attend dans MatLibre : ce qui se fait de la même façon, ce qui
diffère et peut surprendre, ce qui manque, et où chercher le reste.
Chaque écart cité ici a été vérifié sur l'interpréteur ; la liste
exhaustive, domaine par domaine, est dans
[`reference-matlab/hors-fonctions.md`](reference-matlab/hors-fonctions.md).

## Les cinq premières minutes

```bash
make                                    # compile ; Qt6, s'il est là, ajoute le bureau
build/bin/matlibre-bureau               # le bureau : ruban, éditeur, commandes, figures
build/bin/matlibre                      # la fenêtre de commandes, dans le terminal
build/bin/matlibre script.m             # exécuter un script, comme « matlab -batch »
build/bin/matlibre -e "disp(pi)"        # une commande
```

Le chemin de recherche contient déjà les toolboxes ; `addpath`, `path`,
`which` et `exist` s'y emploient comme d'habitude, et `--path dossier`
ajoute un dossier dès le lancement. La console rend 0 en cas de succès,
1 sur une erreur du script, 2 sur une option fautive : elle s'emploie
dans un `Makefile` ou une intégration continue. Elle n'écrit ni invite
ni bannière quand son entrée n'est pas un terminal (`echo 'disp(1)' |
matlibre`). Au terminal, la ligne s'édite comme dans la fenêtre de
commandes de MATLAB : ↑ rappelle les commandes qui commencent par ce
qu'on a tapé, gardées d'une session à l'autre ; Tab complète variables,
fonctions, champs et fichiers ; Échap efface la ligne (les touches sont
dans [`langage.md`](langage.md)).

`help nom` répond dans la console, `doc nom` (ou F1 sur un mot de
l'éditeur) ouvre le navigateur d'aide du bureau. Les fiches sont en
français ; vos propres fonctions ont leur aide, le bloc de commentaires
sous la ligne `function`. Une faute de frappe fait proposer la commande
corrigée :

```
>> plott(1:3)
Error: Unrecognized function or variable 'plott'.

Did you mean:
    plot(1:3)
```

Le bureau pose la commande corrigée dans la saisie : Entrée l'exécute.

## Ce qui se fait comme dans MATLAB

- **Le langage** : matrices rangées par colonnes, priorités des
  opérateurs, expansion implicite, indexation (`end`, logique, linéaire,
  chaînes `s.a(2).b{3}`), cellules, structures, chaînes `"..."` et
  `'...'`, fonctions locales et imbriquées, anonymes qui capturent leur
  espace de travail, `try`/`catch` et `MException`, arguments
  `nom=valeur` (R2021a), blocs `arguments` (tailles, classes,
  validateurs, valeurs par défaut), `import`, dossiers `private/`,
  `classdef` — héritage simple et multiple, classes `handle`, méthodes
  statiques, énumérations, paquets `+dossier`, attributs d'accès,
  `Hidden`, `Constant`, `Abstract`, `Sealed` —, `parfor`, `spmd` et `parfeval`.
- **L'affichage** : MatLibre démarre en `format short` (`pi` →
  `3.1416`), qui suit celui de MATLAB — dix colonnes par nombre, facteur
  commun `1.0e+03 *`, entiers mêlés de `NaN` sans décimales, complexes
  `1.0000 + 2.0000i` — comme `num2str` d'un tableau ; `format long`, `format compact` et `format` seul font ce
  qu'ils font dans MATLAB. Cellules, structures, tableaux d'entiers et
  logiques s'affichent sous leurs en-têtes (« 2×2 cell array »,
  « struct with fields: »).
- **Les erreurs** : les messages et les identifiants des fonctions de
  MATLAB et des toolboxes sont ceux de MATLAB, en anglais
  (`MATLAB:UndefinedFunction`, `Control:analysis:RequiresSISO`) ; un
  `catch` qui teste `e.identifier` se porte tel quel. La pile montre le
  fichier, la ligne et le code de chaque appel traversé.
- **Le hasard** : `rng(0); rand` rend 0.8147 et `randn` 0.5377, comme
  MATLAB (Mersenne Twister, ziggurat) : les exemples à graine se
  reproduisent.
- **Les fichiers** : `.mat` v4, v6 et v7 en lecture et en écriture
  (compressés ou non), CSV, JSON, XML, Parquet, classeurs Excel
  `.xlsx` (`readtable`, `writetable`, `readcell`…) ;
  `load_system` lit les modèles `.slx` et `.mdl`, `save_system` écrit un
  `.slx`.
- **Simulink par son nom** : `new_system('m')`, `add_block`, `add_line`,
  `set_param`, `get_param`, `find_system`, `sim('m')` — la forme des
  scripts MATLAB — avec les réglages d'un modèle neuf de Simulink
  (solveur automatique à pas variable, sorties en `Dataset`), et `sim`
  qui rend un `Simulink.SimulationOutput`.
- **Les rappels et la fiche d'un modèle Simulink** : `InitFcn`, `StartFcn`,
  `OpenFcn`, `DeleteFcn`… des blocs comme du modèle, `gcb`, `gcbh` et `gcs` ;
  `Created`, `ModelVersion` et les autres ; le journal des mémoires partagées
  (`dsmout`) ; Initialize et Terminate Function, State Reader et State Writer.

- **Stateflow par son API** : `sfnew`, `sfroot`, `sfsave`, et les objets
  `Stateflow.State`, `Transition`, `Junction`, `Data`, `Event` ;
  `add_block('sflib/Chart', …)` pose un diagramme vide. Ce qui se construit
  sans se simuler encore est à E81 d'`ecarts-clone.md`.
- **Les grandes matrices creuses** : 100 000 × 100 000 s'indexe, s'écrit, se
  somme et se multiplie sans matrice pleine.

## Ce qui diffère, et peut surprendre

| vous écrivez | MATLAB | MatLibre | ce qu'il faut savoir |
|---|---|---|---|
| `m = new_system('m')` | une poignée (un nombre) | une **structure** : le modèle comme valeur | Forme propre à MatLibre : chaque `add_block(m, ...)` rend un nouveau modèle, qu'on reprend (`m = add_block(m, ...)`). Elle part des mêmes réglages que la forme par nom ; dans `sim(m, T)`, `yout` est un tableau. Pour du code qui doit tourner dans MATLAB, écrire `new_system('m')` sans reprendre la sortie. |
| `colormap(parula)` | la palette par défaut | erreur : `parula` n'existe pas | La palette par défaut est **viridis** : les valeurs de parula appartiennent à MathWorks. Les figures n'ont donc pas les couleurs de MATLAB ; les séries de tracés, elles, les ont (bleu `#0072BD`, orange…). |
| `get(h, 'Color')` | `[0 0.4470 0.7410]` | `[0 0.4471 0.7412]` | La lecture rend le triplet, comme MATLAB, à 1/255 près (une couleur est rangée sur 8 bits) ; `'none'`, `'flat'`… restent du texte, et `findobj('Color','r')` trouve une courbe posée en `[1 0 0]`. |
| `intmax('int64')` | `9223372036854775807` | `9223372036854775807` | `int64` et `uint64` sont exacts sur leurs 64 bits — l'affichage, `int64(2)^62 + 1`, les comparaisons, l'indexation, la concaténation, `sum(…, 'native')`, `prod`, `max`, `min`, `abs`, `sprintf('%d')`, `num2str` et les `.mat` —, `cumsum`, `sort`, `unique`, les ensembles, `idivide`, les opérations sur les bits, `typecast` et les deux-points, les arrondis, `find`, `diag`, `repmat`, `median`, `mode`, `dec2bin`, les littéraux `0x…s64` ; quelques fonctions calculent encore en double au-delà de 2^53 (liste dans `hors-fonctions.md`). (Sans `'native'`, `sum` d'entiers rend un double, comme MATLAB.) |
| `zeros(2)(1)`, `zeros(2.7)` | refusés | `0`, puis une matrice 2×2 | MatLibre est plus tolérant ; un code qui marche ici peut être refusé par MATLAB. |
| `imwrite(I, 'a.tif')` | PNG, JPEG, TIFF, BMP… | refusé | Les images se lisent et s'écrivent en **PNG** (gris, couleur, palette, transparence, 1 à 16 bits), en **JPEG** et en PGM ou PPM texte, sans bibliothèque externe ; TIFF et BMP pas encore. |
| `print('-dpng', ...)`, `savefig` | PNG, PDF, `.fig` | **PNG**, **JPEG** et **SVG** | Une figure s'écrit en PNG (`print -dpng`, `saveas(f,'a.png')`, `exportgraphics`, à 150 points par pouce ou à `-rN`) ou en JPEG, tramés sans bibliothèque, ou en SVG ; PDF, EPS et TIFF sont refusés, `savefig` écrit du SVG et `openfig` refuse le format de MathWorks. |
| `webread('…/donnees.csv')` | une table | une matrice | Lire le texte, puis `readtable` sur un fichier, si l'on veut une table. |
| `histogram(x)` | ses bords « ronds » | des bords ronds aussi, parfois d'autres | MathWorks ne publie pas sa règle d'arrondi : les exemples imprimés de ses pages donnent les mêmes bords, d'autres données peuvent différer ; donner `BinEdges` pour comparer. |
| `fclose('all')` dans un `parfor` | ses fichiers seuls | ceux de tous les travailleurs | Les travailleurs sont des fils d'un même processus, non des processus : la table des fichiers ouverts est commune. |
| `f = @sin; save('a.mat', 'f')` | la poignée est rangée | la variable n'est pas écrite, avec un avertissement | MatLibre ne sait pas écrire une poignée de fonction dans un `.mat` (MATLAB la range dans une partie du fichier dont le format n'est pas public). Les chaînes `"..."` reviennent en cellules de caractères ; un objet qu'a écrit MATLAB (MCOS) revient en structure témoin, avec un avertissement ; un `.mat` v7.3 (HDF5) ne se lit pas. |
| `fft(single(x))`, `std`, `interp1`, `polyfit` | un `single` | un double | L'algèbre (`inv`, `eig`, `svd`, `A\b`…) garde la simple précision ; ces fonctions-ci, pas encore. |
| `save('a.mat', '-v7.3')` | un fichier HDF5 | un `.mat` de niveau 5 | MATLAB le relit, mais ce n'est pas le format demandé. |
| Ctrl-C pendant un `svd` de grande taille | interrompt | attend la fin | Ctrl-C coupe entre deux instructions, pas au milieu d'une fonction native longue. |

Et deux différences de fond :

- **La vitesse.** MatLibre interprète l'arbre syntaxique, sans
  compilation à la volée : une instruction scalaire coûte environ un
  dixième de microseconde, un appel de fonction un peu plus d'une
  microseconde, une boucle est donc plus lente que dans MATLAB. Le
  calcul vectoriel tourne à la vitesse du C++. Vectoriser, la règle de
  MATLAB, est ici plus impérieuse encore. L'algèbre linéaire dense passe
  par LAPACK quand la construction l'a trouvé (`installation.md`) :
  `eig` d'une matrice 300×300 prend alors quelques millisecondes, comme
  dans MATLAB ; sans lui, un tiers de seconde.
- **La langue.** L'aide, l'interface du bureau et les messages propres à
  MatLibre (identifiants `MatLibre:...`) sont en français ; les erreurs
  et avertissements des fonctions de MATLAB, en anglais, comme dans
  MATLAB.

## Ce qui manque

- **Construire une interface** : `uicontrol`, `uipanel`,
  `uibuttongroup`, `uiwait` et les boîtes standard (`msgbox`,
  `questdlg`, `inputdlg`, `uigetfile`…) sont là, comme `uifigure` et une
  trentaine de composants (`uibutton`, `uislider`, `uigridlayout`,
  `uitabgroup`, `uiaxes`, `uitree`, `uidatepicker`, `uiknob`, `uimenu`,
  `uitable`, ses styles et le tri de ses colonnes, `uiimage`,
  `uihyperlink`, `uitoolbar`, `uicolorpicker`, `uiprogressdlg`…).
  Manquent `uihtml`, App Designer et GUIDE.
- **Interagir avec une figure** : le zoom, le déplacement, la rotation
  3D, les bulles de données (`datatip`, `datacursormode`) et `ginput`
  marchent dans les fenêtres du bureau ; sans écran, `ginput` lève une
  erreur. L'éclairage (`light`, `lighting`, `material`, `camlight`) et
  `shading interp` sont là ; deux faces qui se traversent ne sont pas
  découpées.
- **Les scripts vivants** (`.mlx`) et les figures `.fig`.
- **Les interfaces externes** : MEX, Java (`usejava('jvm')` rend faux),
  Python, C++.
- **Dans le langage** : du cadre `matlab.unittest`, les classes de test,
  les tests en fonctions, les scripts à sections, les paramètres, les
  qualifications, les contraintes (`verifyThat`), les fixations
  (`applyFixture`), les greffons, `runtests`, les résultats et les
  rapports JUnit, TAP, HTML, PDF et Word, la couverture et l'exécution
  parallèle sont là. Une `MException` ne porte pas de
  correction (`addCorrection`).
- **Dans Simulink** : l'éditeur de masque (Ctrl+M) n'a ni la disposition
  des contrôles, ni les boutons, textes et tables de la palette, ni les
  contraintes ; les tableaux de modèles linéarisés manquent aussi. Dans Simscape, les composants au-delà
  des réseaux linéaires, de la diode, de l'interrupteur, du MOSFET canal
  N, du transistor NPN, des butées et des frottements.
- **Dans les toolboxes** : cinquante-quatre modules répondent aux
  toolboxes de MathWorks, mais vingt-neuf d'entre eux n'en sont que des
  esquisses — de deux à neuf fonctions, le rouage central du domaine
  (`toolboxes.md` dit lesquelles).

## Où chercher

| question | où |
|---|---|
| cette fonction existe-t-elle ? | `exist('nom')` ou `which nom` dans la console ; [`manques.md`](manques.md), l'inventaire fonction par fonction face à la liste de MathWorks |
| que fait-elle, avec quelles options ? | `help nom`, `doc nom` ; [`reference.md`](reference.md) et `reference/` |
| en quoi diffère-t-elle de MATLAB ? | sa fiche d'aide le dit ; [`reference-matlab/hors-fonctions.md`](reference-matlab/hors-fonctions.md), domaine par domaine |
| quelle toolbox, sous quel nom ? | [`toolboxes.md`](toolboxes.md) |
| ce que l'interpréteur comprend | [`langage.md`](langage.md) |
| ce qui manque, en grand | [`couverture.md`](couverture.md) |
| ce qui est vérifié, et comment | [`etat.md`](etat.md) |

Les exemples d'école, un par boîte à outils, sont dans
`exemples/toolboxes/` : chacun se lance par `matlibre fichier.m` et
vérifie ce que la théorie prédit.
