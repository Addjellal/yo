# Toolbox `types`

```
% Types de données — durées, dates, catégories, tables.
%
% Ces classes complètent les types natifs du langage. Elles s'appuient sur
% « subsref » et « subsasgn », que l'interpréteur route vers la classe,
% comme le décrit la documentation MathWorks. À l'intérieur d'une méthode,
% l'indexation reste celle du langage : c'est la règle de MATLAB.
%
% Classes
%   duration          - Durée, stockée en secondes
%   calendarDuration  - Durée de calendrier (mois, jours, temps)
%   datetime          - Date et heure, numéro de série compatible datenum
%   categorical       - Valeurs prises dans un ensemble fini
%   dictionary        - Association de clés à des valeurs, copiée par valeur
%   missing           - Valeur manquante, quel que soit le type
%   table             - Tableau à colonnes nommées et hétérogènes
%   timetable         - Table indexée par un axe de temps
%
% Durées
%   seconds, minutes, hours, days, years, milliseconds - construction et
%                       extraction ; le format d'affichage suit l'unité
%   isduration        - Test de type
%
% Durées de calendrier
%   caldays, calweeks, calmonths, calquarters, calyears - construction et
%                       extraction
%   time              - Partie horaire, sous forme de duration
%   iscalendarduration - Test de type
%
% Dates
%   NaT               - Date manquante
%   isdatetime, isnat - Tests
%   timezones         - Table des fuseaux reconnus
%   tzoffset, isdst   - Décalage du fuseau, heure d'été (méthodes)
%   year, month, day, hour, minute, second - composantes (méthodes)
%   quarter, week, weekday, isweekend, ymd, hms, timeofday - dérivées
%   dateshift, between, caldiff, isbetween - déplacements et écarts
%   datenum, datevec, datestr, posixtime, exceltime, juliandate - conversions
%
% Catégories
%   categories, iscategory, addcats, removecats, mergecats, renamecats,
%   reordercats, setcats, countcats, isundefined, isordinal - méthodes
%   iscategorical     - Test de type
%
% Dictionnaires
%   configureDictionary - Dictionnaire vide dont les types sont fixés
%   keys, values, lookup, insert, remove, isKey, numEntries, entries,
%   types, isConfigured - méthodes
%
% Tables
%   array2table, cell2table, struct2table - construction
%   table2array, table2cell, table2struct - conversion
%   readtable, writetable                 - fichiers délimités et classeurs
%   istable, height, width                - inspection
%   head, tail, sortrows, summary         - exploration
%   addvars, removevars, movevars, renamevars, convertvars - variables
%   varfun, rowfun, groupsummary          - calculs, groupés ou non
%   join, innerjoin, outerjoin            - jointures par clé
%   stack, unstack                        - passage large / haut
%   rows2vars                             - transposition
%   mergevars, splitvars                  - variables à plusieurs colonnes
%   vartype                               - sélection de variables par type
%
% Tables temporelles
%   table2timetable, timetable2table - conversions
%   retime, synchronize              - ré-échantillonnage et réunion
%   isregular, istimetable           - inspection
%   timerange, withtol               - sélection de lignes par période ou
%                       par proximité d'instant
%
% Outils internes
%   appliquerReste, assignerReste - application d'une chaîne d'indexation
%                       restante, partagée par tous les subsref/subsasgn
```

## `NaT`

```
NAT Date manquante (« Not-a-Time »).
  T = NAT construit un scalaire manquant ; NAT(N) une matrice N x N,
  NAT(M,N) une matrice M x N.

  Exemple :
     t = NaT();
     isnat(t)                    % 1 : la date manquante des datetime

  Voir aussi DATETIME, ISNAT.
```

## `appliquerReste`

```
APPLIQUERRESTE Applique une suite d'accès subsref à une valeur ordinaire.
  V = APPLIQUERRESTE(V,S) où S est la structure décrite par la
  documentation de subsref : champs « type » et « subs ». Les classes de
  ce dossier s'en servent pour traiter la fin d'une chaîne d'accès une
  fois leur propre premier accès résolu.

  Exemple :
     s = struct('type', '()', 'subs', {{2}});
     appliquerReste([10 20 30], s)      % 20

  Voir aussi ASSIGNERRESTE.
```

## `array2table`

```
ARRAY2TABLE Convertit une matrice en table, une colonne par variable.
  T = ARRAY2TABLE(A) nomme les variables A1, A2, ...
  T = ARRAY2TABLE(A,'VariableNames',NOMS) impose les noms,
  T = ARRAY2TABLE(A,'RowNames',NOMS) nomme les lignes.

  Exemple :
     t = array2table([1 2; 3 4], 'VariableNames', {'a', 'b'});
     height(t)                   % 2

  Voir aussi TABLE, CELL2TABLE, STRUCT2TABLE.
```

## `assignerReste`

```
ASSIGNERRESTE Applique une suite d'accès subsasgn à une valeur ordinaire.
  V = ASSIGNERRESTE(V,S,VALEUR) applique la suite d'indexations S à V et
  y écrit VALEUR, en s'arrêtant quand S est épuisée.

  Elle sert aux classes qui définissent SUBSASGN : après avoir traité le
  premier niveau d'indexation, il leur reste à appliquer les suivants à
  une valeur ordinaire. Écrire « t.Var(3) = 5 » demande cela : la classe
  gère le « .Var », puis délègue le « (3) ».

  Fonction interne aux boîtes à outils de types : elle n'existe pas dans
  MATLAB.

  Exemple :
     s = struct('type', '()', 'subs', {{2}});
     assignerReste([10 20 30], s, 99)   % 10 99 30

  Voir aussi SUBSASGN, APPLIQUERRESTE.
```

## `caldays`

```
CALDAYS Durée de calendrier en jours, ou nombre de jours d'une durée.
  D = CALDAYS(N) construit une durée de calendrier de N jours.
  N = CALDAYS(D) rend le nombre de jours d'une durée de calendrier.

  Une durée de calendrier n'est pas une durée exacte : ajouter un mois
  au 31 janvier donne le 28 ou le 29 février, et un jour de calendrier
  compte 23 ou 25 heures les jours de changement d'heure. C'est
  précisément pourquoi ces durées existent à côté de DAYS et HOURS.

  Exemple :
     caldays(3)                          % trois jours
     caldays(caldays(3))                    % 3
     datetime(2024,1,31) + calmonths(1) % le 29 fevrier

  Voir aussi CALMONTHS, CALYEARS, CALENDARDURATION, DAYS.
```

## `calendarDuration`

```
CALENDARDURATION Durée exprimée en unités de calendrier.
  CD = CALENDARDURATION(Y,M,D) construit une durée de Y années, M mois et
  D jours. CALENDARDURATION(Y,M,D,H,MI,S) ajoute une partie horaire.

  Une durée de calendrier n'est pas une durée fixe : un mois vaut 28, 29,
  30 ou 31 jours selon la date à laquelle on l'ajoute. Les composantes
  sont donc rangées séparément : mois, jours, et temps en secondes.

  Exemple :
     cd = calmonths(3) + caldays(2)   % 3mo 2d
     calmonths(cd)                    % 3

  Voir aussi CALYEARS, CALQUARTERS, CALMONTHS, CALWEEKS, CALDAYS, TIME.
```

## `calmonths`

```
CALMONTHS Durée de calendrier en calmonths, ou nombre de calmonths d'une durée.
  CD = CALMONTHS(N) construit une durée de calendrier.
  N = CALMONTHS(CD) rend le nombre entier correspondant.

  Exemple :
     d = calmonths(3);
     datetime(2024, 1, 31) + calmonths(1)     % le 29 fevrier : les mois n'ont pas la meme longueur

  Voir aussi CALYEARS, CALQUARTERS, CALDAYS, DATETIME.
```

## `calquarters`

```
CALQUARTERS Durée de calendrier en calquarters, ou nombre de calquarters d'une durée.
  CD = CALQUARTERS(N) construit une durée de calendrier.
  N = CALQUARTERS(CD) rend le nombre entier correspondant.

  Exemple :
     calquarters(1) == calmonths(3)     % 1 : un trimestre fait trois mois

  Voir aussi CALMONTHS, CALYEARS, DATETIME.
```

## `calweeks`

```
CALWEEKS Durée de calendrier en semaines, ou nombre de semaines d'une durée.
  D = CALWEEKS(N) construit une durée de calendrier de N semaines.
  N = CALWEEKS(D) rend le nombre de semaines d'une durée de calendrier.

  Une durée de calendrier n'est pas une durée exacte : ajouter un mois
  au 31 janvier donne le 28 ou le 29 février, et un jour de calendrier
  compte 23 ou 25 heures les jours de changement d'heure. C'est
  précisément pourquoi ces durées existent à côté de DAYS et HOURS.

  Exemple :
     calweeks(3)                          % trois semaines
     calweeks(calweeks(3))                    % 3
     datetime(2024,1,31) + calmonths(1) % le 29 fevrier

  Voir aussi CALMONTHS, CALYEARS, CALENDARDURATION, DAYS.
```

## `calyears`

```
CALYEARS Durée de calendrier en calyears, ou nombre de calyears d'une durée.
  CD = CALYEARS(N) construit une durée de calendrier.
  N = CALYEARS(CD) rend le nombre entier correspondant.

  Exemple :
     datetime(2024, 2, 29) + calyears(1)      % le 28 fevrier 2025 : l'annee suivante n'est pas bissextile

  Voir aussi CALMONTHS, CALQUARTERS, DATETIME.
```

## `categorical`

```
CATEGORICAL Tableau de valeurs prises dans un ensemble fini de catégories.
  C = CATEGORICAL(A) transforme un tableau de textes, un tableau
  numérique ou un tableau logique en catégories, triées par ordre
  croissant. C = CATEGORICAL(A,ENSEMBLE) impose la liste des catégories,
  et C = CATEGORICAL(A,ENSEMBLE,NOMS) leur donne d'autres noms.
  CATEGORICAL(...,'Ordinal',true) rend les catégories ordonnées : les
  comparaisons < <= > >= deviennent alors licites.

  Les valeurs absentes de l'ensemble sont indéfinies : leur code vaut 0 et
  elles s'affichent « <undefined> ».

  Exemple :
     c = categorical({'petit','grand','petit'})
     categories(c)        % {'grand';'petit'}
     countcats(c)         % [1 2]

  Voir aussi CATEGORIES, ISCATEGORY, ADDCATS, REMOVECATS, MERGECATS,
  RENAMECATS, REORDERCATS, SETCATS, COUNTCATS, ISUNDEFINED.
```

## `cell2table`

```
CELL2TABLE Convertit une cellule à deux dimensions en table.
  Chaque colonne devient une variable : numérique si toutes ses cases le
  sont, cellule de textes sinon.

  Exemple :
     t = cell2table({1, 'a'; 2, 'b'}, 'VariableNames', {'n', 'lettre'});
     height(t)                   % 2

  Voir aussi TABLE, ARRAY2TABLE, STRUCT2TABLE.
```

## `configureDictionary`

```
CONFIGUREDICTIONARY Dictionnaire sans entrée, dont les types sont fixés.
  D = CONFIGUREDICTIONARY(TYPECLE,TYPEVALEUR) crée un dictionnaire vide
  dont les clés et les valeurs seront des classes nommées. 'char' vaut
  'string', comme pour DICTIONARY.

  Exemple :
     d = configureDictionary("string", "double");
     isConfigured(d)                 % 1
     d("a") = 1;
     numEntries(d)                   % 1

  Voir aussi DICTIONARY, TYPES, ISCONFIGURED.
```

## `datetime`

```
DATETIME Point dans le temps, avec date et heure.
  T = DATETIME(Y,M,D) construit une date à minuit.
  T = DATETIME(Y,M,D,H,MI,S) précise l'heure ; S peut être fractionnaire.
  T = DATETIME(V) accepte un vecteur de date [Y M D H MI S] par ligne.
  T = DATETIME(TEXTE) lit '2024-05-17 14:30:00', '17-May-2024',
  '05/17/2024', '17.05.2024' ou 'May 17, 2024', avec ou sans heure. Une
  date qui n'existe pas est refusée ; un texte vide donne NaT.
  T = DATETIME(TEXTE,'InputFormat',FORMAT) lit le texte selon FORMAT.
  Dans un tableau, un texte qui ne le suit pas donne NaT.
  T = DATETIME(TEXTE,'InputFormat',FORMAT,'TimeZone',FUSEAU) ramène à
  FUSEAU les heures dont le texte porte un décalage (Z, X ou x).
  T = DATETIME('now'), 'today', 'yesterday', 'tomorrow'.
  T = DATETIME(X,'ConvertFrom',SOURCE) avec SOURCE parmi 'datenum',
  'posixtime', 'excel', 'juliandate'.

  L'état interne est un numéro de série compatible DATENUM : 1 correspond
  au 1er janvier de l'an 0. Les composantes s'obtiennent par YEAR, MONTH,
  DAY, HOUR, MINUTE, SECOND, ou par les propriétés du même nom.

  Exemple :
     t = datetime(2024, 2, 29, 13, 30, 0)
     t + caldays(1)
     t2 = datetime(2024, 3, 1);  t2 - t     % durée
     datetime('17.05.2024 à 14h30', 'InputFormat', 'dd.MM.uuuu ''à'' HH''h''mm')

  Voir aussi DURATION, CALENDARDURATION, NAT, DATESHIFT, CALDIFF.
```

## `days`

```
DAYS Durée en jours, ou jours d'une durée.
  D = DAYS(X) construit une durée dont le format d'affichage est 'd'.
  X = DAYS(D) rend le nombre de jours d'une durée.

  Une durée calendaire n'a de longueur en jours que si elle ne porte
  pas de mois : un mois vaut vingt-huit à trente et un jours selon
  lequel, et DAYS refuse plutôt que de choisir.

  Exemple :
     days(1.5)                   % une duree d'un jour et demi
     hours(days(1))              % 24
     days(caldays(3))            % 3

  Voir aussi HOURS, MINUTES, SECONDS, YEARS, DURATION.
```

## `dictionary`

```
DICTIONARY Association de clés à des valeurs.
  D = DICTIONARY(CLES,VALEURS) construit un dictionnaire à partir de
  deux tableaux de mêmes dimensions ; une valeur seule vaut pour toutes
  les clés. D = DICTIONARY(CLE1,VALEUR1,...,CLEN,VALEURN) les donne deux
  par deux. D = DICTIONARY en construit un sans types ni entrées.

  D(CLE) lit la valeur, D(CLE) = VALEUR l'écrit, en ajoutant l'entrée si
  elle n'existe pas, et D(CLE) = [] la retire. Un tableau de clés rend un
  tableau de valeurs de mêmes dimensions.

  Les clés ont toutes un même type, les valeurs aussi : ceux des
  premières entrées. Ce qu'on ajoute ensuite s'y convertit. Un vecteur de
  caractères devient une chaîne. Des valeurs de types ou de tailles
  divers se rangent dans des cellules : D{CLE} en rend alors le contenu.

  Ce qu'on lui fait : KEYS, VALUES, TYPES, LOOKUP, INSERT, REMOVE,
  ISKEY, NUMENTRIES, ENTRIES, ISCONFIGURED.

  Le dictionnaire a remplacé CONTAINERS.MAP en R2022b. Les différences
  qui comptent : il se copie par valeur — modifier une copie ne touche
  pas l'original, là où CONTAINERS.MAP est une poignée —, et ses entrées
  restent dans l'ordre où elles ont été ajoutées.

  Exemple :
     d = dictionary(["a", "b"], [1 2]);
     d("a")                          % 1
     d("c") = 3;
     numEntries(d)                   % 3
     d(["c" "a"])                    % 3  1
     isKey(d, "b")                   % 1
     keys(d)'                        % "a"  "b"  "c"

  Voir aussi CONFIGUREDICTIONARY, CONTAINERS.MAP, KEYS, VALUES, ISKEY,
  STRUCT.
```

## `duration`

```
DURATION Durée, longueur de temps sans origine.
  D = DURATION(H,M,S) construit une durée à partir d'heures, minutes et
  secondes. D = DURATION(H,M,S,MS) ajoute des millisecondes.
  D = DURATION(X) où X est numérique interprète X comme des secondes.

  La propriété Format contrôle l'affichage. Les valeurs reconnues sont
  'y', 'd', 'h', 'm', 's' (un nombre suivi de l'unité) et les formats
  d'horloge 'dd:hh:mm:ss', 'hh:mm:ss', 'mm:ss', 'hh:mm', éventuellement
  suivis d'un point et de un à neuf 'S' pour les fractions de seconde.

  Exemple :
     d = hours(2) + minutes(30)   % 2.5 hr
     seconds(d)                   % 9000
     d.Format = 'hh:mm:ss';
     char(d)                      % '02:30:00'

  Voir aussi SECONDS, MINUTES, HOURS, DAYS, YEARS, CALENDARDURATION.
```

## `hours`

```
HOURS Durée en heures, ou heures d'une durée.
  D = HOURS(X) construit une durée dont le format d'affichage est 'h'.
  X = HOURS(D) rend le nombre de heures d'une durée.

  Exemple :
     hours(1) + minutes(30)      % une heure et demie
     minutes(hours(2))           % 120

  Voir aussi DAYS, MINUTES, SECONDS, DURATION.
```

## `iscalendarduration`

```
ISCALENDARDURATION Vrai pour un tableau calendarDuration.
  R = ISCALENDARDURATION(X) rend vrai si X est de classe calendarDuration, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un calendarDuration d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     iscalendarduration(calmonths(3))    % true
     iscalendarduration(days(3))         % false : une duree exacte

  Voir aussi ISDURATION, ISDATETIME, CALENDARDURATION.
```

## `iscategorical`

```
ISCATEGORICAL Vrai pour un tableau categorical.
  R = ISCATEGORICAL(X) rend vrai si X est de classe categorical, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un categorical d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     iscategorical(categorical({'a','b'}))   % true
     iscategorical({'a','b'})                % false : une cellule

  Voir aussi ISTABLE, CATEGORICAL, ISSTRING.
```

## `isdatetime`

```
ISDATETIME Vrai pour un tableau datetime.
  R = ISDATETIME(X) rend vrai si X est de classe datetime, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un datetime d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     isdatetime(datetime('now'))         % true
     isdatetime(now)                     % false : un nombre

  Voir aussi ISDURATION, ISNAT, DATETIME.
```

## `isduration`

```
ISDURATION Vrai pour un objet duration.
  R = ISDURATION(X) rend vrai si X est de classe duration, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un duration d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     isduration(hours(3))                % true
     isduration(calmonths(3))            % false : duree de calendrier

  Voir aussi ISCALENDARDURATION, ISDATETIME, DURATION.
```

## `isnat`

```
ISNAT Vrai pour les éléments manquants d'un tableau datetime.
  R = ISNAT(X) rend un tableau logique de la taille de X, vrai là où la
  date est manquante.

  NaT est à datetime ce que NaN est à double : une valeur qui se
  propage dans les calculs et qui n'est égale à rien, pas même à
  elle-même. C'est pourquoi il faut ISNAT et non une comparaison.

  Sur un tableau qui n'est pas un datetime, la fonction rend faux
  partout plutôt qu'une erreur : cela permet de l'employer sans tester
  la classe d'abord.

  Exemple :
     d = [datetime(2024,1,1), NaT];
     isnat(d)                        % [false true]
     d(~isnat(d))                    % ne garde que les dates connues

  Voir aussi ISDATETIME, NAT, ISMISSING, ISNAN.
```

## `istable`

```
ISTABLE Vrai pour une table.
  R = ISTABLE(X) rend vrai si X est de classe table, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un table d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     istable(table([1;2], [3;4]))        % true
     istable(timetable(seconds(1:2).', [3;4]))   % false : une timetable

  Voir aussi ISTIMETABLE, TABLE, ISCATEGORICAL.
```

## `istimetable`

```
ISTIMETABLE Vrai pour une timetable.
  R = ISTIMETABLE(X) rend vrai si X est de classe timetable, faux
  sinon — y compris pour un tableau vide de cette classe.

  Le test porte sur la classe, non sur le contenu : c'est le seul moyen
  de distinguer un timetable d'un tableau numérique qui en porterait les
  valeurs. Les deux se ressemblent à l'affichage et se comportent tout
  autrement.

  Exemple :
     istimetable(timetable(seconds(1:2).', [3;4]))   % true
     istimetable(table([1;2]))                       % false

  Voir aussi ISTABLE, TIMETABLE.
```

## `milliseconds`

```
MILLISECONDS Durée en millisecondes, ou millisecondes d'une durée.
  D = MILLISECONDS(X) construit une durée affichée en secondes.
  X = MILLISECONDS(D) rend le nombre de millisecondes d'une durée.

  Exemple :
     seconds(milliseconds(1500))     % 1.5

  Voir aussi SECONDS, MINUTES, HOURS, DURATION.
```

## `minutes`

```
MINUTES Durée en minutes, ou minutes d'une durée.
  D = MINUTES(X) construit une durée dont le format d'affichage est 'm'.
  X = MINUTES(D) rend le nombre de minutes d'une durée.

  Exemple :
     seconds(minutes(2))         % 120

  Voir aussi SECONDS, HOURS, DAYS, DURATION.
```

## `missing`

```
MISSING Valeur manquante, quel que soit le type.
  M = MISSING rend une valeur manquante, montrée <missing>. Placée dans
  un tableau, par une affectation ou par des crochets, elle y prend la
  valeur manquante du type : NaN pour un double, un single ou une durée,
  NaT pour une date, <undefined> pour une catégorie, <missing> pour une
  chaîne.

  Un type qui n'a pas de valeur manquante — les entiers, les booléens,
  les caractères — la refuse.

  Une valeur manquante n'est égale à rien, pas même à une autre : c'est
  ISMISSING qui la reconnaît.

  Exemple :
     [missing 1 2]            % [NaN 1 2]
     ["a" missing "c"]        % "a"    <missing>    "c"
     x = [3 4 5]; x(2) = missing          % [3 NaN 5]
     ismissing(["a" missing ""])          % [false true false]

  Voir aussi ISMISSING, STANDARDIZEMISSING, RMMISSING, FILLMISSING, NAN, NAT.
```

## `nominal`

```
NOMINAL Tableau de catégories non ordonnées.
  C = NOMINAL(A) transforme un tableau en catégories sans ordre : deux
  catégories peuvent être égales ou différentes, jamais l'une avant
  l'autre. C = NOMINAL(A,NOMS) leur donne d'autres noms,
  NOMINAL(A,NOMS,ENSEMBLE) impose la liste et l'ordre de lecture.

  C'est l'ancien type de MATLAB, remplacé par CATEGORICAL ; il en est
  ici un synonyme, la propriété d'ordre étant simplement laissée à
  faux.

  Exemple :
     couleurs = nominal({'rouge','vert','rouge'})
     categories(couleurs)

  Voir aussi ORDINAL, CATEGORICAL, CATEGORIES, ISCATEGORICAL.
```

## `ordinal`

```
ORDINAL Tableau de catégories ordonnées.
  C = ORDINAL(A) transforme un tableau en catégories rangées : les
  comparaisons < <= > >= deviennent licites, l'ordre étant celui de la
  liste des catégories. C = ORDINAL(A,NOMS) leur donne d'autres noms,
  ORDINAL(A,NOMS,ENSEMBLE) impose la liste, donc l'ordre.

  La différence avec NOMINAL n'est pas de forme mais de sens : dire
  qu'une taille est « petite », « moyenne » ou « grande » autorise à
  les comparer, dire qu'une couleur est « rouge » ou « verte » ne
  l'autorise pas.

  C'est l'ancien type de MATLAB, remplacé par CATEGORICAL avec
  l'option 'Ordinal'.

  Exemple :
     tailles = ordinal({'moyen','petit','grand'}, [], {'petit','moyen','grand'});
     tailles > 'petit'

  Voir aussi NOMINAL, CATEGORICAL, CATEGORIES, ISORDINAL.
```

## `readtable`

```
READTABLE Lit un fichier texte ou un classeur et rend une table.
  T = READTABLE(FICHIER) choisit le format d'après l'extension : .txt,
  .dat ou .csv pour du texte délimité ; .xlsx, .xlsm, .xltx ou .xltm pour
  un classeur Office Open XML. Le séparateur, les lignes de titre, les
  noms des variables et leurs types sont devinés.

  T = READTABLE(FICHIER,OPTS) suit les options que DETECTIMPORTOPTIONS a
  faites. T = READTABLE(FICHIER,NOM,VALEUR,...) précise :
    'ReadVariableNames'   vrai si la première ligne porte les noms
    'ReadRowNames'        vrai si la première colonne nomme les lignes
    'VariableNamingRule'  'modify' fait des noms valides (d'office),
                          'preserve' les garde tels quels
    'NumHeaderLines'      combien de lignes sauter en tête
    'ExpectedNumVariables' combien de variables lire
    'Range'               'B2', 'B2:D9', '2:9', 'B:D' ou un nom défini
                          dans le classeur
    'TextType'            'char' (d'office) ou 'string'
    'DatetimeType'        'datetime' (d'office), 'text', ou pour un
                          classeur 'exceldatenum'
    'TreatAsMissing'      les textes à tenir pour manquants
    'MissingRule', 'ImportErrorRule'   'fill', 'error', 'omitrow',
                          'omitvar' : que faire d'une case vide, illisible
    'FileType'            'text' ou 'spreadsheet'
  Pour un texte : 'Delimiter', 'Encoding', 'CommentStyle',
  'VariableNamesLine'. Pour un classeur : 'Sheet', 'VariableNamesRange',
  'DataRange', 'RowNamesRange', 'VariableUnitsRange',
  'VariableDescriptionsRange', 'MergedCellColumnRule' et
  'MergedCellRowRule'.

  Une case d'un classeur qui porte une formule vaut sa dernière valeur
  calculée ; une erreur, comme #N/A, se lit comme une valeur illisible.

  Exemple :
     f = [tempname '.csv'];
     writelines(["a,b"; "1,2"; "3,4"], f);
     t = readtable(f);
     height(t)                   % 2
     delete(f);

  Voir aussi WRITETABLE, READMATRIX, READCELL, DETECTIMPORTOPTIONS, TABLE,
  ARRAY2TABLE.
```

## `seconds`

```
SECONDS Durée en secondes, ou secondes d'une durée.
  D = SECONDS(X) construit une durée dont le format d'affichage est 's'.
  X = SECONDS(D) rend le nombre de secondes d'une durée.

  Exemple :
     seconds(90)                 % une minute et demie
     minutes(seconds(90))        % 1.5

  Voir aussi MINUTES, HOURS, MILLISECONDS, DURATION.
```

## `struct2table`

```
STRUCT2TABLE Convertit un tableau de structures en table.
  Chaque champ devient une variable ; un tableau 1x1 dont les champs sont
  des colonnes est accepté également.

  Exemple :
     t = struct2table(struct('a', {1; 2}, 'b', {3; 4}));
     height(t)                   % 2

  Voir aussi TABLE, ARRAY2TABLE, CELL2TABLE.
```

## `table`

```
TABLE Tableau de données à colonnes nommées et hétérogènes.
  T = TABLE(V1,V2,...) range chaque variable dans une colonne. Toutes les
  variables doivent avoir le même nombre de lignes.
  T = TABLE(...,'VariableNames',NOMS) nomme les colonnes,
  T = TABLE(...,'RowNames',NOMS) nomme les lignes.

  Indexation :
     T(lignes,variables)   sous-table
     T{lignes,variables}   contenu extrait et concaténé
     T.Nom                 une variable entière
     T.Properties          métadonnées (VariableNames, RowNames, ...)

  Exemple :
     t = table([1;2;3], {'a';'b';'c'}, 'VariableNames', {'n','lettre'});
     height(t)      % 3
     t.n            % [1;2;3]
     t(2,:)         % deuxième ligne

  Voir aussi ARRAY2TABLE, CELL2TABLE, STRUCT2TABLE, TABLE2ARRAY, HEAD,
  TAIL, SORTROWS, VARFUN, GROUPSUMMARY, INNERJOIN, OUTERJOIN, TIMETABLE.
```

## `table2timetable`

```
TABLE2TIMETABLE Convertit une table en timetable.
  TT = TABLE2TIMETABLE(T) utilise la première variable datetime ou
  duration comme axe de temps. TABLE2TIMETABLE(T,'RowTimes',T0) impose
  un autre vecteur d'instants.

  Exemple :
     t = table((1:3)', 'VariableNames', {'v'});
     t.Time = datetime(2024, 1, (1:3)');
     tt = table2timetable(t, 'RowTimes', 'Time');
     height(tt)                  % 3

  Voir aussi TIMETABLE, TABLE.
```

## `time`

```
TIME Partie horaire d'une durée de calendrier, sous forme de duration.
  D = TIME(CD) extrait d'une durée de calendrier la part qui est une
  durée exacte — heures, minutes, secondes — et la rend en duration.

  Une durée de calendrier mêle deux natures : des mois et des jours, qui
  n'ont pas de longueur fixe, et un temps d'horloge, qui en a une. TIME
  sépare la seconde de la première, et c'est la seule part qu'on puisse
  convertir en secondes sans connaître la date de départ.

  Exemple :
     cd = calmonths(2) + hours(5);
     time(cd)                        % 05:00:00
     seconds(time(cd))               % 18000

  Voir aussi CALENDARDURATION, CALMONTHS, DURATION, HOURS.
```

## `timerange`

```
TIMERANGE Sélecteur de lignes d'une table temporelle, par intervalle.
  S = TIMERANGE(DEBUT,FIN) désigne les lignes dont l'instant tombe dans
  [DEBUT, FIN[. On s'en sert comme d'un indice :

     tt(timerange(d1, d2), :)

  S = TIMERANGE(DEBUT,FIN,TYPE) où TYPE vaut 'openright' (défaut),
  'openleft', 'open' ou 'closed' choisit quelles bornes sont incluses.

  L'intérêt est de ne pas avoir à connaître les instants exacts : on
  décrit une période, et la table rend les lignes qui y tombent.

  Exemple :
     tt = timetable(seconds([1;2;3;4]), (10:10:40)');
     s = tt(timerange(seconds(2), seconds(4)), :);
     height(s)   % 2 : les instants 2 et 3

  Voir aussi WITHTOL, VARTYPE, TIMETABLE.
```

## `timeseries`

```
TIMESERIES Un signal échantillonné : ses valeurs et leurs instants.
  TS = TIMESERIES(DATA) crée une série dont les instants sont 0, 1, 2...
  TS = TIMESERIES(DATA,TIME) donne les instants, croissants. DATA porte
  un échantillon par ligne — un scalaire, ou une ligne de valeurs, par
  instant — ou, pour des échantillons matriciels, un tableau m-par-n-
  par-N, l'instant en dernier ; à un seul instant, une matrice est
  l'échantillon.
  TS = TIMESERIES(...,'Name',NOM) nomme la série.

  Ses propriétés : Name ('unnamed'), Data, Time, Length (le nombre
  d'instants), TimeInfo (Units, Start, End, Length, Increment),
  DataInfo (Units, Interpolation) et IsTimeFirst.

  GETDATASAMPLES(TS,I) rend les échantillons de rangs I ; RESAMPLE(TS,T)
  rééchantillonne par interpolation linéaire, et PLOT(TS) trace la série
  contre son temps.

  C'est la forme que prennent, dans Simulink, les signaux d'un bloc To
  Workspace au format 'Timeseries', et que lit un From Workspace.

  Exemple :
     ts = timeseries([0; 2; 4], [0 1 2], 'Name', 'vitesse');
     ts.Length                         % 3
     v = resample(ts, 0.5);
     v.Data                            % 1

  Voir aussi SIM, ADD_BLOCK.
```

## `timetable`

```
TIMETABLE Table dont chaque ligne porte un instant ou une durée.
  TT = TIMETABLE(T,V1,V2,...) où T est un vecteur datetime ou duration.
  TT = TIMETABLE(V1,V2,...,'RowTimes',T) donne le même résultat.
  TT = TIMETABLE(V1,...,'SampleRate',FS) ou 'TimeStep',DT engendre les
  instants à partir de zéro seconde.

  Indexation :
     TT(lignes,variables)  sous-timetable
     TT{lignes,variables}  contenu extrait
     TT.Nom                une variable
     TT.Properties.RowTimes  le vecteur des instants

  Exemple :
     t = datetime(2024,1,1) + caldays(0:2)';
     tt = timetable(t, [10;20;30], 'VariableNames', {'mesure'});
     height(tt)     % 3

  Voir aussi TABLE, RETIME, SYNCHRONIZE, TABLE2TIMETABLE.
```

## `timezones`

```
TIMEZONES Liste des fuseaux horaires reconnus.
  T = TIMEZONES rend une table des fuseaux, de leur décalage d'hiver en
  heures et de la règle d'heure d'été qu'ils suivent.
  T = TIMEZONES(REGION) ne garde que les fuseaux dont le nom commence
  par REGION, par exemple 'Europe' ou 'America'.

  Ce n'est pas la base IANA complète : c'est une sélection des fuseaux
  les plus employés, avec les règles en vigueur depuis 2007. Les
  changements historiques ne sont pas suivis, et un décalage fixe écrit
  '+02:00' est toujours accepté par DATETIME sans figurer ici.

  Exemple :
     height(timezones('Europe'))

  Voir aussi DATETIME, TZOFFSET, ISDST.
```

## `vartype`

```
VARTYPE Sélecteur de variables d'une table, par type.
  S = VARTYPE(TYPE) désigne les variables du type demandé. On s'en sert
  comme d'un indice de colonne :

     t(:, vartype('numeric'))

  TYPE vaut 'numeric', 'logical', 'cellstr', 'string', 'categorical',
  'datetime', 'duration', 'char', ou le nom exact d'une classe.

  C'est ce qu'il faut pour appliquer un calcul à toutes les colonnes
  numériques d'une table qui en contient d'autres.

  Exemple :
     t = table([1;2], {'a';'b'}, 'VariableNames', {'n','lettre'});
     width(t(:, vartype('numeric')))   % 1

  Voir aussi TIMERANGE, WITHTOL, VARFUN.
```

## `withtol`

```
WITHTOL Sélecteur de lignes d'une table temporelle, à tolérance près.
  S = WITHTOL(TEMPS,TOLERANCE) désigne les lignes dont l'instant est à
  moins de TOLERANCE de l'un des instants demandés. On s'en sert comme
  d'un indice :

     tt(withtol(t, seconds(0.1)), :)

  Sans tolérance, une table temporelle exige l'instant exact, ce qui
  n'arrive jamais avec des mesures datées par une horloge réelle.

  Exemple :
     tt = timetable(seconds([1;2;3]), (10:10:30)');
     s = tt(withtol(seconds(2.05), seconds(0.1)), :);
     height(s)   % 1

  Voir aussi TIMERANGE, VARTYPE, TIMETABLE.
```

## `writetable`

```
WRITETABLE Écrit une table dans un fichier texte ou un classeur.
  WRITETABLE(T) écrit T dans un fichier texte séparé par des virgules, qui
  porte le nom de la variable suivi de .txt, ou table.txt.

  WRITETABLE(T,FICHIER) choisit le format d'après l'extension : .txt, .dat
  ou .csv pour du texte délimité ; .xlsx ou .xlsm pour un classeur Office
  Open XML. Les noms des variables font la première ligne ; une variable
  de plusieurs colonnes en fait autant, numérotées : X_1, X_2.

  WRITETABLE(T,FICHIER,NOM,VALEUR,...) accepte, en plus des options de
  WRITEMATRIX ('Delimiter', 'Sheet', 'Range', 'WriteMode'...) :
    'WriteVariableNames'  faux pour ne pas écrire les noms ; d'office
                          faux quand 'WriteMode' est 'append'
    'WriteRowNames'       vrai pour écrire les noms des lignes dans la
                          première colonne

  Dans un classeur, les dates s'écrivent en dates d'Excel, et les valeurs
  manquantes font des cases vides.

  Exemple :
     t = array2table([1 2; 3 4], 'VariableNames', {'a', 'b'});
     f = [tempname '.xlsx'];
     writetable(t, f, 'Sheet', 'Essai');
     u = readtable(f);
     u.b'                 % [2 4]
     delete(f);

  Voir aussi READTABLE, WRITEMATRIX, WRITECELL, SHEETNAMES, TABLE.
```

## `years`

```
YEARS Durée en années (365,2425 jours), ou années d'une durée.
  D = YEARS(X) construit une durée dont le format d'affichage est 'y'.
  X = YEARS(D) rend le nombre de années d'une durée.

  Exemple :
     days(years(1))              % 365.2425 : l'annee moyenne du calendrier gregorien

  Voir aussi DAYS, CALYEARS, DURATION.
```

