# Ce qui manque

Comparaison de l'inventaire de MatLibre aux listes de `documentation/reference-matlab/`.
Fichier produit par `outils/manques.m` ; ne pas le corriger à la main.

| domaine | présentes | manquantes | couverture |
|---|---:|---:|---:|
| ajustement-courbes | 39 | 0 | 100 % |
| apprentissage-profond | 78 | 0 | 100 % |
| automatique | 108 | 0 | 100 % |
| communications | 102 | 0 | 100 % |
| econometrie | 33 | 0 | 100 % |
| finance | 146 | 0 | 100 % |
| flou | 63 | 0 | 100 % |
| gestion-risques | 33 | 0 | 100 % |
| identification | 40 | 0 | 100 % |
| images | 74 | 0 | 100 % |
| instruments-financiers | 55 | 0 | 100 % |
| matlab-graphique | 206 | 12 | 94 % |
| matlab-langage | 646 | 11 | 98 % |
| ondelettes | 112 | 0 | 100 % |
| optimisation-globale | 15 | 0 | 100 % |
| optimisation | 31 | 0 | 100 % |
| robotique | 73 | 0 | 100 % |
| robuste | 69 | 0 | 100 % |
| signal | 139 | 0 | 100 % |
| simulink | 27 | 0 | 100 % |
| statistiques | 219 | 0 | 100 % |
| symbolique | 36 | 0 | 100 % |
| types | 103 | 0 | 100 % |
| vision | 59 | 0 | 100 % |
| **ensemble** | **2506** | **23** | **99 %** |

## matlab-graphique

`colorcube`, `turbo`, `copygraphics`, `contourslice`, `streamline`, `coneplot`
`isosurface`, `isonormals`, `isocaps`, `reducepatch`, `linkdata`, `refreshdata`

## matlab-langage

`publish`, `checkcode`, `mlint`, `web`, `winopen`, `urlread`, `audioplayer`
`audiorecorder`, `sound`, `soundsc`, `udpport`

## Ce qui manque au-delà des fonctions

Le tableau ci-dessus compte des noms. Ce qui suit compte davantage : ce
sont les manques de structure, ceux qu'aucune fonction ajoutée ne
comblerait. Ils sont classés par ce qu'ils coûtent à l'utilisateur.

### Formats de fichiers

- **MAT niveau 7.3**. C'est un fichier HDF5, non le format MAT. Il est
  reconnu et l'erreur dit quoi faire — réenregistrer en `-v7` —, mais il
  n'est pas lu. Le lire demanderait un lecteur HDF5 complet.
- **Objets MCOS dans un fichier MAT**. Un `ss`, un `tf`, une `table`
  sauvés par MATLAB sont rangés dans une forme opaque qui renvoie à un
  sous-système du fichier. MatLibre lit la forme, nomme la variable et
  dit ce qu'il n'a pas su reconstruire, mais ne rebâtit pas l'objet.
- **Figures `.fig`**. Ce sont des fichiers MAT portant le modèle d'objets
  graphiques de MathWorks, que MatLibre n'a pas.
- **Modèles Simulink `.slx`**. `load_system` lit les `.slx` et les
  `.mdl` de Simulink, et `save_system` écrit un `.slx` ; ce que MatLibre ne
  connaît pas d'un modèle (dispositions de la boîte d'un masque) est perdu à
  la lecture, et la partie Stateflow du fichier n'est pas lue : le code d'un
  bloc MATLAB Function, ses données et leur taille variable y sont. Les
  annotations de texte et les zones (`Area`) sont lues et écrites, avec leur
  texte, leur place et leurs réglages ; les annotations d'image, la mise en forme du texte enrichi (son
  texte brut est montré) et les lignes qui relient une annotation à un bloc ne le
  sont pas.
- **Scripts vivants `.mlx`**. Le format est une archive OPC ; l'éditeur
  ne les ouvre pas.
- **Requêtes web** (`webread`, `webwrite`, `websave`) : `curl` les mène, et
  doit être installé. Il lit l'adresse, les identifiants, la clé et les
  en-têtes sur son entrée standard (`-K -`) : sa ligne de commande, que `ps`
  montre à tout utilisateur de la machine, ne porte que des noms de
  fichiers. `weboptions` rend une structure et non un objet : elle affiche
  donc `Password` en clair, où MATLAB met des « * » ; `secretID` et
  `BasicAuthenticationMethod` manquent. Un en-tête qui contient une fin de
  ligne ou un caractère nul est refusé (`MatLibre:web:EnteteInvalide`) : la
  page n'en dit rien, et la ligne suivante serait un en-tête de plus.
  Une redirection se suit, mais le mot de passe, la clé et `HeaderFields`
  restent au protocole, à l'hôte et au port de l'adresse demandée : les
  pages de MATLAB n'en disent rien, et `curl` seul n'y retiendrait que le
  mot de passe. Un passage de `http` à `https` change de port et les retire
  aussi ; donner l'adresse finale. Ne suivent que les en-têtes `Accept`,
  `Accept-Language`, `Content-Language`, `Content-Type` et `User-Agent`. Le
  corps d'un `webwrite`, lui, suit un 307 ou un 308, comme le veut la RFC
  9110 ; après un 303, ou un 301 ou un 302, la requête suivante est un GET.

### Langage
- **Affectation indexée** : le tableau garde sa classe et ce qu'on y écrit
  s'y convertit, comme le dit la page « Indexed Assignment » : après
  `x = [1 2 3]; x(2) = int8(5)`, `x` est un `double`, et `L(2) = 5` écrit
  `true` dans un tableau logique. Ce qui ne se convertit pas — une cellule,
  une structure, un `NaN` vers un logique — est refusé. Trois lectures que
  la page ne tranche pas : un tableau vide prend la classe de la valeur ;
  avec moins d'indices que de dimensions, le dernier parcourt celles qui
  restent, comme à la lecture, et ne peut pas les agrandir ; une valeur
  creuse écrite dans un tableau plein le laisse plein.
  La poignée d'une courbe, d'un axe ou d'un texte est refusée dans un
  tableau de nombres (« Do not attempt to perform operations involving
  handles that convert the handles to a numeric […] type ») ; seule une
  figure y laisse son numéro. Le tableau se prépare avec `gobjects`, dont
  chaque place reçoit un objet de n'importe quelle sorte ; la page ne dit
  pas la classe d'un tableau à moitié rempli, MatLibre rend
  `matlab.graphics.Graphics`, comme pour un tableau mêlé.
- **`int64` et `uint64`** sont exacts sur leurs 64 bits pour la
  création (`intmax`, `intmin`, `int64(…)`), l'affichage, `+ - * / ^`,
  les comparaisons, `isequal`, l'indexation et la concaténation,
  `sprintf('%d')`, `num2str`, `mat2str`, les fichiers `.mat`,
  `sum(…, 'native')`, `prod`, `max`, `min`, `abs`, `cumsum`, `cumprod`,
  `cummax`, `cummin`, `sort`, `sortrows`, `unique`, `ismember`, `union`,
  `intersect`, `setdiff`, `mod`, `rem`, `idivide`, `bitand`, `bitor`,
  `bitxor`, `bitshift`, `bitcmp`, `bitget`, `bitset`, `typecast`, les
  deux-points (`colon`, la variable d'une boucle `for`), `diff`, les
  arrondis, `flip`, `circshift`, `repmat`, `permute`, `rot90`, `triu`,
  `tril`, `diag`, `kron`, `mat2cell`, `nonzeros`, la troisième sortie de
  `find`, `switch`, `string`, `sprintf('%x')`, `dec2bin`, `dec2hex`,
  `median`, `mode`, `mean(…, 'native')` et les littéraux `0x…s64`. Un
  produit ou un quotient par un double fractionnaire est exact pour le
  produit, approché pour le quotient. Rendent un double, si bien qu'au-delà
  de 2^53 leur dernier chiffre peut se perdre : `blkdiag`, `trace`,
  `toeplitz`, `meshgrid`, `ndgrid`, `accumarray`, `dot`, `range`, `movsum`.
- **Classe d'une moyenne, d'une médiane, d'un produit de Kronecker** :
  `median` et `mode` rendent la classe de leur entrée, `mean` un double
  sauf pour un `single` ou avec `'native'`, comme le disent leurs pages.
  Quatre lectures qu'elles ne tranchent pas : la demie d'une médiane
  d'entiers s'arrondit au plus loin de zéro, comme `int8(2.5)` ;
  `median([true false])` est vrai ; `mean(X, 'native')` d'entiers fait la
  somme dans leur classe, donc la sature (`mean(int8([100 100 100]),
  'native')` vaut 42 : « These options also specify the data type in which
  the operation is performed ») ; `diag` et `kron` rendent la classe des
  éléments et celle de leurs produits.
- **Littéraux `0x2A` et `0b101010`** : ils sont du plus petit entier non
  signé qui les contient, ou de la classe de leur suffixe (`u8` à `u64`,
  `s8` à `s64`, en complément à deux), comme le dit la page « Specify
  Hexadecimal and Binary Numbers ». Trois points qu'elle ne dit pas : la
  classe suit la valeur et non le nombre de chiffres écrits (`0x002A` est
  un `uint8`) ; un nombre trop grand pour son suffixe, ou pour 64 bits, est
  refusé (`MatLibre:litteral:depassement`) ; un nombre signé plus court que
  son type est positif (`0xFFs16` vaut 255).
- **`dec2bin`, `dec2hex`, `bin2dec`, `hex2dec`** suivent leurs pages :
  tableaux, nombres négatifs, préfixes et suffixes, avertissement au-delà
  de `flintmax`. La page ne dit pas combien de chiffres prend un négatif :
  8, 16, 32 ou 64 bits, le plus petit où tiennent tous les nombres du
  tableau. Sont refusés, faute d'une règle : un nombre au-delà de 2^64, un
  `NaN`, un chiffre étranger (`bin2dec('102')`).
- **`sprintf('%x', …)`, `%X`, `%o`, `%u`** : un nombre fractionnaire
  s'écrit en `%e`, comme avec `%d` (« MATLAB may override the specified
  conversion ») ; un négatif s'écrit en complément à deux sur 64 bits, ce
  que la page ne précise pas.
- **`sprintf('%s', n)` et `%c`** d'un entier écrivent le caractère de ce
  code (« MATLAB converts values that correspond to valid character codes
  to characters ») : `sprintf('%s', 65)` vaut `A`, et non plus `65`. Un
  nombre fractionnaire passe en `%e`. Ce que la page ne dit pas : un entier
  négatif ou au-delà de 65535 garde ses chiffres.
- **`sprintf('%2$s %1$s', …)`** : les identifiants numérotés, sans répéter
  le format, et le texte coupé au premier mélange avec un opérateur sans
  numéro. Un numéro sans argument coupe aussi, ce que la page ne dit pas.
  `%bx`, `%bo`, `%bu`, `%tx`, `%to`, `%tu` écrivent les bits d'un double ou
  d'un simple.
- **Un opérateur ou une séquence inconnus** (`%z`, `\q`, `\x99999`) coupent
  le texte. La page ne dit pas combien de chiffres lit `\xN` : tous ceux qui
  suivent, et trois au plus pour l'octal. Un `%` seul, tout à la fin, reste
  écrit ; la page n'en parle pas. Dans le message d'`error`, de `warning`,
  d'`assert` ou d'une `MException`, une séquence inconnue reste écrite :
  leurs pages ne parlent pas de coupure, et un chemin Windows y perdrait
  sa fin. `warning(msg)` seul n'en traduit aucune, comme `error(msg)`.
- **`compose`** rend un texte par ligne de données, une colonne de plus
  chaque fois que le format se répète, et laisse tel quel un opérateur sans
  valeur ou une séquence inconnue ; une cellule quand le format est un
  `char`. La page montre
  `compose('\x5A')` donner `'Z'` : c'est ici `{'Z'}`, selon sa règle
  générale. Des données de hauteurs différentes sont refusées, faute d'une
  règle ; un format en tableau de `string` aussi.
- **Un nombre écrit dans un texte** devient un caractère comme avec
  `char` : « Rounds nonintegers toward zero. », de 0 à 65535. La page de
  `char` ne parle que d'elle-même ; la même règle vaut ici pour
  `x(2) = 65.7`, où `x` est un texte, et pour `['a' 66.6]`.
- **Les deux-points sur des entiers** : `a:s:b` dont un opérande est
  entier est de sa classe ; un double s'y arrondit comme une conversion
  vers l'entier, les bornes saturent dans la classe (`int8(120):200` a
  huit éléments, de 120 à 127), le pas non (`uint8(5):-1:1`), et deux
  classes entières différentes sont refusées
  (`MatLibre:colon:classes`). La page de `colon` liste les classes
  entières parmi les opérandes permis mais ne dit ni la classe du
  résultat, ni le sort d'un pas fractionnaire (`int8(1):0.5:3` donne ici
  `1 2 3`, le pas arrondi à 1) : à confronter à MATLAB. `linspace`
  d'entiers rend un double : sa page ne liste que `single` et `double`
  pour les bornes.
- **Saturation pas à pas des cumuls d'entiers** : `cumsum`, `cumprod` et
  `sum`/`prod` avec `'native'` saturent à chaque pas, dans l'ordre des
  éléments (`cumsum(int8([100 100 -100]))` vaut `[100 127 27]`,
  `sum(int8([100 100 -100]),'native')` vaut 27). La documentation ne le
  dit pas en toutes lettres ; elle prévient seulement, pour les tableaux
  GPU, que l'ordre des additions change le résultat « quand A est d'un
  type entier signé », ce qu'une saturation unique, à la fin, ne ferait
  pas. À confronter à MATLAB.
- **Les refus d'`idivide`** : deux opérandes sans entier, un double non
  scalaire, un double face à un `int64` ou un `uint64`, un arrondi
  inconnu sont refusés, comme la page de MathWorks le dit ; ni le texte
  exact ni l'identifiant des erreurs de MATLAB n'y sont donnés, ils
  portent donc des identifiants `MatLibre:idivide:…`.
- **`sortrows` et une colonne hors du tableau** : une colonne nulle,
  fractionnaire ou plus grande que le nombre de colonnes est refusée
  (`MatLibre:sortrows:colonne`) ; la page ne dit que « nonzero integer »,
  sans le texte de l'erreur de MATLAB.
- **Les refus des opérations sur les bits** : un double qui ne porte pas
  un entier du type supposé (négatif sans `assumedtype`, fractionnaire,
  hors bornes), un type supposé inconnu ou différent de la classe entière
  de l'entrée sont refusés, comme les pages de MathWorks le disent, mais
  sous des identifiants `MatLibre:bitand:…` (`bitor`, `bitxor`,
  `bitshift`, `bitcmp`, `bitget`, `bitset`), faute du texte de MATLAB.
  Un tableau entier face à un tableau de doubles est admis (MathWorks ne
  permet qu'un double scalaire).

- **Événements et écouteurs** : `events`, `addlistener`, `listener`,
  `notify`, `event.EventData` (et ses sous-classes), `event.listener`
  (`Enabled`, `Recursive`, `delete`), `event.proplistener` et
  `event.PropertyEvent` pour `PreSet`, `PostSet`, `PreGet`, `PostGet` sur
  les propriétés `SetObservable` et `GetObservable`. Les rappels
  s'appellent dans l'ordre où les écouteurs ont été créés (MATLAB ne le
  garantit pas) ; une erreur dans un rappel s'écrit en avertissement
  (`MatLibre:notify:rappel`, texte propre à MatLibre) et n'empêche pas les
  autres. Un rappel `Recursive` qui redéclenche son événement s'arrête
  sur `MATLAB:recursionLimit`. Un écouteur ne retient pas sa source : sa
  propriété `Source` (en lecture seule, comme `EventName`) est vide quand
  la source n'existe plus, et les écouteurs d'`addlistener` meurent avec
  elle — sauf quand le rappel capture la source (`@(s, e) obj.reagir()`) :
  MatLibre n'a pas de ramasse-cycles, et la source et l'écouteur restent
  alors en mémoire jusqu'à `delete(el)`. Les travailleurs d'un `parfor` n'appellent pas les rappels du
  client. Manquent : les sources qui sont des tableaux d'objets,
  `AbortSet`, `NotifyAccess` et `ListenAccess`. `ObjectBeingDestroyed`
  part de `delete`, avant la méthode du même nom, l'objet étant encore
  valide (la page « Handle Class Destructor » ne dit pas ce que vaut
  `isvalid` dans le rappel) ; la disparition de la dernière copie le
  déclenche aussi, mais seulement si la classe a une méthode `delete` ;
  la source d'un événement de propriété est une
  structure (`Name`, `DefiningClass`) au lieu d'un
  `matlab.metadata.Property`. Les refus (événement non déclaré, propriété
  non observable) portent des identifiants `MatLibre:…`, leurs textes
  n'étant pas publiés. Les **classes poignées** (`classdef X < handle`)
  partagent bien leur état : une méthode qui écrit dans l'objet se voit
  depuis toutes ses copies. `delete(obj)` exécute la méthode `delete` de
  la classe s'il y en a une, puis toutes les copies sont supprimées :
  `isvalid` rend faux, une propriété lève « Invalid or deleted object. »,
  l'affichage dit « handle to deleted X ». La méthode `delete` s'exécute
  aussi quand la dernière référence disparaît (`clear`, une autre valeur,
  la fin de la fonction, une erreur en route, une construction qui
  échoue), puis celles des superclasses, comme le dit la page « Handle
  Class Destructor » ; `delete@Parent(obj)` ne fait pas passer deux fois
  dans la même. Une erreur y devient un avertissement
  (`MatLibre:delete:erreur`), ou ressort d'un `delete(obj)` explicite,
  l'objet étant détruit de toute façon : la page ne dit ni l'un ni
  l'autre. Restent en vie, sans appel de `delete` : les objets qui se
  désignent en rond (pas de ramasse-cycles), ceux que l'espace de travail
  d'une fonction imbriquée retient par sa propre poignée, et ceux qui
  existent encore quand le programme se ferme, dont la page ne parle pas.
  Un tableau `[a b]` d'objets poignées porte les objets eux-mêmes, comme une
  cellule `{a, b}` : `a(2).X = v` se voit de partout, `==` compare les
  objets un à un, `delete` et `isvalid` les prennent un à un. Agrandi
  au-delà de sa fin, un tableau d'objets, poignées ou valeurs, reçoit des
  copies d'un objet bâti une fois sans argument (page « Create and
  Initialize Object Arrays »). `repmat(h, 1, 3)` répète la même poignée,
  comme `h([1 1 1])` : la page de `repmat` ne parle pas des objets.
  Manquent `sort` et `unique` sur ces tableaux. Entre deux classes,
  `[a b]` convertit au plus à gauche : la méthode de conversion de
  l'autre, sinon le constructeur de la classe qui domine (`[obj 3]`,
  `obj(2) = 3` ; page « Concatenating Objects of Different Classes ») ;
  `InferiorClasses` n'y est pas lu, et une cellule ou une structure, dont
  la page ne dit rien de précis, se joint comme avant. Un tableau
  hétérogène (`matlab.mixin.Heterogeneous`) existe pour les objets
  poignées, sous le nom de leur superclasse commune, dont il montre les
  propriétés visibles ; un tableau vide s'y joint ; pour des objets
  valeurs, il se réduit encore à une structure, et `convertObject` et
  `getDefaultScalarElement` ne sont pas appelés. Un fichier MAT rend un tableau d'objets poignées neufs ;
  une même poignée rangée deux fois en donne deux.
- **`matlab.unittest`** : les classes de test (`matlab.unittest.TestCase`,
  blocs `Test`, `TestMethodSetup`, `TestMethodTeardown`,
  `TestClassSetup`, `TestClassTeardown`, superclasses d'abord, `TestTags`),
  `addTeardown` (à l'envers), les qualifications `verify`, `assert`,
  `assume` et `fatalAssert` de True, False, Equal (`AbsTol`, `RelTol`),
  NotEqual, ReturnsTrue, Fail, Error, Warning, WarningFree, GreaterThan,
  GreaterThanOrEqual, LessThan, LessThanOrEqual, Empty, NotEmpty, Size,
  Length, NumElements, Class, InstanceOf, Substring, Matches, SameHandle
  et That (les contraintes de `matlab.unittest.constraints`), avec le
  diagnostic de MATLAB (« Verification failed. », « Framework
  Diagnostic: », « Stack Information: »), `forInteractiveUse`,
  `run(testCase)`, `runtests` et `testsuite` (dossier, fichier, classe,
  « Classe/methode » ; `Name`, `ProcedureName`, `Tag`, `BaseFolder`,
  `ParameterProperty`, `ParameterName`, `IncludeSubfolders`),
  `TestSuite.fromClass`, `fromFile`, `fromFolder`,
  `fromName`, `fromMethod`, `selectIf`, et `TestResult` (affichage et
  « Totals: », `table`, `assertSuccess`). La syntaxe `?Classe` rend la
  métaclasse. Les textes viennent des pages de MathWorks ; n'y figurent
  pas, et sont donc à confronter à MATLAB : « Assertion failed. »,
  « Assumption failed. » et « Fatal assertion failed. » (et leurs formes
  « … failed in X/y. » dans le lanceur), les raisons « Failed by
  assertion. » et « Filtered by assumption. » du résumé, ce qu'écrit une
  qualification assert, assume ou fatalAssert qui passe en interactif, le
  message d'une erreur dans le diagnostic de `verifyError` levée dans une
  fonction anonyme, l'ordre des `TestMethodTeardown` d'une superclasse
  (après ceux de la sous-classe ici), l'échec de `verifyMatches` et
  `verifySubstring` sur une valeur qui n'est pas un texte, et la forme
  d'une comparaison avec `AbsTol` et `RelTol` à la fois qui échoue ;
  l'arrêt par `fatalAssert` lève `MatLibre:unittest:fatale`.
  Une tolérance d'une autre classe que la valeur est ignorée, avec la
  raison « The tolerance was ignored. The tolerance as specified does not
  support comparisons of single values. » (page AbsoluteTolerance), écrite
  ici après « The numeric values are not equal… », ordre que la page ne
  montre pas. Un diagnostic donné par une fonction ne s'évalue qu'en cas
  d'échec, et vaut ce qu'elle écrit. Une ligne de « Stack Information »
  sans fichier connu (méthode statique d'une autre classe) s'écrit
  « In nom at ligne ». `verifyWarning` voit tous les avertissements de la
  fonction et les rend muets : chacun des identifiants demandés doit
  venir, les autres sont ignorés. Un avertissement que la fonction a
  éteint (`warning('off', id)`) compte aussi, ce dont les pages ne disent
  rien ; une sous-classe d'`MException` levée par `throw` arrive avec sa classe
  et ses propriétés. Le lanceur fait du dossier d'un groupe de tests le dossier
  courant et l'ajoute au chemin le temps de le lancer ; une assertion
  fatale laisse passer les rangements, puis lève l'erreur ; un échec dans
  `TestClassTeardown` fait échouer le dernier test de la classe. La table
  des échecs (`Failure table`) s'affiche avec la mise en forme des tables
  de MatLibre. Un test d'un dossier `+pkg` se nomme `pkg.Classe/methode`.
  Un test filtré s'annonce comme sur la page « Assumable » (« X was
  filtered. », « Test Diagnostic: … »), sans la pile, sauf au niveau de
  détail `Verbose`. Manque `TestParameterDefinition`.
- **Fixations de `matlab.unittest`** : `applyFixture`,
  `createTemporaryFolder`, `getSharedTestFixtures`, l'attribut
  `SharedTestFixtures` d'une classe et la propriété du même nom d'un
  `Test`, `forInteractiveUse(…, ApplySharedTestFixtures=true)`,
  `onFailure` (`IncludingAssumptionFailures`), `applyAndRun`, et dans
  `matlab.unittest.fixtures` : `Fixture`, dont dérivent les siennes
  (`setup`, `teardown`, `addTeardown`, `isCompatible`, `needsReset`,
  `SetupDescription`, `TeardownDescription`), `TemporaryFolderFixture`
  (`PreservingOnFailure`, `WithSuffix`), `WorkingFolderFixture`,
  `CurrentFolderFixture`, `PathFixture` (`IncludingSubfolders`,
  `Position`), `SuppressedWarningsFixture` et
  `EnvironmentVariableFixture`. Les pages ne disent pas, et c'est un
  choix d'ici : `teardown` passe avant ce qu'`addTeardown` a noté, et ne
  passe que si `setup` est allé au bout ; deux fixations d'une même
  classe se valent si `isCompatible` n'est pas surchargée ; d'une classe
  à la suivante, dans un même dossier, le lanceur ne démonte que les
  fixations partagées dont la suivante n'a pas besoin, et toutes en
  changeant de dossier ; les tests d'une classe dont une fixation partagée
  ne s'installe pas échouent sans tourner ; un échec dans son démontage
  est celui du dernier test. Manquent `ProjectFixture` et
  `UIFigureFixture`.
- **Lanceur et greffons** : `testrunner` (`"textoutput"`, `"minimal"`),
  `TestRunner.withTextOutput`, `withDefaultPlugins`,
  `withNoPlugins`, `addPlugin`, `run`, `PrebuiltFixtures`, les options
  `OutputDetail`, `LoggingLevel`, `Strict`, `Debug` et `Superclass` de
  `runtests`, et dans `matlab.unittest.plugins` :
  `TestRunProgressPlugin`, `DiagnosticsOutputPlugin`,
  `DiagnosticsRecordingPlugin` (et les enregistrements de
  `Details.DiagnosticRecord`), `LoggingPlugin`, `StopOnFailuresPlugin`,
  `FailOnWarningsPlugin`, `XMLPlugin.producingJUnitFormat`,
  `TAPPlugin.producingVersion13` et `producingOriginalFormat`,
  `TestReportPlugin.producingHTML`, et `TestRunnerPlugin`, dont dérivent
  les siens : ses étapes et leurs données (`plugindata`) sont celles des
  pages, `ResultDetails.append` compris. `generateHTMLReport` écrit un
  rapport depuis des résultats. Les flux sont ceux de
  `matlab.automation.streams`, `ToStandardOutput`, `ToFile` et
  `ToUniqueFile`, aussi sous leurs anciens noms. Les événements des
  qualifications (`VerificationFailed`…), `ExceptionThrown` et
  `DiagnosticLogged` s'écoutent, `event.hasListener` dit si quelqu'un le
  fait, et les diagnostics (`Diagnostic`, `join`,
  `FunctionHandleDiagnostic`, `DisplayDiagnostic`) sont là. Les pages ne
  disent pas, et c'est un choix d'ici : le premier greffon ajouté entoure
  les suivants ; la forme des éléments `error` et `skipped` de JUnit ; le
  `# SKIP` d'un test sauté en TAP ; la mise en page du rapport HTML ; un
  rapport JUnit ou HTML s'écrit aussi quand une assertion fatale arrête
  l'exécution ; `dbquit` rend le dossier et le chemin d'avant, sans passer
  par les rangements des tests ni démonter les fixations. Manquent les
  tests d'une dépendance (`DependsOn`), les exigences
  (`IncludingRequirements`), les artefacts, `QualifyingPlugin` et
  `QualificationContext`.
- **Rapports de tests PDF et Word** :
  `matlab.unittest.plugins.TestReportPlugin.producingPDF` et
  `producingDOCX`, `generatePDFReport` et `generateDOCXReport` de
  `matlab.unittest.TestResult`, avec `Title`, `PageOrientation` et, pour
  les greffons, `IncludingCommandWindowText`, `IncludingPassingDiagnostics`
  et `LoggingLevel`. Sans nom, le fichier va dans le dossier temporaire ;
  donné, le nom finit par `.pdf` ou `.docx`. Les deux s'écrivent sans
  bibliothèque. Le PDF emploie les polices que tout lecteur connaît
  (Helvetica, Courier, Symbol) sans les embarquer : il sait écrire
  l'alphabet latin d'Europe de l'Ouest, le grec et les signes de
  mathématiques courants ; un autre caractère y paraît par son code,
  « U+65E5 ». Le fichier Word n'a pas cette limite. Les pages ne montrent
  pas la mise en page, et c'est un choix d'ici : du A4, un sommaire par
  classe ou par fichier qui mène aux tests, le texte de la fenêtre de
  commande à la fin ; les identifiants des erreurs aussi.
- **Tests en parallèle** : `runInParallel` de `matlab.unittest.TestRunner`,
  `UseParallel` de `runtests` (`"on"`, `"auto"`, `"off"`, ou un booléen comme
  avant R2026b ; `Debug=true` l'emporte), et pour un greffon à soi
  `matlab.unittest.plugins.Parallelizable` (`supportsParallel`, `storeIn`,
  `retrieveFrom`, `DefaultData`) avec `CommunicationBuffer`, `Group` et
  `NumGroups`. La suite se partage en groupes de tests qui se suivent, trois
  par ouvrier comme dans l'exemple de la page (12 groupes, 4 ouvriers) ;
  chaque groupe s'affiche d'un bloc quand il finit, et les résultats gardent
  l'ordre de la suite. Une classe peut se trouver dans deux groupes : sa mise
  en place se refait alors. Un ouvrier est un interpréteur neuf, dans un fil :
  il reçoit une copie des objets, `containers.Map` comprises, et n'a ni les
  variables globales, ni les `warning off`, ni la graine de l'appelant. Le
  dossier courant, lui, est celui du processus : ne tournent ensemble que les
  tests qui veulent le même, et ceux d'un autre dossier, ou un test qui en
  change, attendent leur tour. Une suite éparpillée en beaucoup de petits
  dossiers y gagne donc peu. Les variables d'environnement (`setenv`) restent
  communes. Un `parfor`, un `parfeval` ou un `runInParallel` dans un test
  tourne sur place. Un ouvrier trouve les classes du dossier courant de
  l'appelant, et le `reportFinalizedSuite` d'un greffon à soi s'exécute dans
  ce dossier : il attend alors que les tests d'un autre dossier le laissent.
  Les pages ne disent pas, et c'est un choix d'ici : où passent les limites des
  groupes ; l'identifiant et le texte de l'erreur quand un greffon ne marche
  pas en parallèle (`StopOnFailuresPlugin` seul, parmi ceux d'ici) ; que TAP
  s'écrit à la fin, dans l'ordre de la suite, et que ce qu'un greffon écrit
  dans un fichier y va groupe par groupe ; qu'après une assertion fatale, les
  groupes déjà partis finissent et qu'aucun autre ne part.
- **Couverture du code** : `matlab.unittest.plugins.CodeCoveragePlugin`
  (`forFile`, `forFolder`, `forNamespace`, `forPackage`, `Producing`), ses
  formats (`matlab.unittest.plugins.codecoverage` : `CoverageReport`,
  `CoberturaFormat`, `CoverageResult`), `matlab.coverage.Result`
  (`coverageSummary`, `generateHTMLReport`, `generateCoberturaReport`, `+`)
  et `ReportCoverageFor` de `runtests`, avec son second résultat. Une
  instruction et une fonction comptent comme le dit la page « Types of Code
  Coverage for MATLAB Source Code » : une instruction finie par une virgule,
  un point-virgule ou un retour à la ligne, un mot clé et son expression,
  `break`, `catch`, `continue`, `return` et `try`, mais ni `else`, `end`,
  `otherwise`, ni les en-têtes de fonctions et de classes. Les niveaux
  `decision`, `condition` et `mcdc`, que MATLAB réserve à MATLAB Test, ne se
  mesurent pas, et sont refusés ; la propriété `Filter` n'est donc pas là.
  Les pages ne disent pas, et c'est un choix d'ici : `global` et `persistent`
  comptent, un bloc `arguments`, les valeurs par défaut des propriétés et le
  corps d'une fonction anonyme non ; un `for` compte une fois par arrivée,
  non par tour ; le texte d'un `eval` ne compte pas ; un script n'a pas de
  fonction ; les noms des champs qui donnent la place d'une instruction
  (`StartLine`, `StartColumn`, `EndLine`, `EndColumn`, `Name`), à côté
  d'`ExecutionCount` ; un fichier qui ne s'analyse pas est laissé de côté
  avec un avertissement ; `ReportCoverageFor` ne descend pas dans les
  sous-dossiers, comme `forFolder` ; la mise en page du rapport HTML ; le
  détail du fichier Cobertura, écrit selon sa DTD « coverage-04 », où une
  ligne de plusieurs instructions porte les passages de la plus parcourue.
  Seuls les fichiers `.m` se mesurent, ni `.mlx` ni `.mlapp`.
- **Tests en fonctions, scripts à sections, paramètres**
  (`matlab.unittest`) : `functiontests(localfunctions)`, avec `setupOnce`,
  `setup`, `teardown`, `teardownOnce` et `TestData` (page
  « functiontests ») ; un test par section `%%` d'un script, les lignes
  d'avant la première étant refaites pour chacun (« Write Script-Based
  Unit Tests ») ; `TestParameter`, `MethodSetupParameter`,
  `ClassSetupParameter` et `ParameterCombination` `exhaustive`,
  `sequential` et `pairwise` (« Use Parameters in Class-Based Tests »,
  « Create Advanced Parameterized Test »). Un paramètre sans valeur
  laisse de côté les tests qui le demandent, sans rien dire. Dans un
  dossier, un fichier de tests en fonctions dont la fonction principale
  échoue, ou une classe dont une méthode demande un paramètre qui n'existe
  pas, compte pour un fichier invalide (`InvalidFileFoundAction`) : un
  avertissement, ou une erreur avec `"error"`, que prend
  `matlibre --test`. Les pages ne disent pas, et
  c'est un choix d'ici : le nom d'une section sans titre (`Section4`, son
  rang) ; celui d'une valeur de cellule qui n'est ni un entier ni un nom
  (0.5, -1, un texte à espaces) ou qui se répète ; les combinaisons
  exactes de `pairwise`, qui couvrent chaque paire ; l'ordre des tests
  d'une même graine de `MethodSetupParameter`.
- **Contraintes** (`matlab.unittest.constraints`) : `verifyThat` et ses
  formes `assert`, `assume` et `fatalAssert` prennent les contraintes de
  la page du paquet, `&`, `|` et `~` entre elles, les tolérances
  `AbsoluteTolerance` et `RelativeTolerance` et leurs `&` et `|`,
  `AnyCellOf`, `AnyElementOf`, `EveryCellOf`, `EveryElementOf`, et une
  contrainte à soi, dérivée de `Constraint` ou de `BooleanConstraint`.
  Le diagnostic de `IsEqualTo` sur des textes, de `IsEmpty` et de
  `~HasSize` est celui des pages ; pour une contrainte qui a sa
  qualification (`IsLessThan` et `verifyLessThan`), c'est celui de la
  qualification ; les autres textes d'échec, et ceux d'une combinaison
  (« AndConstraint failed. », « OrConstraint failed. »), ne sont pas
  publiés. `CausedBy` et `RespectingSet` de `Throws` cherchent les causes
  dans tout l'arbre, causes des causes comprises : la page parle de
  « the exception tree » sans en dire plus. Manquent l'option `Using` et
  les comparateurs d'`IsEqualTo`.
- **`log` d'un test** : seul le niveau 1 (`Terse`) s'affiche, comme le
  fait le lanceur par défaut ; `LoggingLevel` de `runtests` et
  `LoggingPlugin` en montrent plus.
- **`diary`** : le journal garde les commandes tapées, sans leur invite,
  et ce qu'elles affichent, erreurs et avertissements compris ; il
  s'ajoute à la fin du fichier (page « diary »). Les pages ne disent pas,
  et c'est un choix d'ici : `diary(nom)` quand un journal est ouvert le
  ferme et ouvre l'autre ; ce que capture `evalc` n'y va pas.
- **`mkdir`, `rmdir`** : le statut, le message et l'identifiant des pages ;
  sans sortie, `mkdir` d'un dossier qui existe avertit, et un échec lève
  une erreur. Manque `ResolveSymbolicLinks`.
- **`setenv`, `isenv`, `unsetenv`** : les formes à un nom, un tableau de
  noms et `missing` ; manquent `setenv` d'un dictionnaire et `getenv` sans
  argument.
- **Formats de `datetime`** : les identifiants de la page, à la lecture
  (`InputFormat`) comme à l'écriture, et le texte entre apostrophes ;
  manquent l'ère (`G`), `QQQQ`, la semaine du mois (`W`), `z` et `B`, et
  à l'écriture les décalages (`Z`, `x`, `X`), à la lecture `D` et `Q`. Les
  décimales de la seconde s'arrêtent à dix microsecondes, ce que tient le
  numéro de série.
- **Un texte lu par `datetime`** suit tout son format, séparateurs compris,
  et rien ne reste après ; une date ou une heure qui n'existe pas (31 avril,
  mois 13, 16 h avec `hh`) n'est plus reportée au mois suivant. Seul, un
  texte qui ne se lit pas est une erreur, comme un tableau dont aucun ne se
  lit ; ailleurs dans un tableau, il donne `NaT` (page « NaT », et MATLAB
  Answers 1926905, 2149894, 2158715 et 771388, d'où viennent les messages).
  Un texte sans date est du jour (« during the current day »), et `TimeZone`
  ramène à son fuseau les heures qui portent un décalage. Ce que les pages
  ne disent pas, et que MatLibre a choisi :
  - une date impossible est traitée comme un texte illisible : aucune page
    ne parle d'elle, et la règle du report n'est donnée que pour les
    nombres ;
  - un texte sans année est de l'année en cours ;
  - un décalage lu sans `TimeZone` est une erreur ; `textscan`, qui n'a pas
    cette option, le ramène au temps universel ;
  - `textscan` donne `NaT` aux dates illisibles, même si toutes le sont ;
  - `TimeZone` vaut `'local'` tel quel, et non le nom du fuseau ; ses heures
    suivent l'horloge et les règles de la machine ;
  - sans `InputFormat`, un même format doit lire tous les textes ; sont
    reconnus `uuuu-MM-dd`, `dd-MMM-uuuu`, `MM/dd/uuuu`, `dd/MM/uuuu`,
    `dd.MM.uuuu` et `MMMM d, uuuu`, avec ou sans heure. Quand le mois et le
    jour peuvent s'échanger, le mois vient d'abord, avec l'avertissement de
    la réponse 2158715 ; son identifiant est de MatLibre.
- **`fullfile`** : des cellules et des tableaux de chaînes, comme le dit sa
  page. Elle ne dit ni l'identifiant ni le texte de l'erreur quand deux
  tailles diffèrent, ni si un « . » en tête s'efface : il reste ici.
- **`dbstack`** : ce que montre l'exemple de sa page, et `dbstack(n)` ; le
  second résultat vaut toujours 1, faute de `dbup`.
- **`import`** : `import paquet.nom`, `import paquet.*`, `import
  paquet.Classe.statique`, `import` et `L = import`, dans l'ordre de
  préséance de la page « Function Precedence Order » ; une importation
  vaut pour toute la fonction, ses imbriquées, le script, ou la ligne de
  commande (`clear import`). Le texte des erreurs et avertissements n'est
  pas publié ; un paquet inconnu suivi de `*` est accepté sans rien dire,
  la page se taisant ; `import java.…` est refusé, faute de Java. Les
  noms de superclasse et de classe de propriété d'un `classdef` ne
  passent pas par les importations.
- **`err.stack`** : une structure N×1 (`file`, `name`, `line`), le lieu de
  l'erreur d'abord, puis ses appelants jusqu'au script lancé, celui du
  `try` compris (page « MException », « N represents the depth of the call
  stack »). Une erreur née à la ligne de commande, ce dont la page ne dit
  rien, donne une pile 0×1. Un `eval` ou un `evalc` compte à la ligne de
  son appel. `rethrow` garde la pile de l'erreur d'origine, `throw` la
  refait depuis son appel, `throwAsCaller` depuis celui de la fonction qui
  l'appelle (pages « rethrow », « throw », « throwAsCaller ») ; un `rethrow`
  d'une exception jamais levée, dont la page ne dit rien, prend la pile
  d'où il est appelé.
- **`MException`** : `cause` et `addCause`, `getReport` (`'basic'`,
  `'extended'`, l'option `'hyperlinks'` acceptée sans qu'il y ait de
  liens), `MException.last`. Les causes d'une cause s'écrivent décalées de
  quatre blancs de plus, ce que la page ne montre pas. Manquent
  `addCorrection` et les corrections de `matlab.lang.correction` :
  `Correction` reste vide, et `error(correction, ...)` est refusé.
- **`error`** : avec un seul argument, `\n` et `%d` restent tels quels, et
  `%%` aussi (« If you only use one input argument with error, then MATLAB
  does not convert \n to a line break ») ; rien n'est levé quand tout est
  vide ; une structure garde sa pile. **`assert(cond, id, message)`** : la
  page ne dit pas comment l'identifiant se distingue d'un message ; il se
  reconnaît à sa forme, comme pour `error`.
  `file` est un chemin entier, comme dans les exemples des pages
  « MException » et « dbstack » ; leur texte ne dit que « file name », et
  la page de `dbstack` ne dit pas ce que ce champ porte sans
  `'-completenames'` : le même chemin ici.
- **Fonctions imbriquées** : elles partagent les variables du parent,
  c'est-à-dire « its input and output arguments, and any variables
  assigned in the parent function » (page « Nested Functions »), même
  affectées plus loin. Leurs propres arguments ne sont qu'à elles, ce que
  la page laisse entendre sans le dire. Une poignée rendue à l'appelant
  garde les variables du parent que citent les fonctions imbriquées, toutes
  ensemble (« explicitly referenced by the nested function ») : un nom lu
  par `eval` seulement n'en est pas. Si l'une de ces variables tient la
  poignée elle-même, le tout reste en mémoire (pas de ramasse-cycles).
  Dans la pile et les messages, une imbriquée de la fonction principale se
  nomme `principale/imbriquee` : c'est ce qu'affiche MATLAB dans un message
  d'erreur recopié sur MATLAB Answers (« Error in nesty/nestmini (line 5) »,
  question 367901) ; les pages de référence n'en montrent pas. Celle d'une
  fonction locale, `fichier>locale/imbriquee`, et une imbriquée dans une
  autre, `principale/milieu/fond`, prolongent cette forme : c'est un choix
  d'ici.
- **`findobj` sur des objets poignées** rend une colonne, comme l'exemple
  de la page ; `-and` lie plus fort que `-or`, et `-xor` compte ici comme
  `-or`.
- **Mots-clés de `classdef`** : `properties`, `methods`, `events` et
  `enumeration` sont sensibles au contexte, comme dans MATLAB — ce sont
  des mots-clés dans un `classdef`, des identificateurs partout ailleurs,
  si bien que `properties(sys)` appelle bien la fonction.
- **Attributs d'accès des propriétés** : `Access`, `GetAccess`,
  `SetAccess` (public, protected, private, immutable, listes `{?A, ?B}`)
  et `Constant` sont appliqués ; le code de la classe (méthodes,
  accesseurs, fonctions locales du fichier, fonctions anonymes nées dans
  une méthode) a accès à ses membres restreints, et une valeur par défaut
  s'évalue dans la classe qui la déclare, où elle voit les fonctions
  locales du fichier et son dossier `private/`. Une valeur par défaut,
  constante ou non, s'évalue une fois par classe, au premier usage, puis
  se relit (« The same default value is then used for all instances of a
  class ») : `x = rand` vaut la même chose dans chaque objet, et une
  poignée par défaut (`m = containers.Map()`, un objet d'une classe
  `handle`) est la même pour tous. Une sous-classe lit les valeurs par
  défaut héritées de son parent, évaluées une fois dans la classe qui les
  déclare : la page ne le dit pas en toutes lettres, à confronter à
  MATLAB. `clear classes` et `clear C` font réévaluer (la seconde oublie
  aussi les classes qui dérivent de `C`), comme un fichier de classe
  réécrit, relu à la réindexation suivante (`rehash`, `addpath`, un
  fichier enregistré dans le bureau) ; un fichier modifié par un autre
  programme n'est relu qu'alors (dans le dossier courant, quand son nom
  est appelé après une autre commande), et non au retour à l'invite comme
  dans MATLAB. Une classe relue fait oublier ses sous-classes, comme
  `clear C` ; une sous-classe déjà chargée ne voit le parent réécrit
  qu'une fois celui-ci relu. `clear classes` oublie les classes même quand des objets en
  existent encore, là où MATLAB avertit et les garde ; `clear C` garde
  une classe sans fichier (un `classdef` exécuté par `eval`, que MATLAB
  n'admet pas), que rien ne relirait. Les
  messages sont ceux de MATLAB pour la lecture (« Getting the 'X'
  property of the 'C' class is not allowed. »,
  `MATLAB:class:GetProhibited`) ; pour l'écriture, le texte
  « Setting the 'X' property of the 'C' class is not allowed. »
  (`MATLAB:class:SetProhibited`) est celui d'une version ancienne de
  MATLAB, citée sur MATLAB Answers, et une version récente peut l'écrire
  autrement ; l'écriture d'une `Constant` dit « Unable to set the 'X'
  property of class 'C' because it is read-only. » (MATLAB R2021a), sous
  l'identifiant `MatLibre:classe:constante`, celui de MATLAB n'étant pas
  publié. Une écriture `obj.P(k) = v` demande aussi le droit de lecture.
  Un objet poignée rangé dans une propriété en lecture seule se modifie
  du dehors (`a.PropHandle.Hprop = 7`), un objet valeur non, comme le dit
  la page « Properties Containing Objects » ; MatLibre étend la règle à
  une poignée rangée dans une cellule ou une structure de la propriété
  (`robot.Bodies{1}.Mass = 2`) et à une `containers.Map`, cas que la
  page ne traite pas, à une poignée qui définit `subsasgn` et à un tableau
  de poignées (`r.Hs(2).X = 5`). La page cite pour le refus un
  autre texte (« You cannot set the read-only property 'PropValue' of
  ReadOnlyProps. »).
  `struct(obj)` rend tout, sans l'avertissement de MATLAB. `Hidden` et
  l'accès réglent ce que montrent `properties`, `fieldnames`, `methods`
  (ni méthode cachée ou restreinte, ni accesseur `get.X`) et l'affichage
  d'un objet ; `isprop` dit si la propriété existe, `ismethod` ne voit pas
  une méthode cachée. `methods` liste aussi les méthodes abstraites, et
  `fieldnames` d'un objet n'en montre que les propriétés publiques non
  cachées, propriétés dépendantes exclues : deux points à confronter à
  MATLAB.
- **Abstract et Sealed** : une classe abstraite (attribut `Abstract`, ou
  un membre abstrait) ne s'instancie pas, ni une sous-classe qui
  n'implémente pas tout ce dont elle hérite ; une classe `Sealed` ne peut
  être un parent ; une méthode `Sealed`, ou dont la liste d'accès ne
  nomme pas la sous-classe, ne peut être redéfinie. Les textes viennent de
  MATLAB Answers (« Abstract classes cannot be instantiated. Class 'C'
  defines abstract methods and/or properties. », « Class 'X' is Sealed
  and may not be used as a superclass. ») ou de la documentation (la
  redéfinition interdite par une liste d'accès) ; leurs identifiants ne
  sont pas publiés : ils sont `MatLibre:classe:…`. Le refus d'une méthode
  `Sealed` redéfinie dit un texte propre à MatLibre. Manque le refus de
  MATLAB d'une méthode redéfinie avec un autre accès que celui du parent.
- **Méthodes du parent** : `methode@Parent(obj,args)`, dans la méthode de
  même nom de la sous-classe, appelle celle du parent. La page ne dit pas
  ce que vaut un ancêtre plus lointain : MatLibre l'accepte. `disp@handle`
  et `delete@handle` sont admis aussi.
- **Constructeurs de sous-classes** : `obj@Parent(args)` exécute le
  constructeur du parent sur l'objet en cours de construction (« MATLAB
  calls the constructor of each superclass class to initialize the
  object »), qui y est donc de la classe de l'enfant — `class(obj)` y vaut
  l'enfant et une méthode redéfinie y est celle de l'enfant ; la page ne
  le dit pas en toutes lettres, à confronter à MATLAB. Un parent que le
  constructeur de l'enfant n'appelle pas est construit sans argument
  (« MATLAB implicitly calls these constructors with no arguments »),
  avant le corps du constructeur de l'enfant — la page ne dit pas quand.
  Une classe sans constructeur transmet ses arguments à son premier
  parent déclaré, jusqu'au grand-parent s'il le faut, et construit les
  autres sans argument ; sans parent, ou si ce premier parent est
  `handle`, un mixin ou une autre classe sans argument, elle les refuse
  (`MATLAB:TooManyInputs`, « Too many input arguments. » : le texte vu
  sur MATLAB Answers ; l'identifiant, celui que la page MException donne
  en exemple, sans le lier à ce texte, à confronter à MATLAB). Une
  sous-classe d'un type natif (`classdef C < double`) n'a pas de
  données : les arguments passés à ce parent se perdent, à confronter à
  MATLAB, qui les lui confie. Manquent les refus d'un appel au parent
  conditionnel, répété ou placé après un usage de l'objet, la
  déclaration dans le classdef de la signature d'une méthode écrite dans
  son propre fichier d'un dossier `@C` (la méthode, elle, a bien accès
  aux membres de `C`), et le constructeur désigné par une poignée
  (`@C`).
- **`get` et `set` des objets** : les classes qui dérivent de
  `matlab.mixin.SetGet` et de `matlab.mixin.SetGetExactNames` ont toutes
  les formes de leurs pages, noms abrégés et `PartialMatchPriority`
  compris. Les pages ne disent pas : l'ordre des champs (celui de la
  classe), ce que deviennent les propriétés cachées (elles ne se listent
  pas et ne s'atteignent que par leur nom entier), ni quelles propriétés
  ont des valeurs « prédéfinies » : `set(h)` et `set(h,'Nom')` rendent
  toujours une cellule vide. Le message d'un nom inconnu est celui que
  montre la page de `SetGetExactNames` ; celui d'un nom ambigu est de
  MatLibre. `get` et `set` n'atteignent que les propriétés d'accès public,
  même appelés par une méthode de la classe ; les pages n'en parlent pas.
  Sur un objet qui ne dérive que de `handle`, `get` et `set`
  sont refusés : seul le mixin « provides set and get methods ».
- **`timer`** : les propriétés, les rappels, les quatre `ExecutionMode` et
  les trois `BusyMode` suivent les pages. Un rappel part à l'invite, au
  repos du bureau, et pendant `pause`, `drawnow`, `uiwait` et `wait` ; il
  ne coupe jamais un calcul entre deux instructions (aucune page ne dit
  s'il le peut dans MATLAB), et `input` ne les laisse pas partir. À la
  console, quand l'entrée n'est pas un terminal, ils partent entre deux
  lignes lues. Ce que les pages ne disent pas, et que MatLibre a choisi :
  - `TasksToExecute` vaut `Inf` par défaut, et `TasksExecuted` repart de
    zéro à chaque `start` : sinon une minuterie arrivée à sa limite ne
    repartirait plus. Il compte le rappel en cours ;
  - `Period` accepte 0,001 (« a number greater than 0.001 ») et n'est pas
    arrondi à la milliseconde ;
  - `event.Data.time` est un vecteur de date : les exemples le passent à
    `datestr` et à `datetime` ;
  - `startat` accepte une heure passée de moins de 25 jours (« within 25
    days of the current time ») : le premier rappel part aussitôt ;
  - quand un rappel échoue, `ErrorFcn` part pendant que `Running` vaut
    encore `'on'`, puis la minuterie s'arrête et appelle `StopFcn` ; une
    erreur de `StartFcn` fait de même ;
  - Ctrl-C dans un rappel arrête sa minuterie, sans `ErrorFcn` ni
    `StopFcn` ;
  - `drawnow` et chaque tour de `pause` appellent au plus une fois chaque
    minuterie échue ;
  - les textes « Cannot start timer because it is already running. »,
    « Error while evaluating TimerFcn for timer 'timer-1' » et celui de la
    suppression d'une minuterie en marche viennent de MATLAB Answers (89108,
    270597, 1850663), qui dit aussi que `StopFcn` reçoit alors une minuterie
    vide ; les autres messages et tous les identifiants sont de MatLibre.
- **Propriétés privées redéclarées** : une sous-classe qui redéclare une
  propriété privée de son parent en partage la valeur avec lui, MatLibre
  rangeant les propriétés à plat ; MATLAB en garde deux (« methods that
  refer to this property access the property of the class defining the
  method »). Les méthodes du parent y ont accès, mais lisent la valeur
  de la sous-classe.
- **Expressions régulières** : le moteur est écrit pour MatLibre
  (`src/bibliotheque/ExpressionReguliere.cpp`) d'après les pages `regexp`,
  `regexprep`, « Regular Expressions », « Tokens » et « Dynamic Regular
  Expressions » : assertions avant et arrière, quantificateurs paresseux
  et possessifs, groupes atomiques, conditions, expressions dynamiques,
  `${cmd}`, et toutes les options. Trois choses surprennent qui vient
  d'ailleurs, et suivent ces pages : `\b` est le retour arrière et non une
  frontière de mot (`\<` et `\>`), le point prend la fin de ligne
  (`'dotall'`), et un groupe dans un groupe n'est pas un jeton (« Only the
  highest level parentheses are used »).
  Les pages se taisent, et MatLibre choisit : sans groupe dans le motif,
  `'tokens'` rend des cellules vides ; le mot de `\<` et `\>` est fait des
  caractères de `\w`, « any alphabetic, numeric, or underscore character »
  — toute lettre d'Unicode, donc `é`, la page ne réduisant `\w` à
  `[a-zA-Z_0-9]` que « for English character sets » ; `.` et les ensembles
  `[…]` prennent une unité UTF-16, soit la moitié d'un émoji ; l'assertion arrière peut avoir une longueur variable ;
  `(?i)` au milieu d'un motif vaut jusqu'à la fin de son groupe ; un groupe
  nommé dans un autre garde sa valeur pour `'names'` et `\k<nom>` ; un
  groupe d'une branche `|` non prise n'est pas un jeton (`ted` donne `t`
  et `d` pour `and(y|rew)|(t)e(d)`, comme le tableau de la page), et
  `$1` de `regexprep` compte de même ; un jeton vide rend fausse la
  condition `(?(1)…)`, comme dans l'exemple `Mr(s?)` ; une option inconnue
  est ignorée ; après les sorties demandées viennent les autres, dans
  l'ordre de la page. « Ignore zero
  length matches » se lit à la lettre : la correspondance vide trouvée
  est écartée (gardée avec `'emptymatch'`) et la recherche reprend un
  caractère plus loin, sans chercher au même endroit une correspondance
  non vide comme Perl : `regexp('aaa', 'a*?', 'match')` rend `{}` (Perl
  trois `'a'`), `regexprep('abc', 'x*|b', '-')` rend `'abc'` (Perl
  `'a-c'`) ; avec `'emptymatch'`, une correspondance vide qui suit une
  non vide compte (`regexprep('abc', 'b*', '-', 'emptymatch')` rend
  `'-a--c-'`). Aucune page ne tranche : à confronter à MATLAB. GNU Octave
  lit de même (`liboctave/util/lo-regexp.cc`, « Zero length match. Skip to
  next char. »). Les recherches que l'utilisateur demande par une
  expression (`findobj` et `findall` avec `-regexp`, `find_system` avec
  `RegExp`, `verifyMatches`) gardent une correspondance vide : un texte
  vide satisfait `'^$'`.
  `regexprep` avec une
  cellule de remplacements et un seul motif fait une passe par
  remplacement, chacune sur le résultat de la précédente : c'est notre
  lecture de « attempts N matches and replacements », à confronter à
  MATLAB ; deux cellules de tailles différentes sont refusées
  (`MatLibre:regexprep:nombreRemplacements`, texte propre à MatLibre).
- **La syntaxe commande** suit la règle de la page « Choose Command Syntax
  or Function Syntax » : une espace avant l'opérateur et aucune après
  (`ls ./d`) appellent la fonction, avec tout opérateur sauf `=`. La page
  dit que l'espace de travail compte, sans dire comment : ici, un nom qui
  est une variable quand la ligne s'exécute donne une opération (`a -b`
  soustrait), dans un script comme à l'invite. Les
  crochets et les accolades (`disp [1 2]`) ne sont pas lus ainsi.
  Des guillemets restent dans l'argument (`disp "string"` vaut
  `disp('"string"')`), et ce qu'ils entourent n'est pas coupé aux espaces :
  la page ne le dit pas.
- **Matrices creuses** : la page « Sparse Matrix Operations » règle les opérations mêlées
  (« S+F, S*F, and F\S are full, while S.*F and S&F are sparse »), et la
  concaténation rend un creux dès qu'un opérande numérique l'est. Elle ne
  dit rien d'un creux 1×1 dans une plage (`1:sparse(3)`) ou un `for` :
  il y vaut son nombre, et la plage est pleine.
- **`onCleanup`** : la tâche s'exécute quand la dernière copie de l'objet
  disparaît, juste après l'instruction qui l'efface, et non au milieu
  d'elle ; plusieurs tâches d'un coup, de la dernière créée à la première
  (la page ne donne pas d'ordre). Quitter MatLibre n'exécute pas celles
  qui vivent encore dans l'espace de travail.
- **Blocs `arguments` et validation des propriétés** : taille, classe,
  validateurs, valeurs par défaut, arguments répétés, options nom-valeur et
  `opts.?Classe` suivent les pages « arguments », « Function Argument
  Validation » et « Property Class and Size Validation ». Ce qu'elles ne
  disent pas : le texte des erreurs d'un nom d'option inconnu ou ambigu,
  d'un argument requis absent, d'une option refusée (« Invalid name-value
  argument 'X'. … ») et d'une taille autre qu'un scalaire (« Size of value
  must be 1-by-N. ») est donc le nôtre. Pour une propriété, les pages
  écrivent tantôt « … of class 'C': » et un retour à la ligne, tantôt
  « … of class 'C'. » : MatLibre prend la première forme pour la classe et
  la taille, la seconde pour les validateurs. La casse des noms d'option ne
  compte pas ; `[]` remplit toute taille qui a une dimension libre. Les
  sorties demandées sont validées, les autres non. `opts.?Classe` d'une
  classe que MatLibre ne décrit pas en `classdef` (les objets graphiques)
  accepte tous les noms. Un validateur qui cite un autre argument répété
  lit la valeur du même groupe : les pages disent que la validation porte
  sur chaque élément, sans parler de ce cas. Une propriété sans valeur par
  défaut dont la classe n'a pas de tableau vide ici (`matlab.ui.Figure`,
  `handle`, `function_handle`) vaut `[]` jusqu'à sa première écriture.
- **`cellfun` et `arrayfun`** acceptent `'uni'` pour `'UniformOutput'` et
  `'Err'` pour `'ErrorHandler'` ; les pages ne citent pas ces abréviations.
- **`sort`, `unique`, `ismember` de poignées** (objets graphiques, objets
  « handle ») : l'ordre est « purely arbitrary », le même pendant toute la
  session. La page `sort` ne cite pas ces objets, `unique` et `ismember`
  si ; une matrice de poignées ne se trie pas.
- **`path`** range ses dossiers en absolu, `.` et `..` résolus, mais ne
  suit pas les liens symboliques que MATLAB résout (« resolves all path
  names containing '.', '..', and symbolic links »), comme `addpath`.
  La page ne dit pas comment MATLAB distingue `path(oldpath, newfolder)`
  de `path(newfolder, oldpath)` : ici, l'argument qui a le moins de
  dossiers est celui qu'on ajoute (le second à égalité), il se retire de
  l'autre et va en fin s'il est second, en tête s'il est premier, sans
  regarder le chemin courant. À confronter à MATLAB pour deux chemins de
  plusieurs dossiers.
- **Interfaces externes** : MEX, appel de Java, de Python, de C++.
- **Générateur aléatoire** : `rand`, `randi`, `randperm` et `randn`
  suivent le générateur `'twister'` de MATLAB — MT19937, doubles sur
  53 bits, ziggurat à 256 bandes —, si bien que `rng(0)` rend les mêmes
  nombres que MATLAB. Le rare rejet de `randn` (un tirage sur cent),
  dont MATLAB ne publie pas le détail, suit Marsaglia et Tsang et peut en
  différer. Les autres générateurs (`'philox'`, `'threefry'`,
  `'combRecursive'`...) sont refusés en le disant.
- **JSON** : `jsondecode` et `jsonencode` suivent la table de conversion
  de leurs pages. Ce qu'elles ne disent pas, à confronter à MATLAB : des
  tableaux de nombres (ou de booléens) de mêmes dimensions s'empilent,
  la dimension extérieure la première (`[[1,2],[3,4]]` vaut
  `[1 2; 3 4]`, et `[[[…]]]` a trois dimensions), des tailles
  différentes restent en cellule ; deux noms que `makeValidName` confond
  gardent chacun leur valeur, le second numéroté (`aB`, `aB_1`), et le
  même nom deux fois garde la dernière ; `[]` rend `[]`, et un tableau
  seulement de `null` une cellule ; `NaN`, `Infinity` et `-Infinity`, que
  `jsonencode(…,'ConvertInfAndNaN',false)` écrit, se relisent ;
  l'identifiant et le texte des erreurs. À l'écriture : les tableaux de
  plus de deux dimensions s'imbriquent la première dimension dehors ; un
  nombre prend le plus court texte qui se relit exactement, à partir de
  quinze chiffres (six pour un `single`), un `int64` tous les siens ; une
  `timetable` écrit ses instants comme première colonne, une `duration`
  le texte de `string`, un `dictionary` un objet comme une
  `containers.Map` ; une poignée de fonction est refusée, comme les
  complexes et les creux. La page écrit l'infini non converti `Infinity`
  dans sa table et `Inf` dans son historique : `Infinity`.
- **Valeurs manquantes** : `missing` prend la valeur manquante du type
  où on le place, et les entiers, booléens et caractères le refusent.
  Une chaîne manquante se propage par `+`, comme l'écrit la page
  « string » ; les pages ne disent rien de `strcat`, `join` et `append`,
  où elle se propage aussi, ni de `strlength`, qui rend `NaN`.
  `char(<missing>)` est refusé, et `cellstr` de même ; `jsonencode`
  l'écrit `null`. Le format MAT de niveau 5 ne sait pas la noter : elle
  s'y enregistre comme une chaîne vide.
- **Conversions entre texte et nombres** : `string(x)` écrit un nombre
  comme `num2str`, un tableau entier à la précision du plus grand ; la
  page ne montre pas de complexe, écrit `1+2i`. `double("0xFF")` vaut
  `NaN`, la page ne citant pas la notation hexadécimale.
- **`dictionary`** : des clés données dans une cellule font un
  dictionnaire à clés `cell`. Les clés et les valeurs doivent avoir le
  même nombre d'éléments, sauf une valeur seule. Une clé qui ne se
  convertit pas dans le type des clés est une erreur, comme une clé
  absente donnée à `remove`. Les textes et les identifiants des erreurs
  ne sont pas dans les pages. Un objet « handle » rangé comme valeur
  reste le même objet, lu seul ou avec d'autres.
- **`arrayfun`, `cellfun`** sans `'UniformOutput'` : des résultats de
  classes différentes sont une erreur, comme le dit la page, qui n'en
  donne pas le texte ; des cellules d'un élément se concatènent, « array
  of any data type ». Sans sortie demandée (`arrayfun(@(x) disp(x), 1:3)`),
  la fonction peut n'en rendre aucune : la page ne le dit pas.
- **`textscan`** suit les exemples de sa page. Elle ne dit pas ce que
  `%d` fait d'un nombre à virgule (arrondi, comme `int32`), ni si les
  blancs qui suivent un champ `%s` borné par un délimiteur sont gardés
  (ils le sont). La page ne promet les champs vides qu'à la dernière
  ligne incomplète qui finit par un saut de ligne ; avec un délimiteur,
  MatLibre complète aussi une ligne trop courte au milieu du fichier, au
  lieu de prendre ses champs à la suivante. `%*[^\n]` ne passe pas à la
  ligne suivante quand il ne reste rien à sauter.
- **`str2double`** ôte les virgules placées après un chiffre, où
  qu'elles soient : la page n'en parle que comme séparateur de milliers,
  sans dire ce que vaut `'3,14'` (314 ici). `readtable`, `readmatrix`,
  `readcell` et `importdata` laissent en texte une case à virgule.
- **`fread`** complète par des zéros la dernière colonne d'une taille
  `[m n]` que le fichier ne remplit pas ; la page n'en parle pas. Les
  précisions en bits (`'ubit4'`) manquent.
- **Texte et Unicode** : un `char` range des unités UTF-16, comme le dit la
  page `char` (« MATLAB stores all characters as Unicode characters using
  the UTF-16 encoding »), et tout compte ou toute position compte ces
  unités (« counts the number of code units in text », `strlength`) :
  `numel('été')` vaut 3, un émoji 2. Une moitié d'émoji isolée se garde et
  s'écrit `�` à l'écran et dans un fichier. `fread(fid, n, 'char')` rend au
  plus `n` unités : l'autre moitié d'un émoji coupé ouvre la lecture
  suivante. `upper` et `lower` d'un `char`
  s'arrêtent au Latin-1, celui de Windows (« Š », « Œ », « Ž » et « Ÿ » en
  plus d'ISO 8859-1) sur toutes les machines ; d'une `string`, ils suivent
  Unicode. Ces pages ont été lues par extraits, et se taisent sur ce qui
  suit, où MatLibre choisit : `reverse` garde entier un caractère de deux
  unités ; `isstrprop(…, 'punct')` compte les signes ASCII (`+`, `<`, `$`)
  et la ponctuation d'Unicode, non ses autres symboles ; les chaînes se
  trient par point de code, l'ordre UTF-16 n'en différant qu'au-delà de
  U+FFFF ; `writeline` et `write(…, 'char')` d'une liaison envoient le code
  de chaque caractère sur un octet (« the data type is converted to uint8 »),
  sans passer par UTF-8 : `unicode2native` donne ces octets-là. `codegen`
  refuse un littéral accentué : « The code generator represents characters
  in an 8-bit codeset that the locale setting determines ».
- **Anciens `.mat`** : MatLibre y rangeait les octets UTF-8 des textes, un
  par élément. Un fichier dont l'en-tête dit `Platform: MATLIBRE,` se relit
  ainsi ; un fichier d'aujourd'hui dit `MATLIBRE-UTF16` et range, comme
  MATLAB, des unités UTF-16. Un ancien MatLibre lit mal les accents du
  nouveau.
- **Encodages** : `fopen`, `fileread`, `unicode2native` et `native2unicode`
  connaissent UTF-8, ISO-8859-1 et US-ASCII ; un autre (`'Shift_JIS'`,
  `'windows-1252'`) est refusé par son nom. La page de `fopen` dit que la
  lecture devine l'encodage quand on ne le donne pas : MatLibre lit de
  l'UTF-8, et un octet qui n'en est pas vaut le caractère de ce code, ce
  qui rend juste un fichier Latin-1.
- **`matlab.lang.makeValidName`** efface les blancs et met en capitale la
  minuscule qui suit (`'mon nom'` devient `monNom`), remplace chaque
  caractère interdit selon `ReplacementStyle`, et rend l'indicateur des
  noms modifiés. La page ne parle pas des mots réservés : `'end'` devient
  `xEnd`, comme dans GNU Octave. Un nom est coupé à 63 caractères
  (`namelengthmax`), la limite d'avant R2025a.
- **`struct`** avec des cellules : le résultat a les dimensions de la
  cellule qui n'a pas un seul élément, et deux de dimensions différentes
  sont refusées ; la page ne donne ni le texte de ce refus, ni le sort
  d'une cellule vide autre que `{}` (`cell(0,3)` donne ici `0×3`).
- **Poignées de méthodes.** `@obj.methode` est
  `@(varargin)obj.methode(varargin{:})`, `@methode` un nom qui attend son
  objet, et la poignée d'un nom introuvable se crée, l'erreur venant à
  l'appel. Les pages donnent ces formes sans en dire le détail, et « Create
  Function Handle » écrit même que la fonction doit exister à la création ;
  ce que fait MATLAB vient de deux fils de MATLAB Answers (2179402 et
  2172407), exécution à l'appui. Comme lui, `@s.obj.methode`, à deux
  niveaux, se crée et échoue à l'appel. Une poignée écrite dans une classe
  garde le droit d'en appeler les méthodes privées, même par leur seul nom
  (`@secret`) : aucune page n'en parle.
- **`functions(f)`** ne rend pas le champ `workspace` d'une fonction
  anonyme. La capture elle-même suit MATLAB : seules les variables que le
  corps cite sont retenues, à leur valeur du moment, et lues sans copie
  à chaque appel.
- **Débogueur.** `dbstop if naninf` et `if unsuppressed output` sont
  refusés (`MatLibre:dbstop:condition`), comme un point d'arrêt dans une
  fonction anonyme (`at 1@2`). À la fin d'une fonction, `dbstep` s'arrête
  chez l'appelant, sans l'arrêt « End of function ». Ce que les pages
  taisent : une condition de point d'arrêt fautive arrête l'exécution, et
  dit pourquoi ; `dbstop` d'un fichier introuvable passe si une ligne est
  donnée, et échoue sinon ; `dbclear in f>locale` et `dbstatus f>locale`
  ne visent que les points de la fonction locale ; les lignes d'un texte passé à `eval` ne sont
  pas des lignes du fichier, et aucun point d'arrêt n'y tombe ;
  `dbstatus` rend `{}` pour l'`identifier` d'une condition posée sans
  identifiant ; à une invite « K>> », ce que l'on lance ne s'arrête pas
  aux points d'arrêt. `dbquit`, Ctrl-C et `exit` pendant qu'une méthode
  `delete` s'exécute d'elle-même laissent les autres objets se détruire,
  puis arrêtent le programme.
- **La syntaxe de commande** : la page « Choose Command Syntax or Function
  Syntax » dit qu'un blanc sépare deux arguments et que l'apostrophe les
  groupe ; les exemples de MATLAB Coder montrent qu'une virgule entre
  accolades ne finit pas la commande (`codegen foo2 -args {0, ones(3,5)}`,
  `codegen f -args {0,coder.typeof('a')}`). MatLibre en fait une règle,
  que les pages ne disent pas : un groupe fermé entre parenthèses,
  crochets ou accolades est un seul argument, tel qu'il est écrit,
  virgules, blancs et apostrophes compris.
- **Les puissances à exposant signé** (`^-`, `^+`, `^~`) viennent, sur la
  page « Operator Precedence », un rang sous la puissance et la
  transposition : `a^-b'` est donc `a^-(b')`, quand `a^b'` est `(a^b)'`.
  Mêlées à d'autres puissances, elles suivent ce que les développeurs de
  MathWorks répondent à la question 2130776 de MATLAB Answers et les
  valeurs qu'elle montre : le dernier opérateur s'applique en dernier, et
  avant lui les `^-` s'emboîtent vers la droite. `2^-1^-2` vaut 4, et
  `2^-1^-2^3` vaut 0,125. La page annonce que MATLAB refusera un jour ces
  formes sans parenthèses ; MatLibre les accepte. Une transposition après
  une telle suite (`a^-b^c'`) n'est décrite nulle part : elle porte ici
  sur la dernière puissance, donc sur toute la suite.
- **L'indexation enchaînée** : la page « Indexing into Function Call
  Results » dit que `foo(arg)(2)` et `foo(arg){2}` ne sont pas acceptés,
  seul `foo(arg).prop` l'étant ; MatLibre accepte les trois, et de même
  `a'(1)`, dont la page ne parle pas. Un programme écrit ainsi ne
  tournerait pas dans MATLAB.
- **`run`** exécute aussi un fichier de fonction, sans argument, et ne
  figure pas dans la pile (`dbstack`, `MException.stack`), où le script,
  lui, a son cadre : la page n'en dit rien. Si le script change de dossier,
  on y reste après lui, comme le dit la page.
- **La limite de récursion** vaut 500 appels au départ, et
  `set(0,'RecursionLimit',N)` la change. La page actuelle des propriétés
  de la racine ne cite plus `RecursionLimit` : celle de MATLAB 6, lue
  dans une copie universitaire, la décrit (« Number of nested M-file
  calls »), et la valeur de départ, le message et la limite propre à
  chaque ouvrier viennent de réponses de MATLAB Answers (137810, 1953419,
  120826). Du message, MatLibre ne
  reprend pas la dernière phrase, qui prévient que dépasser la pile peut
  faire tomber le programme : il ne tombe pas. Une valeur qui n'est pas
  un entier positif est refusée, et `get(0)` ne montre pas la propriété :
  deux choix d'ici. Tout appel compte : fonction, fonction anonyme,
  script, constructeur, valeur par défaut, `evalin`. Quand la pile du
  programme manque avant (une limite relevée au-delà de quelques milliers
  d'appels, des `eval` imbriqués, que la limite ne compte pas), MatLibre
  lève la même erreur, `MATLAB:recursionLimit`,
  avec son propre texte (« Out of program stack at recursion depth N:
  the recursion stops here instead of crashing MatLibre. ») au lieu de
  tomber ; ce que fait MATLAB dans ce cas n'est pas documenté.
- **`timeseries` à un seul instant** : la page dit où est le temps à deux
  dimensions et à trois, non ce qu'est une matrice donnée avec un seul
  instant. Le nombre d'échantillons étant celui des instants, la matrice
  est ici cet unique échantillon.

### Bureau

- **App Designer et GUIDE** : la construction d'interfaces à la souris.
  Les composants, eux, se posent par programme : `uicontrol` et ses
  panneaux dans une figure, `uifigure` et les siens dans une fenêtre
  d'application (deux sections plus bas).
- **Éditeur de variables** (`openvar`, double-clic) : matrices, chaînes,
  cellules, structures, tables et tableaux de structures s'éditent, chaque
  geste devenant une ligne de MATLAB dans la fenêtre de commandes. Les
  pages ne disent pas le nom d'une variable neuve (`unnamed`, `unnamed1`…
  ici), ni celui d'une copie (`xCopy`), ni comment se tape un texte : dans
  un tableau de chaînes, tel quel ; dans une cellule ou un champ, entre
  guillemets, comme une expression. Transposer écrit `A = A.'`, qui ne
  conjugue pas. Manquent le tri d'une table par son en-tête, le
  déplacement et le renommage de ses variables à la souris, et le choix du
  format des nombres. Un tableau de plus de cinq millions de nombres, ou de
  200 000 cellules, ne se montre pas.
- **Espace de travail** : la page de MATLAB ne donne ni la liste des
  statistiques, ni ce qu'elles font des `NaN` par défaut. Elles suivent ici
  les fonctions du même nom : `min` et `max` passent les `NaN`, `mean`,
  `median`, `var` et `std` rendent `NaN`, sauf si l'on coche « Ignorer les
  NaN ». Au-delà de 500 000 éléments, elles ne se calculent pas.
- **Fichiers modifiés ailleurs** : un fichier ouvert sans modification en
  attente se recharge de lui-même (« Reload unedited files that have been
  externally modified »), et l'option se décoche dans le menu Fichier. La
  page ne dit pas ce que fait MATLAB quand l'éditeur a aussi des
  modifications : MatLibre demande, tout de suite et avant d'écraser.
- **Scripts neufs** : `Untitled.m`, le nom de la page d'`edit` ; les
  suivants, dont elle ne parle pas, sont `Untitled2.m`, `Untitled3.m`…
- **`whos`** : les octets suivent les exemples des pages — 120 octets par
  cellule ou champ d'élément, plus les données. Ceux d'une chaîne, d'une
  table ou d'une poignée de fonction n'y sont pas écrits, ni le reste de
  43 octets de leurs exemples de structures, qui n'est pas compté. Un objet
  handle compte 8 octets, sa mémoire n'étant pas comprise.
- **Outils interactifs des figures** : le zoom, le déplacement et la
  rotation 3D à la souris sont là (barre d'outils de la figure, molette,
  glisser, double-clic) ; manquent le curseur de données et la brosse, et
  le zoom d'un axe en perspective.
- **Comparaison de fichiers** (`visdiff`), **analyse de code**
  (`checkcode`, l'analyseur qui souligne dans l'éditeur).
- **Simulation pas à pas dans l'éditeur Simulink** : « Simuler »,
  « Pause », « Pas suivant » et « Arrêter » sont là, l'instant simulé dans
  la barre d'état, et les étiquettes de valeur sur les fils (Port Value
  Display). C'est une seule simulation, suspendue entre deux morceaux : son
  résultat est celui de `sim`, au bit près. Quand on simule en continu, un
  morceau vaut un vingtième de la durée, et mille pas au plus : la pause
  demandée tombe à la fin du morceau, là où Simulink s'arrête à la fin du
  pas en cours. En pause, StopTime se change et la simulation continue (un
  MaxStep `'auto'` reste celui du départ : les pages lues ne disent pas
  s'il se recalcule) ;
  toute autre modification du modèle l'arrête, alors que Simulink laisse
  régler en route certains paramètres de blocs, et refuse d'y changer la
  structure. Manquent le retour en arrière (Step Back), le pas bloc par
  bloc (Step Over, Step In), le réglage du nombre de pas par avancée, les
  points d'arrêt sur un signal, les rappels PauseFcn et ContinueFcn, la
  mise à jour des Scopes pendant la simulation (ils se tracent à la fin),
  et la valeur à la sortie d'un sous-système, que l'étiquette dit
  « inaccessible ». À pas variable, la page
  `stepping-through-a-simulation` ne dit pas ce qu'est « one time step » ;
  « Pas suivant » avance ici d'un pas majeur du solveur, les étiquettes ne
  montrant que ceux-là.
  Pendant un arrêt du débogueur, les gestes de l'éditeur attendent la
  reprise. Corriger dans l'éditeur une annotation en texte riche en ôte la
  mise en forme : elle devient du texte simple.
- **Annotations d'un sous-système déplié** : la page d'`expandSubsystem` ne
  dit pas ce que deviennent celles du dedans. Elles sont gardées, dans leur
  disposition, centrées sur la place du sous-système. L'aire que Simulink
  trace autour du contenu déplié (`'CreateArea'`, `'on'` par défaut) n'est
  pas tracée. Les pages ne disent pas non plus si le numéro d'une annotation
  effacée resert : ici, jamais, sa poignée ne désigne plus rien.

- **Points de fonctionnement** (`operpoint`, `operspec`, `findop`,
  `linearize` autour d'un point) : les pages de Simulink Control Design
  sont suivies. Ce qui diffère, ou qu'elles ne disent pas :
  - les états d'un point se rangent dans l'ordre alphabétique de leurs
    chemins ; les pages montrent leurs exemples dans cet ordre sans en
    donner la règle. Ceux d'un modèle linéarisé gardent l'ordre des blocs
    du modèle, et `StateOrder` en impose un autre ;
  - les spécifications d'un intégrateur borné partent de ses bornes, comme
    la cuve de la page (`Min` vaut 0) ;
  - les algorithmes de `OptimizerType` sont ceux de `fmincon`, `fminunc`,
    `lsqnonlin` et `fminsearch` de MatLibre ; ceux en `-proj` rendent le
    même point que les autres, et le nombre d'itérations du rapport n'est
    pas celui de MATLAB ;
  - `findop` avec une grille de paramètres rend un tableau de points ;
    `linearize`, lui, refuse plusieurs points ou plusieurs valeurs
    (`Simulink:Linearize:ModelArrayUnsupported`) : MatLibre n'a pas de
    tableaux de modèles ;
  - ne sont pas faits : le régime périodique, la substitution de blocs,
    `getlinio` et `setlinio` ; un réglage d'`OptimizationOptions` que les
    solveurs de MatLibre n'ont pas reste sans effet ;
  - n'ont pas de place dans un point, comme sur la page, les états de
    Memory, de Backlash et de Stateflow ; ni, ici, ceux d'un retard à
    longueur variable ou à remise externe.
- **Signaux de taille variable** : Switch, Multiport Switch, Manual Switch,
  Selector à indices de début et de fin lus sur un port, MATLAB Function,
  From Workspace, entrée du modèle et S-fonction de niveau 2 en rendent ;
  les blocs que leur fiche donne pour capables de les lire les suivent, les
  autres les refusent en se nommant. Ce qui diffère de Simulink, ou que ses
  pages ne disent pas :
  - la taille maximale d'une sortie de MATLAB Function se dit par un
    réglage du bloc, `VariableSizeOutputs` (`{'y', [5 1]}`), qui n'est qu'à
    MatLibre : dans MATLAB, elle se règle sur la donnée
    (`Props.Array.IsDynamic`, par `Stateflow.EMChart`), que MatLibre n'a
    pas ;
  - un sous-système qui ne relit les tailles qu'à son activation
    (`PropagateVarSize`), et dont une entrée change de taille pendant qu'il
    est actif : une erreur. La page dit que les tailles ne peuvent changer
    qu'à l'activation, sans dire ce qui arrive sinon ;
  - ses retards se remettent à leur condition initiale à chaque reprise,
    même `StatesWhenEnabling` à `held` ; la page l'écrit de
    l'initialisation ;
  - un scalaire et un vecteur de taille variable d'un élément s'étendent
    l'un comme l'autre dans une somme ou un produit ;
  - `SaveFormat` à `Array`, demandé, est refusé. MatLibre part de ce format
    là où Simulink part de `Dataset` : quand il n'a pas été demandé, la
    matrice est complétée de NaN ;
  - To Workspace en `Timeseries` rend de même un tableau complété de NaN, et
    une entrée du modèle lit la structure à `valueDimensions` que lit From
    Workspace : les pages n'en parlent pas ;
  - un signal vide : la page dit que Simulink en accepte et que la plupart des
    opérations par élément s'y prêtent, sans rien dire d'un MinMax à une
    entrée. Il n'a pas d'élément à rendre : une erreur, qui nomme le bloc ;
  - au-delà de la taille du moment, une énumération se complète de son membre
    par défaut, un entier de zéros, un booléen de `false` ;
  - les blocs qui ne les lisent que voie par voie (Discrete Filter,
    Discrete Transfer Fcn) ou sans borne (Data Store Read et Write) les
    refusent, ainsi que le programme qu'engendre
    `matlibre_sl_programme`.
- **Période d'une boucle d'héritiers** (Sum et Delay, tous deux à -1) :
  la page dit que la période se propage vers l'avant, puis vers l'arrière,
  puis par des règles qu'elle ne détaille pas. Une boucle prend ici la plus
  rapide des périodes discrètes qui l'alimentent.
- **Période d'un Inport de sous-système** (`SampleTime`) : la page la donne
  pour « the discrete interval between sample time hits », sans dire ce qui
  arrive quand le signal reçu en a une autre. Le signal ne passe ici qu'aux
  instants du port, et se tient entre deux.
- **Inspecteur de données** (`Simulink.sdi`) : les passages, les signaux, les
  tracés, les curseurs, l'archivage et la comparaison sont là, en console
  comme au bureau. Manquent :
  - les fichiers `.mldatx` et `.xlsx` : seul le `.mat` s'importe et
    s'exporte, et `save`, `load`, `saveResult`, `report` et `snapshot`
    n'existent pas ;
  - les visualisations autres que la courbe en fonction du temps, la reprise
    dans le temps (« replay ») et la lecture pendant que la simulation
    tourne : le passage paraît à la fin, ou à la pause ;
  - les états, les mémoires partagées et les signaux de taille variable
    d'une simulation ; les signaux de texte ; la comparaison d'`int64` et
    d'`uint64` (issue `Unsupported`) ;
  - ce qu'enregistre un `parfor` : ses ouvriers ont leur propre dépôt.

  Ce que les pages ne disent pas, et la lecture retenue :
  - une sortie va à l'inspecteur quand `SaveFormat` est `Dataset` ou n'a pas
    été demandé, puisque MatLibre part alors de `Array` là où Simulink part
    de `Dataset` ; un autre format n'y va que d'une simulation de l'éditeur,
    avec `InspectSignalLogs` à `'on'` ;
  - une simulation qui échoue, ou qui ne journalise rien, ne laisse pas de
    passage ; seuls les passages d'une simulation s'archivent ;
  - l'écart est le signal comparé moins la référence, les bornes d'une
    tolérance en font partie, et deux NaN au même instant sont égaux ;
  - à un instant répété, la dernière valeur compte ;
  - après `StopOnFirstMismatch`, un signal sans pendant arrête la comparaison
    avant les autres ;
  - `RunIndex` et le numéro du nom comptent les passages créés depuis le
    début, ou depuis `clear` : quand l'archive se vide de ses plus anciens
    passages, le numéro continue. Le second résultat de `createRun` et de
    `copyRun` est le rang du moment, celui de `getRunIDByIndex` ;
  - d'un fichier de plusieurs passages, chacun garde son nom, et prend celui
    qu'on donne à `createRun` s'il n'en a pas ;
  - une partie, réelle ou imaginaire, d'un signal complexe suit les
    tolérances du signal tant qu'elle n'a pas les siennes ;
  - replier un signal dont un canal a été supprimé fait un vecteur des
    canaux qui restent ; un signal supprimé pendant une pause ne revient pas
    à la reprise ;
  - la page de `Signal` montre 1 comme valeur de départ de `DisplayOffset`,
    ce qui décalerait tout tracé : elle est ici de 0 ;
  - `clear` avec l'option `Export` ne change rien, et `setSubPlotLayout`
    n'accepte qu'un onglet ;
  - `ModelVersion` est vide, et des durées d'une simulation seule la durée
    totale est donnée.
- **Masques de Simulink** (`Simulink.Mask`, `Simulink.MaskParameter`, les
  réglages `Mask…` de `get_param` et `set_param`) : les paramètres et leurs
  types, le code d'initialisation, l'icône et la boîte de réglage sont là.
  Manquent la disposition de la boîte (`addDialogControl` et les classes
  `Simulink.dialog`), les contraintes, les identifiants de ports,
  `getWorkspace`, et les rappels des paramètres (`Callback`,
  `MaskCallbacks`), gardés et écrits mais jamais exécutés. Une icône ne
  prend ni les commandes d'une fonction anonyme, comme dans Simulink, ni
  une image `.svg`. Ce que les pages ne disent pas, ou disent de deux
  façons :
  - la page `mask-parameters` et celle de la classe n'ont pas toujours le
    même défaut ; ceux d'ici sont `MaskIconFrame` `'on'`,
    `MaskRunInitForIconRedraw` `'off'` et une valeur vide pour un paramètre
    neuf ;
  - un menu évalué vaut le rang de son choix : aucune page lue ne l'écrit,
    leurs exemples le supposent. Une case vaut 0 ou 1 ;
  - un paramètre dont une variable manque vaut `[]` quand on dessine le
    bloc, et arrête la simulation. Une seule page le dit, à propos des
    blocs de bibliothèque ;
  - un code d'initialisation qui ne fait que calculer s'exécute à la
    simulation et au dessin de l'icône ; un code qui change son bloc
    (`set_param`, `add_block`…) s'exécute aussi dès qu'il change, ou qu'un
    paramètre du masque change. Dans un bloc de bibliothèque, il est refusé
    sans `MaskSelfModifiable` (`Simulink:Masks:NotSelfModifiable`, la page
    ne donnant pas l'erreur). Un code qui appelle une fonction de
    l'utilisateur, ou `eval`, est tenu pour un code qui change son bloc : on
    ne peut le savoir sans l'exécuter ;
  - dans `MaskValueString`, la barre d'une valeur s'écrit `\|` : aucune page
    lue ne dit comment la distinguer de celle qui sépare les valeurs ;
  - `'pixels'` compte l'origine en bas à gauche, comme les deux autres
    unités ; une unité du schéma en vaut quarante ;
  - `droots` écrit `s` quand on ne lui donne pas de variable ;
  - une image donnée par un nom se place à sa taille, réduite si elle
    déborde du bloc ; `MaskIconRotate` `'port'` tourne le dessin, ses
    textes restant à l'endroit, et `MaskPortRotate` est gardé sans effet ;
  - le format des masques dans un `.slx` n'est pas décrit : MatLibre lit et
    écrit celui que portent les fichiers de Simulink, et passe ce qu'il n'y
    connaît pas. Le masque d'un `.mdl` récent (`MaskObject`) n'est pas lu.
- **L'éditeur de masque** du bureau (Ctrl+M, ou le menu du bloc) suit la page
  `mask-editor-overview` : la palette, la liste des paramètres, leurs
  propriétés, le code, l'icône et ses options, la documentation, et les
  boutons qui enregistrent, montrent la boîte et suppriment le masque. Il n'a
  de la palette que les contrôles de paramètre : ni conteneurs, ni textes et
  images, ni boutons et liens, ni table (`Simulink.dialog` manque). Manquent
  aussi le volet des contraintes, l'ouverture sur plusieurs blocs à la fois
  et la disposition (`Layout`). Ce que la page ne dit pas :
  - un masque dont le code d'initialisation ou une valeur ne s'évalue pas
    s'enregistre quand même, et l'éditeur montre l'erreur ; un nom de
    paramètre invalide ou pris deux fois l'empêche ;
  - un paramètre ne prend pas le nom d'un paramètre du bloc : les pages le
    disent (« must not match the built-in parameter name »), sans donner
    l'erreur ni parler de la casse. MatLibre compare le nom exact, aux noms
    que rend `ObjectParameters` et à ceux des réglages `Mask…` ;
  - un paramètre promu dont le bloc n'a pas la cible est refusé ; un
    paramètre qu'on promeut, ou dont on change la cible, reprend la valeur
    qu'a le bloc ;
  - « Essayer le code » n'est pas dans l'éditeur de Simulink. Un code qui
    peut changer le modèle n'y est pas exécuté : seules les valeurs le sont,
    et l'éditeur le dit ;
  - un bloc renommé garde son éditeur ouvert. MatLibre le reconnaît à son
    rang, son type et sa place dans le schéma ;
  - l'aperçu de l'icône montre celle du masque enregistré ;
  - fermer l'éditeur, ou quitter, avec des changements non enregistrés
    demande confirmation ;
  - un seul éditeur de masque est ouvert à la fois ;
  - un paramètre neuf s'appelle `Parameter1`, `Parameter2`…, comme avec
    `addParameter`.

### Interfaces dans les figures

`uicontrol`, `uipanel`, `uibuttongroup`, leurs rappels, `gcbo`, `gcbf`,
`guidata`, `guihandles`, `findobj`, `uiwait`, `uiresume`, `waitfor` et
les boîtes standard suivent les pages de MathWorks (R2026b). Ce qui
diffère, ou que ces pages ne disent pas :

- **Sans bureau** (console, script en lot), aucune fenêtre ne montre les
  contrôles : ils existent et se règlent par programme, et
  `matlibre_declencher_controle(h)` simule le geste de l'utilisateur.
  Les pages de `uiwait`, `uiresume`, `waitfor`, `drawnow` et `pause` ne
  disent rien de ce cas. `uiwait` sans délai et `waitfor` qui devrait
  attendre avertissent (`MatLibre:uiwait:NoDisplay`,
  `MatLibre:waitfor:NoDisplay`) et rendent la main ; avec un délai,
  `uiwait` attend ce délai. `uiwait` d'une boîte standard
  (`uiwait(msgbox(...))`) rend la main sans avertir.
- **Boîtes standard sans bureau** : `msgbox`, `errordlg`, `warndlg` et
  `helpdlg` rendent leur figure et écrivent titre et message sur la
  sortie, pour qu'un message d'erreur ne se perde pas. `questdlg`,
  `inputdlg`, `listdlg`, `uigetfile`, `uiputfile` et `uigetdir` posent
  leur question au clavier si l'entrée est un terminal, et lèvent
  `MatLibre:dialog:NoDisplay` sinon, plutôt que de rendre une réponse que
  personne n'a donnée. Les pages de MathWorks ne disent rien de ce cas.
- **Quand les rappels s'exécutent** : un geste fait pendant un calcul
  attend le prochain `drawnow`, `pause`, `uiwait`, `waitfor`,
  ou la fin de la commande, comme le disent les pages de `drawnow` et de
  `pause`. `Interruptible` et `BusyAction` se lisent et s'écrivent, sans
  effet : les rappels passent un à un, dans l'ordre.
- **Données d'événement** : un `Callback` reçoit un objet
  `matlab.ui.eventdata.ActionData` (`Source`, `EventName` 'Action') ; la
  page de cette classe n'a pas pu être lue (404), le nom est à vérifier.
  `SelectionChangedFcn` reçoit `OldValue`, `NewValue`, `Source` et
  `EventName`, comme le dit la page de `uibuttongroup`.
- **Message d'un rappel en erreur** : le rapport de l'erreur, puis
  « Error while evaluating UIControl Callback. » (et « ButtonGroup
  SelectionChangedFcn », « Figure CloseRequestFcn »). Aucune page de la
  documentation ne montre ce texte ; il est repris de messages rapportés
  par des utilisateurs, le point final non vérifié.
- **Défauts que les pages ne donnent pas**, choisis : `BackgroundColor`
  [0.94 0.94 0.94], `ForegroundColor` noir, `FontSize` 8 (« dépend du
  système »), `FontName` vide ; `uipanel` et `uibuttongroup` en
  `'normalized'`, `Position` [0 0 1 1]. `Extent` est approché (0,6 fois
  la taille de la police par caractère) : le fil de calcul ne mesure pas
  les polices. Les unités `'characters'` valent 5 sur 13 pixels.
- **Une `Value` hors de [Min, Max]** est gardée telle quelle ; le curseur
  la montre bornée. MATLAB avertit et ne dessine pas le contrôle, d'après
  des témoignages non vérifiés dans sa documentation.
- **Le texte d'un champ multiligne** (Max-Min > 1) se rend en cellule
  colonne quand il a plusieurs lignes ; la forme de MATLAB n'a pas été
  vérifiée.
- **`MenuBar` et `ToolBar`** se lisent 'figure' et 'auto' par défaut :
  la fenêtre de MatLibre a son menu et sa barre. La page R2026b donne
  'none' (figures ancrées dans un conteneur, que MatLibre n'a pas).
  'none' retire menu et barres (les boîtes standard). Une figure à
  contrôles garde sa barre d'outils (`ToolBar` 'auto' la retirait dans
  MATLAB d'après des témoignages anciens, non vérifiés).
- **Absents** : `KeyPressFcn`, `ButtonDownFcn` et `WindowButtonDownFcn`
  (acceptés, jamais appelés), `CreateFcn` (accepté, non lancé), l'icône `'custom'` de
  `msgbox` (acceptée, non dessinée), `WindowStyle` 'modal' d'une boîte
  (non modale à l'écran). Le SVG et `print` ne dessinent pas les
  contrôles.
- **`get`** d'une propriété inconnue d'une figure ou d'un axe rend `[]`
  au lieu d'une erreur (comportement antérieur) : `findobj(...,
  '-property', P)` peut y répondre vrai à tort.
- **`uigetfile` et `uiputfile`** rendent un dossier terminé par le
  séparateur ; la page le laisse entendre (`fullfile(location, file)`)
  sans le dire.

### Applications : `uifigure` et ses composants

`uifigure`, `uibutton` (et `'state'`), `uilabel`, `uieditfield` (texte et
`'numeric'`), `uicheckbox`, `uidropdown`, `uilistbox`, `uislider`,
`uispinner`, `uitextarea`, `uiswitch`, `uibuttongroup` avec `uiradiobutton`
et `uitogglebutton`, `uigridlayout`, `uipanel`, `uitabgroup`, `uitab`,
`uiaxes`, `uigauge`, `uilamp`, `uitable`, `uitree` (et `'checkbox'`),
`uitreenode`, `expand`, `collapse`, `move`, `uidatepicker`, `uicolorpicker`,
`focus`, `uiknob`,
`uimenu`, `uicontextmenu`, `open`, `uiimage`, `uihyperlink`, `uitoolbar`,
`uipushtool`, `uitoggletool`, `uialert`, `uiconfirm` et `uiprogressdlg`
suivent les pages de MathWorks (R2026b). Ce qui diffère, ou que ces pages ne disent pas :

- **Sans bureau**, les composants gardent leur état, une grille se range,
  et `matlibre_declencher_controle(h, valeur)` simule le geste de
  l'utilisateur (`'changing'` en troisième argument pour un geste en
  cours ; sur la fenêtre, le rang du bouton pour répondre à une boîte).
  `uialert` ne bloque pas ; `uiconfirm` qui devrait rendre une réponse
  lève `MatLibre:dialog:NoDisplay`.
- **Défauts que les pages ne donnent pas**, choisis : la `Position` d'un
  groupe d'onglets, d'un tableau et d'un groupe de boutons (celle d'un
  panneau, 260 × 221) ; les couleurs, celles du thème clair.
- **`Items`** se rend en cellule ligne, quelle que soit la forme donnée.
- **Grille** : un composant posé dans une grille pleine y ajoute une ligne
  de hauteur `'1x'`. Un composant étalé sur plusieurs lignes ou colonnes
  ne compte pas dans la taille d'une ligne ou colonne `'fit'`. Un texte y
  est mesuré avec les largeurs d'Helvetica, non avec la police de l'écran.
- **Un curseur dans une grille** : `Position` est la case entière. Hors
  d'une grille, c'est la piste sans ses graduations, comme le dit la page ;
  celle d'un interrupteur est son corps, sans ses textes.
- **Toupie** : `ValueChangedFcn` se lance quand on valide par Entrée ou
  quand on quitte le champ, flèches comprises, à la lettre de sa page
  (« when the user changes focus or presses the Enter key »).
- **Un seul bouton radio** dans son groupe reste choisi.
- **`close all`** laisse les fenêtres d'`uifigure`, dont la poignée est
  cachée ; `close all force` les ferme (« closes all figures »).
- **`findobj`** ne trouve ni une `uifigure` ni ce qu'elle contient, même
  quand on lui passe la fenêtre : la page dit, sans exception, que l'objet
  dont `HandleVisibility` vaut `'off'` n'est pas rendu, ni ses descendants.
  `findall` les rend.
- **Taille de la fenêtre** : l'agrandir à la main change `Position`, la
  grille et, si `AutoResizeChildren` vaut `'off'`, lance `SizeChangedFcn`.
  La déplacer ne change pas `Position`. `AutoResizeChildren` `'on'` ne
  redimensionne pas les composants posés sans grille (la page dit que
  certains ne bougent pas, sans dire comment les autres suivent) ; le
  `SizeChangedFcn` d'un panneau ou d'un onglet n'est pas appelé. Une
  figure ordinaire garde sa `Position` quand on la redimensionne.
- **Bornes exclues** : quand `Limits` change, « the lowest value within the
  new range » est, borne exclue, le nombre flottant le plus proche d'elle.
- **`uiconfirm`** rend la réponse d'annulation (`CancelOption`) quand on
  ferme la fenêtre pendant la question ; la page ne le dit pas.
- **`uiprogressdlg`** — sa page se tait sur ce qui suit :
  - ce qu'on écrit dans la boîte se voit sans `drawnow`, et
    `CancelRequested` voit le clic, comme dans ses exemples, qui n'appellent
    pas `drawnow` dans leur boucle ; aucun rappel ne s'exécute pour autant ;
  - sans bureau, le titre et le message du départ s'écrivent une fois dans
    la console, et personne ne peut annuler ;
  - Échap et Entrée pressent le bouton d'annulation, qui se grise ensuite ;
  - le pourcentage est tronqué (« 100% » seulement quand tout est fait), et
    caché quand la barre est indéterminée ;
  - un fichier d'icône introuvable est refusé.
- **Appuyer sans rien changer** sur un curseur ou un bouton rotatif ne
  lance pas `ValueChangingFcn` ; revenir à la valeur de départ sans lâcher
  le lance. Leurs pages ne parlent pas de ces deux cas.
- **Un rappel plus lent que la souris** : `ValueChangingFcn` reçoit alors la
  dernière valeur du curseur, non toutes celles qu'il a traversées.
- **`uitable`** :
  - les flèches d'un en-tête trient en croissant, puis en décroissant, puis
    rendent l'ordre de `Data` ; une autre colonne repart en croissant. Un clic
    à côté des flèches choisit la colonne. La page dit que les flèches
    paraissent sous la souris, non ce que fait chaque clic ;
  - le tri est celui de `sort` : à égalité, les lignes gardent leur ordre ;
    une cellule se trie si elle n'a que des nombres, ou que des textes, et
    `[]` y compte pour `NaN`. Une variable de table à plusieurs colonnes ne
    se trie pas ;
  - une correction dans la colonne triée laisse la ligne où elle est (si la
    colonne n'est plus d'une seule sorte, ses flèches rendent l'ordre de
    `Data`, puis s'en vont), et
    écrire `Data` par programme défait le tri et les déplacements : la page
    ne parle d'aucun des deux ;
  - un nom suit sa ligne ou sa colonne ; avec `'numbered'`, les numéros
    disent la place à l'écran, et `DisplayRowName` et `DisplayColumnName`
    valent `'numbered'` ;
  - tirer un en-tête ne change pas la sélection ;
  - `ColumnFormat` `'numeric'` sur un texte montre ce texte à droite ; la
    page dit « NaN » à un endroit et « displays the value right-justified,
    as if it is a number » à un autre ;
  - dans une cellule, le format de la colonne dit le type qu'une correction
    écrit (`'char'` : un texte, `'numeric'` : un nombre, un menu : le texte
    de l'élément) ; sans format, c'est le type de la valeur remplacée ;
  - un texte tapé dans une matrice d'entiers se refuse (`Error`, et la case
    revient) : la page ne parle de `NaN` que pour les nombres en général ;
  - une saisie qui ne change rien ne lance pas de rappel ;
    `CellEditCallback` passe avant `DisplayDataChangedFcn`, et
    `SelectionChangedFcn` avant `CellSelectionCallback` : la page ne donne
    pas d'ordre ;
  - les cases choisies se rendent ligne après ligne ; un glissé ne lance le
    rappel qu'au relâché ;
  - changer `SelectionType` vide `Selection`, dont la forme n'est plus la
    bonne ;
  - `ColumnWidth` `'auto'` prend la largeur du contenu, 60 pixels au moins ;
    la page ne chiffre pas ses « several factors ».
- **Styles** (`uistyle`, `addStyle`, `removeStyle`) :
  - une image donnée en matrice à `Icon` se garde mais ne se montre pas ; un
    nom d'icône et un fichier se montrent, en 16 pixels de côté ;
  - un lien HTML ne se suit que dans un tableau, et seulement vers une
    adresse `http` ou `https` ;
  - le HTML est celui que Qt sait mettre en page, non tout celui d'un
    navigateur ;
  - un numéro de ligne, de colonne ou d'élément trop grand s'accepte et ne
    colore rien : la page ne dit pas s'il est refusé ;
  - un style posé sur un nœud supprimé ensuite reste dans
    `StyleConfigurations` ;
  - dans une liste, la ligne choisie garde la couleur de son style sous le
    voile de la sélection.
- **Arbre** (`uitree`), ce que ses pages ne disent pas :
  - `move` vers un frère d'un autre parent donne ce parent au nœud (« moves
    the target node after the specified sibling node ») ;
  - `expand` d'un nœud sans enfant ne fait rien : l'enfant qu'on lui donne
    ensuite reste caché ;
  - un nœud ajouté sous un nœud coché naît coché, à la lettre de « if
    CheckedNodes contains a parent node, all the children of the parent
    node are automatically added » ;
  - un nœud dont un seul descendant éloigné est coché compte parmi les
    `IndeterminateCheckedNodes`, comme sa case le montre ;
  - cliquer à côté de tout nœud garde le nœud choisi (« when the user
    selects a different node ») ; un double-clic lance `ClickedFcn` une
    fois, puis `DoubleClickedFcn` ;
  - le nom de classe d'`InteractionInformation` n'est pas donné
    (`matlab.ui.eventdata.TreeInteraction` ici, à vérifier).
- **Date** (`uidatepicker`), ce que sa page ne dit pas :
  - `DisplayFormat` vaut `'yyyy-MM-dd'` au départ (« The default format
    depends on the locale of the system ») ;
  - réduire `Limits` autour d'une date qui n'y tient plus remet `Value` à
    `NaT` ; écrire une date hors de `Limits` est refusé ; une date de
    `DisabledDates` s'écrit par programme, seul l'utilisateur ne peut pas
    la prendre (« not available for selection in the running app ») ;
  - ce qu'on tape et qui n'est pas une date permise est oublié, la date
    d'avant revient ; vider le champ choisit `NaT` ;
  - des nombres séparés se lisent dans l'ordre du format (« accepts
    delimited numeric values »), sans jour ni mois qui déborde ;
  - `DisabledDaysOfWeek` ne connaît que les noms anglais des jours.
- **Boutons rotatifs** (`uiknob`) et curseur `'range'` :
  - la page RangeSlider borne les deux nombres de `Value` à `Limits` sans
    dire leur ordre : `[70 20]` s'écrit et se lit tel quel. À l'écran, les
    pouces ne se croisent pas ;
  - un `uiknob` continu n'a pas de `Step` : la souris et les flèches le
    tournent au millième et au centième de l'étendue ; il bute aux deux
    bouts.
- **Menus** (`uimenu`, `uicontextmenu`), dans une `uifigure` et dans une
  figure ordinaire :
  - un clic droit n'ouvre que le menu de l'objet touché ; sans
    `ContextMenu`, celui du parent ne s'ouvre pas à sa place (les pages ne
    parlent que de l'objet cliqué) ;
  - pour la fenêtre elle-même, `Location` se compte dans la fenêtre : elle
    n'a pas de conteneur parent ;
  - `Visible` d'un menu contextuel dit s'il est ouvert ; le mettre à
    `'off'` dans `ContextMenuOpeningFcn` l'empêche de s'ouvrir cette
    fois-là, comme le fait l'exemple « hideMenu » de la page ;
  - `HitTest` à `'off'` passe le clic d'une courbe à son axe, celui d'un
    axe à la figure ; `PickableParts` n'est pas lu ;
  - hors d'un composant d'`uifigure`, le second argument des rappels ne
    porte que `Source` et `EventName` (`'Action'`, à vérifier) ;
  - une lettre d'`Accelerator` que le menu d'office de la fenêtre emploie
    déjà (S, C, W) reste à lui (« not already assigned to a different
    active menu item ») ; un `&` souligne sa lettre même si d'autres menus
    n'en ont pas ;
  - un menu ne change pas de fenêtre par `Parent`, ce que MATLAB
    permet ;
  - `CurrentObject` (et `gco`) suit les clics sur un contrôle et tous les
    clics droits, non le clic gauche sur un axe ou une courbe ;
  - les noms de classe d'`InteractionInformation` ne sont pas donnés
    (`matlab.ui.eventdata.TableInteraction`... ici, à vérifier).
- **Image** (`uiimage`) et **lien** (`uihyperlink`) :
  - un fichier introuvable donné à `ImageSource` se refuse ; la page ne dit
    pas ce que MATLAB en fait. Un fichier SVG s'accepte, mais ne se montre que
    si Qt a son greffon SVG : sinon l'image d'office le remplace ;
  - un fichier réécrit sous le même nom ne se relit pas, même redonné à
    `ImageSource` : la page conseille alors un tableau (« specify the
    ImageSource property as a truecolor image array instead of a file name »),
    sans dire ce que fait MATLAB quand on redonne le même nom ;
  - un tableau creux s'accepte comme le plein de mêmes valeurs ; la page n'en
    dit rien ;
  - l'image d'office (`ImageSource` vide) est un dessin à nous ;
  - un nombre non entier d'un tableau se lit entre 0 et 1, un `uint8` entre 0
    et 255 ; `NaN` laisse voir le fond ;
  - `FontColor` d'un lien vaut le bleu de l'image de sa page, `[0 0.4 0.7961]` :
    son texte annonce `[0.1294 0.1294 0.1294]`, un gris que ses images
    démentent. `VisitedColor` vaut `[0.5020 0 0.5020]` (« The default color is
    purple », sans chiffre) ;
  - un lien suivi le reste, même si son `URL` change ;
  - toute la place du composant se clique, non le seul dessin ou le seul
    texte ;
  - seules s'ouvrent les adresses `http:`, `https:`, `file:` et `mailto:`,
    celles que montrent les pages ; le rappel part dans tous les cas.
- **Barres d'outils** (`uitoolbar`, `uipushtool`, `uitoggletool`) :
  - changer `State` par programme lance `OnCallback` ou `OffCallback`, à la
    lettre de « Changing the state causes the appropriate OnCallback or
    OffCallback function to execute » ; la même page dit ailleurs « when a
    user turns the toggle tool on ». Un outil qui naît enfoncé ne lance rien ;
  - un clic lance `OnCallback` ou `OffCallback`, puis `ClickedCallback` : la
    page ne donne pas d'ordre, ni les données d'événement (`EventName` vaut
    `'Action'`, à vérifier) ;
  - sans parent, un outil va dans la première barre de la figure courante ;
  - la bordure d'un outil sans image, et la couleur de la barre, sont à nous ;
  - la barre se prend hors de `Position`, comme un menu ;
  - le menu contextuel d'un outil s'ouvre au bord de la zone de dessin, sous
    les barres ;
  - `HitTest` se garde sans effet.
- **Défilement** (`Scrollable`, `scroll`, `isInScrollView`) :
  - une barre mesure 12 pixels, prise sur ce que montre le conteneur ; une
    piste `'1x'` d'une grille lui laisse sa place. Les pages n'en donnent
    pas l'épaisseur ;
  - un enfant invisible ne compte pas dans ce que le conteneur porte ;
  - `isInScrollView` ne regarde que la place : ni `Visible`, ni l'onglet
    choisi, ni les conteneurs autour ; un composant porté par un autre
    conteneur, lui-même dans celui-ci, s'accepte ;
  - `scroll` vers un composant fait le plus petit déplacement qui le
    montre en entier (« scrolls to bring the component into view ») ;
  - sans `Scrollable`, `scroll` ne fait rien et ne se plaint pas ;
  - `scroll` vers un nœud dont un parent est replié ne le déplie pas ;
  - le contenu garde sa place en haut quand il grandit et qu'on y était.
- **`open`** ouvre les `.m`, `.mat`, `.fig` et `.html`, et passe les autres
  à `openxxx` ; les documents d'autres logiciels sont refusés, un fichier
  sans extension aussi (la page n'en dit rien). `open(cm,x,y)` compte ses
  pixels comme le `CurrentPoint` de son exemple : depuis le bas de ce qui
  défile, si la fenêtre défile.
- **`uicolorpicker`** : la page parle de couleurs toutes faites et d'un
  dégradé, sans dire lesquelles ni comment. Ici : les huit noms de MATLAB, la
  palette « gem » et un gris, leurs tons clairs et sombres ; un clic sur l'une
  la choisit et replie le nuancier, le dégradé et la bande des teintes
  choisissent quand on lâche la souris. « The currently selected color » se
  compare à un 255e près, la finesse de l'écran. Un fichier d'icône
  introuvable est refusé.
- **`focus`** lève une erreur pour un conteneur, un texte, un cadran ; un
  composant invisible ou inactif laisse le clavier où il est. La page dit
  qu'ils ne le reçoivent pas, non ce qui se passe. Devant une boîte modale
  ouverte (`uialert`), le clavier attend qu'elle se ferme.
- **Absents** : `uihtml` (laissé de côté : il demanderait Qt WebEngine) ; `ClickedFcn` et
  `DoubleClickedFcn` (sauf d'un arbre), `DropDownOpeningFcn` ; les icônes
  données en pixels à un nœud d'arbre ou à un style, les interprètes
  `'latex'` et `'tex'` (sauf dans un style et dans une boîte, où ils ne
  savent que ce que savent les titres d'un tracé).

### Graphique

Les noms du tableau ci-dessus sont tous présents ; ce qui suit est ce
qu'ils ne font pas encore comme MATLAB.

- **Rendu tridimensionnel** : `surf`, `mesh`, `plot3`, `scatter3`,
  `fill3`, `patch`, `contour3`, `bar3`, `stem3`, `quiver3`, `slice` et
  leurs voisins sont projetés comme dans MATLAB (projection
  orthographique de `viewmtx`, `view`, boîte étirée sauf sous
  `axis equal`), les faces triées de la plus lointaine à la plus proche.
  L'algorithme du peintre ne coupe pas deux faces qui se traversent.
  `bar3h` garde ses barres verticales, et `slice` coupe sur le plan de
  grille le plus proche au lieu d'interpoler.
- **`shading interp`** fond les couleurs des sommets (l'indice de la
  palette interpolé, comme le dit la page `shading`) en découpant chaque
  maille en petits morceaux unis — au plus cinq par côté, selon l'écart
  des couleurs et la taille de la maille à l'écran — et chaque face d'un
  patch en petits triangles : la même image en SVG, en PNG et dans la
  fenêtre. Le SVG pèse quelques fois plus qu'en `shading flat` (`surf(peaks(30))` :
  130 Ko en flat, 730 Ko en interp). Le damier de `pcolor`, qui est une
  image dans MatLibre et non une surface, n'en est pas changé.
- **Éclairage** : `light`, `camlight`, `lighting flat|gouraud|none`,
  `material` et les propriétés des surfaces et des patchs (FaceLighting,
  EdgeLighting, BackFaceLighting, AmbientStrength, DiffuseStrength,
  SpecularStrength, SpecularExponent, SpecularColorReflectance,
  VertexNormals) et AmbientLightColor de l'axe, avec les valeurs par
  défaut des pages de MathWorks. Les pages ne donnent pas la formule :
  MatLibre prend le modèle de Phong (tache par le vecteur médian de
  Blinn), dans la boîte de l'axe, l'observateur à l'infini dans la
  direction de la vue —
  C = ka·Ca·Co + Σ [kd·max(0,N·L)·Cl·Co + ks·max(0,N·H)^n·Cl·(sc + (1−sc)·Co)] —
  ce qui suit ce qu'elles disent (une lumière ambiante verte n'éclaire pas
  un objet rouge ; sc = 1 : la tache a la couleur de la lumière seule ;
  l'ambiante ne paraît qu'avec une lumière visible ; `reverselit` éclaire
  une face vue de dos comme si elle regardait la caméra) sans être sûr de
  donner les mêmes teintes que MATLAB. La direction d'une lumière à
  l'infini se ramène à la boîte comme un écart de deux points des données.
  `camlight right` et `left` s'écartent de 30 degrés de la caméra, à
  droite (à gauche) et vers le haut — la page ne dit pas de combien —, et
  une lumière locale de `camlight` est posée à dix fois la taille de la
  boîte. `surfl` ne calcule pas encore son propre ombrage.
- **Second axe des ordonnées** : `yyaxis` et `plotyy` donnent à la droite
  ses bornes, ses graduations, son étiquette et sa couleur, comme MATLAB ;
  `plotyy` rend un seul axe sous deux poignées, une par côté, là où
  MATLAB en superpose deux.
- **Axes polaires** : `polarplot`, `compass` et `rose` convertissent en
  coordonnées cartésiennes et dessinent eux-mêmes cercles et rayons ; la
  graduation angulaire du cadre manque.
- **Bandes de `contourf`** : le fond est posé en champ continu, non
  découpé par niveau.
- **`alpha`** règle `FaceAlpha`, une opacité par objet ; les formes qui la
  font varier d'un point à l'autre (`'flat'`, `'interp'`, `'x'`,
  `'color'`, une matrice…) sont acceptées sans effet.
- **L'axe nommé** : `f(ax,…)` et `f(…,'Parent',ax)` tracent dans `ax`
  sans en faire l'axe courant, pour les fonctions dont la page donne ces
  formes ; `spy`, `trisurf`, `trimesh` et `voronoi` n'ont pas la
  première. `heatmap`, `wordcloud` et `stackedplot` prennent en tête leur
  conteneur : une figure ici, là où MATLAB accepte aussi un panneau, un
  onglet ou une grille. `polarplot` et `geoplot` prennent un axe
  ordinaire, MatLibre n'ayant ni `PolarAxes` ni `GeographicAxes`.
- **`plotmatrix`** : la page montre `S` en matrice sans dire ce qu'y vaut
  la diagonale quand un histogramme la remplace ; c'est ici une courbe
  vide (`NaN`).
- **Un tracé, un objet** : chaque fonction rend l'objet que nomme sa page
  (`Bar`, `Area`, `Stem`, `ErrorBar`, `Histogram`, `Histogram2`, `Quiver`,
  `Contour`, `FunctionLine`, `FunctionSurface`…), un seul pour toutes ses
  lignes ou ses faces, avec les propriétés de sa page « … Properties » ;
  changer ses données, ses classes, ses niveaux ou sa fonction refait le
  dessin. Restent à faire :
  - `ShowContours` (`fsurf`), `ShowPoles` (`fplot`), et `CData`, `Faces` et
    `Vertices` d'un `Patch` n'existent pas ;
  - `LineWidth` vaut 1,5 par défaut pour `stem`, `errorbar`, `quiver`,
    `stairs`, `plot` et `fplot`, là où les pages donnent 0,5 ;
  - `fill` et `patch` peignent d'une seule couleur, celle de la moyenne, un
    polygone dont les sommets ont des valeurs différentes ;
  - un tableau d'objets est une colonne, quelle que soit la fonction : les
    pages ne disent pas toutes leur forme. `{p.Color}` et
    `[p.LineWidth] = deal(2)` y valent pour tous, comme pour un tableau
    d'objets d'une classe ; la page « Access Property Values » n'en dit rien
    et passe par `set` et `get`.
- **`get(h)` et `set(h)`** listent les propriétés que MatLibre connaît, un
  sous-ensemble de celles de la page : une propriété absente de la liste
  n'existe pas ici. `Parent` ne se change pas (`copyobj`, puis `delete`) ;
  `Children` d'un axe se range, celui d'une figure non. `VertexNormalsMode`
  à `'manual'` fige les normales du moment. `LevelStep` à 0 rend à MatLibre
  le choix des niveaux.
- **Textes** (`text`, `title`, `xlabel`…, étiquette de `xline`) : la page ne
  dit pas ce que devient `Position` quand on change `Units`, ni `FontSize`
  quand on change `FontUnits` ; ici le texte reste où il est et garde sa
  taille. `Position` et `Units` d'un titre ou d'une étiquette d'axe se
  gardent sans le déplacer. `Extent` mesure le texte avec les largeurs d'une
  police courante : à un pixel ou deux près. `Editing` et `Interactions`
  n'existent pas. Les tailles de police, en points, sont dessinées en
  pixels, et `FontSize` d'un axe ne change pas ses graduations.
- **Droites et bandes constantes** : `Layer` vaut `'bottom'` d'office, sous
  les tracés, comme le dit la page. `LabelColorMode` revient à `'auto'` quand
  on l'écrit, et l'étiquette suit alors `Color`.
- **`copyobj`** copie les tracés, les textes et les lumières dans un axe, un
  axe avec son contenu dans une figure, et une légende ou une barre de
  couleurs avec leur axe ; ni une figure, ni les composants d'`uifigure`. Un
  axe copié ne devient l'axe courant que d'une figure qui n'en avait pas :
  la page n'en dit rien.
- **`histogram`, `histcounts` et leurs sœurs à deux dimensions** : les
  règles `'scott'`, `'fd'`, `'sturges'` et `'sqrt'` sont celles des pages.
  La page `histcounts` dit que le nombre de classes est ajusté « so that
  the bin edges fall on "nice" numbers », sans dire comment : MatLibre
  arrondit la largeur de la règle à 1, 2, 3 ou 5 fois une puissance de
  dix, et, pour un nombre de classes donné, prend un premier bord et une
  largeur arrondis qui rendent les bords des exemples imprimés
  (`0:4.9:29.4` et `[0.6 1.4 2.2 3]`), sans certitude ailleurs. `histogram2` dessine ses
  barres en perspective avec l'éclairage simple des autres solides ;
  `FaceLighting` s'y garde sans effet.
- **Niveaux automatiques des contours** : la page ne donne pas leur règle.
  MatLibre prend les multiples du plus petit pas de 1, 2 ou 5 fois une
  puissance de dix qui fasse au moins le dixième de l'étendue, d'après les
  exemples chiffrés de `contourc` et de `fcontour` ; N demandé en place N,
  à écart égal, entre les extrêmes, ces deux-ci exclus.
- **`fplot`** échantillonne à pas constant, plus serré que `MeshDensity`,
  et ne resserre pas ses points là où la courbe tourne. Dans `fsurf`, la
  couleur d'une chaîne de style est celle des arêtes.
- **`accumarray`** : la page donne `ind` en colonne ou en matrice d'une
  ligne par donnée ; un vecteur ligne aussi long que les données est lu ici
  comme une colonne.
- **Interaction à la souris** : dans la fenêtre d'une figure du bureau,
  la molette zoome autour du pointeur, glisser déplace un axe plan et
  tourne un axe en perspective, le double-clic rend la vue de départ ; la
  barre d'outils offre la loupe (clic ou rectangle), la loupe arrière, la
  main, la rotation et « Restaurer la vue », que `zoom on`, `pan on` et
  `rotate3d on` choisissent aussi. Les bornes et le point de vue obtenus
  sont ceux de l'axe (`xlim`, `view` les rendent). Sans outil choisi, un
  clic sans glisser sur une courbe y pose une bulle de données qui
  s'ajoute aux autres, comme les interactions par défaut des axes de
  MATLAB ; la main et la rotation n'en posent pas. Sur un point d'arrêt,
  la bulle attend la reprise : son `UpdateFcn` ne tourne que dans le fil
  de calcul. L'outil « Curseur de données »
  (`datacursormode on`) en pose une qui remplace les autres, Maj-clic en
  ajoute une. Reste sans effet `brush` ; la molette ne zoome pas un axe en
  perspective (MATLAB y change l'angle de la caméra) ; `zoom xon` ne
  restreint pas la loupe à une direction.
- **`ginput`** attend des clics dans la fenêtre de la figure, au bureau :
  le bouton de chacun (1, 2, 3, le numéro Unicode d'une touche, deux
  valeurs pour un double-clic), Entrée qui termine, comme la page de
  MathWorks le dit. Dans la console, personne ne peut cliquer : il lève
  `MATLAB:ginput:NoInteractiveFigure`. La page ne dit rien des axes en
  perspective : MatLibre rend le point avant de la boîte sur la ligne de
  visée, la première ligne de `CurrentPoint`. Avec une seule sortie,
  `ginput` rend les abscisses, la seule chose que la page décrive. La
  page ne dit rien de Retour arrière ni de Suppr : MatLibre leur fait
  retirer le dernier point, sans jamais les compter comme un point.
- **`lighting phong`** et `FaceLighting`/`EdgeLighting` `'phong'` : MATLAB
  a retiré cette valeur (« Use 'gouraud' instead », pages Surface et Patch
  Properties) sans dire ce qui arrive à qui l'emploie ; MatLibre la lit
  `'gouraud'` et avertit (`MatLibre:lighting:Phong`).
- **Bulles de données** (`datatip`) : objets DataTip, enfants de leur
  courbe, dessinés dans la fenêtre comme dans `print` et `saveas`. La
  page ne dit pas comment s'écrivent les nombres : MatLibre en garde six
  chiffres significatifs. On ne déplace pas une bulle en la tirant ni aux
  flèches ; `DisplayStyle 'window'` n'en garde qu'une, dessinée comme une
  bulle et non dans une fenêtre à part ; les étiquettes de lignes
  (`DataTipTemplate`, `dataTipTextRow`) ne se changent pas — `UpdateFcn`
  du curseur de données, si.
- **Format `.fig`** : `savefig` écrit du SVG, `openfig` refuse le format
  de MathWorks.
- **Export des figures** : `print`, `saveas` et `exportgraphics` écrivent
  du PNG ou du JPEG — tramés par MatLibre lui-même, sans Qt, à la console
  comme au bureau — ou du SVG. TIFF, PDF, EPS et EMF lèvent une erreur, comme
  `print` sans nom de fichier (MATLAB imprime) et `-clipboard`. La taille
  suit la documentation : la figure à sa taille d'écran, un pixel valant
  1/96 de pouce, tramée à 150 points par pouce par `saveas` et
  `exportgraphics`, à `-rN` par `print` (`-r0` : la résolution de l'écran).
  **Doute** : la page de `print` ne dit pas sa résolution par défaut ;
  MatLibre prend 150, celle de `saveas`. Les textes de l'image prennent
  une police de traits (Hershey, domaine public) posée dans la chasse
  d'Helvetica du SVG : la mise en page est la même, le dessin des lettres
  non. Les caractères qu'elle n'a pas (hors latin-1, grec et symboles de
  TeX courants) s'écrivent comme un rectangle vide. `exportgraphics`
  rogne au plus près de ce qui diffère du fond, avec une marge de 3 pixels
  d'écran pour `'Padding','tight'` (MathWorks ne chiffre pas la sienne) ;
  en SVG, il écrit la page entière, sans rogner, et `'BackgroundColor',
  'none'` y donne un fond blanc et non transparent. Une image tramée
  compte au plus 30 millions de pixels (une figure de 800 × 600 jusqu'à
  900 points par pouce) ; au-delà, une erreur le dit. `Width`, `Height`,
  `Units`, `PreserveAspectRatio`, `Colorspace` autre que `'rgb'` et
  `Append` lèvent une erreur.
- **JPEG** : `imread` lit les images de 8 bits par échantillon, de base ou
  progressives, en gris, en couleurs ou en CMJN, `imwrite` en écrit de
  base, avec `Quality` et `Comment` ; `print -djpeg`, `saveas` et
  `exportgraphics` en écrivent aussi, à la qualité 75 — leurs pages n'en
  donnent pas. Pas d'échantillons de 12 ou 16 bits, ni de mode sans perte,
  ni de codage arithmétique : une erreur le dit, et une image `uint16` est
  refusée. Les pixels lus sont ceux de la bibliothèque de l'IJG à une à
  trois unités près : la transformée en cosinus se calcule ici en virgule
  flottante. **Doutes**, faute de page qui tranche : une image CMJN se rend
  M×N×4 comme pour un TIFF ; une image logique s'écrit en 0 et 255 ; un
  fichier coupé rend ce qu'il porte, avec un avertissement ; `imfinfo`
  nomme `'Sequential'` ou `'Progressive'` le procédé d'un JPEG. Des
  étiquettes Exif, seule `Orientation` est lue.
- **`getframe`** rend les pixels de l'axe ou de la figure tels que `print`
  les trame, à un pixel d'image par pixel de figure, fenêtre ouverte ou
  non ; MATLAB photographie l'écran. Il n'a plus le champ `svg` que
  MatLibre lui ajoutait : `savefig` et `print -dsvg` écrivent le SVG.
- **`movie`** joue les vues par-dessus la figure, au centre de l'objet, puis
  la rend telle qu'elle était : la page ne dit pas ce qui reste affiché.
  Avec `N` négatif, le retour reprend la dernière vue.
- **Vidéos** : `VideoWriter` écrit les profils `'Motion JPEG AVI'`,
  `'Uncompressed AVI'`, `'Indexed AVI'` et `'Grayscale AVI'` ; `'MPEG-4'`,
  `'Motion JPEG 2000'` et `'Archival'` sont refusés, leurs codecs manquant.
  `VideoReader` lit les AVI non comprimés (8, 24 et 32 bits) et Motion
  JPEG, et refuse le reste en nommant le codec. `VideoWriter.getProfiles`
  et `VideoReader.getFileFormats` n'existent pas. **Doutes** : une valeur
  flottante hors de [0,1] est une erreur (« must be in the range ») ; les
  indices `single` ou `double` d'un AVI indexé partent de 1, comme ceux
  d'une image ; `Path` est le dossier, sans le nom du fichier ;
  `read(...,'native')` d'une vidéo en gris rend la palette grise de 256
  niveaux dans `colormap`.
- **`xregion`, `yregion`** : la page ne donne pas la couleur par défaut, un
  gris (`[0.149 0.149 0.149]`) à 0,3 d'opacité ici ; `Layer`, `EdgeAlpha`
  et `SeriesIndex` ne sont pas pris en compte, une bande se peint à son
  rang parmi les courbes.
- **`axes`** pose l'axe par-dessus ceux qu'il recouvre et les laisse : seul
  `subplot` les supprime, comme le dit sa page. `axes(PARENT,...)` et
  `'Parent'` (une figure, un panneau, un groupe, un onglet) et `Units` (`'normalized'`, `'pixels'`, `'points'`,
  `'inches'`, `'centimeters'`) sont pris en compte. Les propriétés d'un axe
  que MatLibre n'a pas s'acceptent à la création sans effet ; un nom qui
  n'en est pas un est une erreur.
- **Place des figures** : `Position` donne aussi le coin de la fenêtre, que
  le bureau suit ; `movegui` la change. En console, l'écran est supposé de
  1920 × 1080. Avant qu'un programme ne la fixe, `Position` se lit comme si
  la fenêtre était au centre de l'écran, où que le bureau l'ait mise ;
  déplacer la fenêtre à la souris ne la change pas. Depuis R2025a, MATLAB
  ancre ses figures et y rend toujours `[1 1]` ; MatLibre garde des
  fenêtres séparées et le sens d'avant, par rapport à l'écran.
- **`clipboard`** est le presse-papiers du système dans le bureau ; en
  console, MatLibre n'y a pas accès et le texte reste dans la session. Un
  tableau se copie comme l'écrit `mat2str` (la page ne le précise pas).
- **`matlab.net.base64encode`** rend une chaîne (« returns the encoded
  characters as a string ») et n'y coupe pas de lignes ; `base64decode`
  rend des `uint8` en ligne, forme que la page ne dit pas.
- **Palette par défaut** : viridis, et non parula. Les valeurs de parula
  appartiennent à MathWorks ; comme GNU Octave, MatLibre prend viridis
  (domaine public). `parula` n'existe pas : `colormap(parula)` lève
  l'erreur ordinaire d'un nom inconnu, sans dire pourquoi (P30 de
  l'audit de reprise).
  `colormap`, `clim`/`caxis`, `image` (indices directs), `imagesc` et
  `imshow` (gris sur la plage du type, couleurs vraies, images indexées)
  suivent MATLAB.
- **Ordre des couleurs** (`colororder`, `ColorOrder`) : la palette par
  défaut garde les valeurs d'avant R2025a, et les palettes `gem12`,
  `glow`, `glow12`, `sail`, `meadow`, `dye` et `earth` sont refusées : les
  pages les montrent en image, sans leurs valeurs. `ColorOrder` ne change
  que la couleur des tracés, non leur style (`LineStyleOrder` manque).
- **Lignes animées** (`animatedline`) : ni dates ni durées, ni axes
  polaires ou géographiques.
- **Axes et propriétés liés** : `linkaxes` écrit des bornes communes, ce
  qui met `XLimMode` à `'manual'` ; `linkprop` lie les propriétés que
  MatLibre connaît, `View` mais non `CameraPosition` ni
  `CameraUpVector`. Un changement se propage à la fin de la commande qui
  le fait. L'identifiant et le texte des erreurs ne sont pas dans les
  pages. Rappeler `linkaxes` ajoute un lien, comme depuis R2026a.
- **Légende** : les entrées, leurs styles et marqueurs, `Location` (y
  compris hors de l'axe et `'best'`), `Orientation` et `Box` suivent
  MATLAB ; la mise à jour automatique (`AutoUpdate`) et `NumColumns` sont
  acceptées sans effet, et une légende de contour montre un trait, non
  l'icône de MATLAB.
- **TeX** : les titres, étiquettes, légendes, textes et graduations
  passent par le TeX de MATLAB (exposants, indices, groupes, lettres
  grecques et symboles, `\bf`, `\it`, `\color`, `\fontsize`) ;
  `'Interpreter','none'` les écrit tels quels. L'interprète `'latex'` est
  lu comme du TeX sans les dollars : `\frac`, `\sqrt{}` et les
  environnements de LaTeX ne sont pas mis en page. Un titre, une étiquette
  d'axe ou un texte donné en cellule s'écrit sur plusieurs lignes, et la
  boîte de l'axe leur fait place ; une entrée de légende, une graduation ou
  l'étiquette d'une barre de couleurs reste sur une seule. La page des
  propriétés de `text` ne dit pas comment `'VerticalAlignment'` se compte
  sur plusieurs lignes : MatLibre place le bloc entier, `'baseline'`
  prenant la ligne de base de la dernière.
- **Images dans un axe** : `image(x,y,C)` et `imagesc(x,y,C)` prennent X et
  Y pour les centres des pixels des coins ; ils donnaient les bords de
  l'image. Pour une image d'une seule colonne et deux abscisses, la page ne
  donne pas la largeur : elle couvre l'étendue. Sous `hold on`, la forme
  de haut niveau retourne l'axe des y, puisque la page donne ce réglage
  sans exception.
- **Barre de couleurs** : ses huit positions, son étiquette
  (`cb.Label.String`), ses graduations et leurs textes suivent MATLAB ;
  `Direction`, `Limits` en écriture (elle est refusée : `clim` règle les
  bornes) et la police (`FontSize`) ne sont pas
  pris en compte.
- **Étiquettes des graduations** : quand il en manque, la page Axes
  Properties les répète (`XTickLabel`), la page `xticklabels` laisse les
  autres vides ; la propriété et la fonction font chacune ce que dit la
  sienne. Leur valeur se lit en colonne de cellules, forme que les pages ne
  disent pas.
- **Place d'un axe** (pages Axes Properties, « Control Axes Layout »,
  `subplot`, `axes`, Panel, UIAxes Properties) : `Position` est la boîte,
  `OuterPosition` ce qui l'entoure, `TightInset` la place des textes, et
  `PositionConstraint` dit laquelle des deux premières se garde. Jusqu'au
  25 décembre 2026, `Position` était la case entière de l'axe : un
  programme qui la réglait voit son axe changer de taille, comme dans
  MATLAB. Ce que les pages ne disent pas, choisi ici :
  - écrire `Position` ou `InnerPosition` met la contrainte à
    `'innerposition'`, écrire `OuterPosition` à `'outerposition'` ;
    changer la contrainte seule ne déplace rien ;
  - les cases de `subplot` : la seule place publiée est celle de
    `subplot(2,1,2)` (`[0.13 0.11 0.775 0.3412]`), que MatLibre rend ; les
    largeurs suivent la même règle avec des marges choisies, et peuvent
    différer de celles de MATLAB de quelques centièmes ; ses
    `OuterPosition` aussi ;
  - la taille des textes est celle de leur police ici : `TightInset`
    diffère donc un peu de celui de MATLAB, et l'`InnerPosition` d'un
    `uiaxes` neuf de trois pixels ;
  - supprimer un panneau supprime ses axes ; un axe passe d'un parent à
    un autre de la même figure, non d'une figure à l'autre (`copyobj` le
    copie) ;
  - un `uiaxes` garde toujours son contour : `PositionConstraint` s'y
    écrit et s'y relit sans effet. `print` et `saveas` d'une figure
    ordinaire dessinent les axes d'un panneau, non le cadre du panneau ni
    ses contrôles.
- **Dispositions en tuiles** (pages `tiledlayout`, `nexttile`,
  TiledChartLayout Properties, `sgtitle`, Subplot Text Properties, `title`,
  `subtitle`) : jusqu'au 25 décembre 2026, `tiledlayout` et `nexttile`
  n'étaient que des noms de `subplot`, `sgtitle` prenait la place du titre
  du premier axe et `subtitle` s'ajoutait au titre. Un programme qui lisait
  le sous-titre dans `ax.Title.String` le trouve désormais dans
  `ax.Subtitle.String`, comme dans MATLAB. Ce que les pages ne disent pas,
  choisi ici :
  - les espaces de `TileSpacing` : 30, 12 et 3 pixels entre ce que les
    textes des axes occupent, zéro entre les boîtes pour `'none'` ; la
    marge de `Padding` : la place d'office d'un axe pour `'loose'`, 10 et
    3 pixels pour les autres ;
  - la suite des grilles de `'flow'` : la plus petite où tout tient, au
    plus près de 4:3 pour la fenêtre où elle est ; elle se recompte quand un
    axe part ;
  - une grille pleine et une tuile hors grille sont des erreurs ; leurs
    messages, et celui de `GridSize`, viennent de deux fils de MATLAB
    Answers (481340 et 849060), non des pages ;
  - un tracé qui suit `tiledlayout` sans `nexttile` naît dans la figure,
    par `gca`, et non dans une tuile ; `axes(t)` et `ax.Parent = t` mettent
    l'axe dans la tuile 1, une disposition posée dans une autre aussi ;
  - `subplot` après une disposition efface les axes qu'il recouvre et
    laisse les autres, comme il le fait d'un axe quelconque ;
  - `nexttile`, quand la figure a plusieurs dispositions, avance dans celle
    de l'axe courant, sinon dans la dernière créée ;
  - une propriété refusée par `tiledlayout(…)`, ou un `nexttile` mal
    appelé, laisse la figure comme elle était ;
  - `plotmatrix`, `stackedplot`, `bode` et `margin` partagent leur tuile
    par une disposition posée dedans, que `t.Children` montre ; `nexttile`
    continue dans celle de l'usager. Les pages ne disent pas comment
    MATLAB s'y prend ;
  - `FontUnits` `'normalized'` : une part de la hauteur de la disposition
    pour ses textes, de celle du conteneur pour `sgtitle` ;
  - le titre commun d'une disposition n'est pas gras (un exemple de la page
    le met en gras exprès), et ses textes ont la taille de ceux d'un axe ;
  - un second `sgtitle` récrit le premier, dont la poignée reste bonne ;
    il fait descendre les axes placés d'office ou par `subplot`, non ceux
    dont on a écrit la `Position` ; ses 13 points sont un choix, la page
    disant que la taille dépend du système ;
  - `exportgraphics(t, …)` et `exportgraphics(ax, …)` rendent la
    disposition seule et l'axe seul.
- **`rotate`** (page `rotate`) : l'axe passe d'office par « the center of the
  plot box », lu ici comme le milieu des bornes des axes ; jusqu'au
  25 décembre 2026 c'était celui de l'objet, et seule la part de la rotation
  autour de Z comptait. La page dit la rotation « clockwise » sans dire d'où
  on la regarde : MatLibre suit la main droite. Un texte change de `Position`,
  ses lettres restent droites ; la page n'en dit rien.
- **Graduations inclinées** : `xtickangle`, `ytickangle` et
  `XTickLabelRotation` inclinent les étiquettes ; MATLAB les incline aussi
  de lui-même quand elles se chevauchent, ce que MatLibre ne fait pas.
- **Couleurs** : `Color`, `MarkerFaceColor`, `MarkerEdgeColor`,
  `FaceColor`, `EdgeColor` se relisent en triplet comme dans MATLAB, les
  mots-clés (`'none'`, `'auto'`, `'flat'`, `'interp'`) en texte. Deux
  écarts : une couleur est rangée sur 8 bits par composante, si bien que
  `[0.85 0.55 0]` se relit `[0.8510 0.5490 0]` ; la première couleur de la
  palette des courbes est celle d'avant R2025a, `[0 0.4471 0.7412]`
  (`#0072BD`), là où la page `get` de MathWorks montre désormais
  `[0.0660 0.4430 0.7450]`. La couleur d'un texte, d'une légende et le
  fond d'un axe (`[1 1 1]`, en lecture seule) ne se règlent pas encore.
- **`UserData`** se range et se relit sur une figure, un axe, une courbe,
  une surface, un polygone et un texte posé par `text` ; le titre, les
  étiquettes d'axe, la légende et la barre de couleurs ne le gardent pas
  encore.
- **Création des axes** (pages `figure`, `gca`, `gcf`, `newplot`, `hold`,
  `clf`, `ishold`, R2026b) : `figure` et `gcf` créent une figure sans
  axe, `clf` en retire les axes, et l'axe naît au premier tracé, à `gca`,
  `axes`, `subplot`, `hold` ou `cla`, comme le disent ces pages. Deux
  points qu'elles ne tranchent pas : `title`, `xlabel`, `legend`,
  `colorbar`, `axis`, `xlim`… créent l'axe qui manque, parce qu'ils
  visent l'axe courant que `gca` crée (aucune page ne le dit
  explicitement pour eux) ; `ishold` sur une figure existante sans axe
  rend faux sans en créer (sa page ne dit que le cas sans figure : faux,
  et une figure créée).
- **Un nouveau tracé remet l'axe à neuf** (pages `hold`, `newplot`, `cla`,
  `yyaxis`, `uiaxes`, R2026b) : sans `hold on`, « new plots added to the
  axes clear existing plots and reset all axes properties », sauf
  `Position` et `Units`. MatLibre gardait le titre, les étiquettes, les
  limites, la grille… d'avant ; `cla`, à l'inverse, effaçait le titre, que
  MATLAB garde (« deletes all graphics objects that have visible handles
  from the current axes » ; `cla reset` rend tout au défaut). `NextPlot`
  se lit et s'écrit, sur l'axe et sur la figure. Trois points que les pages
  ne tranchent pas : `cla` garde la légende, qui suit les tracés (page
  `legend` : « automatically updates when you add or delete data
  series ») ; avec deux ordonnées, `'replace'` rend au côté actif son
  étiquette, ses limites, ses graduations et son échelle, et laisse le
  titre et les abscisses ; `NextPlot` de la figure n'est pas lu quand le
  tracé nomme son axe. `clf reset` ne rend pas les rappels de la figure.
- **`delete` de l'axe courant** : la page Figure (propriété
  `CurrentAxes`) dit qu'une figure qui a des axes en a toujours un
  courant, sans dire lequel ; MatLibre prend le dernier créé, celui du
  dessus.

- **`bar`** lit les données, la largeur, `'grouped'` et `'stacked'`,
  et les propriétés de l'objet `Bar`, `BaseValue` et `CData` compris ;
  les styles `'hist'` et `'histc'` sont refusés en le disant. La
  disposition des barres
  groupées suit celle de MATLAB — le groupe occupe min(0,8, n/(n+1,5)) de
  l'écart —, sans en garantir chaque pixel.

### Traitement du signal

- **`maxflat`** : le filtre à module maximalement plat d'ordres
  dissymétriques — N zéros en z = −1 et M pôles — n'est pas conçu. Le cas
  N = M est exactement `butter`, qui est là.
- **Objets `digitalFilter`** : `designfilt` et l'objet qu'il rend
  n'existent pas. `lowpass` et ses voisines rendent les coefficients B et
  A au lieu de l'objet.
- **`intfilt`** en bande limitée résout les équations normales d'une
  interpolation idéale, ce qui est la définition ; les coefficients
  peuvent différer de MATLAB au dernier chiffre.

### Images

- **Pas d'objets ni de classes d'image** : une image est une matrice.
  `imref2d`, les objets `roi` (`drawcircle`, `images.roi.*`) et les
  applications interactives — `imtool`, `Color Thresholder`, `Image
  Segmenter` — n'existent pas ; `impixel` et `roipoly` prennent leurs
  points en argument au lieu de les faire cliquer.
- **`edge` façon Canny** : le seuil haut automatique est lu sur
  l'histogramme du gradient — celui qui laisse sept dixièmes des points
  du côté « pas un contour » —, le seuil bas en vaut quatre dixièmes.
  C'est la règle publiée ; les contours peuvent différer d'un pixel de
  ceux de MATLAB sur une image bruitée.
- **`imfindcircles`** ne cherche que par accumulation à deux étapes :
  `'Method'` et `'FilterSize'` sont reçus sans effet, et le mode
  `'PhaseCode'` de MATLAB n'est pas là. Les pics sont retenus au-dessus
  de huit dixièmes du maximum de l'accumulateur, puis dédoublonnés au
  rayon près.
- **`activecontour`** mène l'évolution par différences finies sur une
  fonction de niveau, sans réinitialisation de la distance signée : sur
  un très grand nombre d'itérations le contour peut se figer là où
  MATLAB continue d'avancer.
- **`montage`** assemble et rend l'image assemblée ; la navigation entre
  vignettes n'existe pas.
- **Tomographie** : `radon`, `iradon` et `phantom` suivent les
  algorithmes de MATLAB — quatre sous-pixels par pixel pour `radon`,
  filtre de rampe spatial de Kak et Slaney puis rétroprojection pour
  `iradon`, avec les filtres `'Ram-Lak'`, `'Shepp-Logan'`, `'Cosine'`,
  `'Hamming'`, `'Hann'` et `'None'`. La rétroprojection n'interpole qu'en
  `'linear'` ou `'nearest'` : `'spline'`, `'pchip'` et `'cubic'` sont
  refusés. La géométrie en éventail (`fanbeam`, `ifanbeam`, `fan2para`,
  `para2fan`) manque.

### Systèmes asservis

- **`c2d` connaît `'zoh'`, `'foh'`, `'impulse'` et `'tustin'`** ; les
  méthodes `'matched'` et `'least-squares'`, l'option de pré-distorsion
  de Tustin et les objets `c2dOptions` sont refusés en le disant. `d2c`
  connaît `'zoh'` et `'tustin'`.
- **Pas de retards internes** : `InputDelay`, `OutputDelay` et `IODelay`
  sont portés et honorés — la réponse fréquentielle en `e^(-jwD)`, la
  réponse temporelle par décalage, exactement —, mais un retard *dans*
  une boucle fermée devient un retard interne, que le modèle ne porte
  pas. `feedback`, `connect` et les synthèses par retour d'état
  refusent donc un modèle retardé en le nommant, plutôt que de l'oublier
  et de rendre une boucle stable là où elle ne l'est pas. `pade` en
  donne l'approximation rationnelle, qui passe alors partout ; `thiran`
  est exact au sens du retard de groupe plat en zéro.
- **Pas de matrice de transferts dans un `tf`** : `tf` n'a qu'un
  numérateur et un dénominateur. `tf({…},{…})` à plusieurs cases est
  refusé en disant comment faire — assembler les voies,
  `[G11 G12; G21 G22]`, ce qui rend le modèle d'état à plusieurs voies
  que `step`, `bode`, `impulse`, `lsim`, `freqresp` et `sigma` traitent.
- **Pas de tableau de modèles** : `sys(:,:,k) = ...`, `cat(3,G1,G2)` et
  `tf(zeros(1,1,3))` sont refusés (`MatLibre:lti:indexedAssignment`,
  `MatLibre:lti:modelArray`), et `stack` n'existe pas ; une cellule,
  `{G1, G2}`, garde plusieurs modèles. Une voie ne s'écrit pas non plus par
  ses indices (`H(1,2) = ...`) : `[G11 G12; G21 G22]` assemble les voies.
- **Un modèle à une voie rend des colonnes** : `[m,p] = bode(sys)` et
  `y = step(sys)` rendent des vecteurs colonnes, là où MATLAB rend des
  tableaux 1 × 1 × N qu'on passe à `squeeze`. À plusieurs voies, les
  formes sont celles de MATLAB : NY × NU × NW pour `bode`, NT × NY × NU
  pour `step` et `impulse`.
- **`margin`, `allmargin` et `bandwidth` ne valent que pour une voie** :
  sur une matrice de transferts, ils refusent en le disant et en
  renvoyant à `sys(i,j)` ; `loopmargin` traite la boucle multivariable.
  MATLAB calcule en plus les marges « une boucle à la fois » dans
  `allmargin`.
- **`tzero` ne traite que les modèles carrés** à plusieurs voies : les
  zéros de transmission y sont les valeurs finies du faisceau de
  Rosenbrock. Un modèle qui n'a pas autant d'entrées que de sorties est
  refusé en le nommant.
- **`pidtool` et `sisotool`** ne sont pas interactifs : MatLibre règle le
  correcteur — comme `pidtune` — et trace les vues une fois, là où MATLAB
  ouvre une application à curseurs.
- **Pas de modèle `genss`** : `getBlockValue` lit le bloc dans une
  structure de blocs ou dans un modèle nommé, non dans un modèle à blocs
  réglables.
- **`bodeoptions` et `stepDataOptions`** sont des structures : les champs
  que MatLibre traite sont énumérés dans leur aide, les autres sont
  gardés sans effet pour que le code écrit pour MATLAB s'exécute.

### Optimisation

- **Écriture par problème** : `optimvar`, `optimexpr`, `optimconstr` et
  `optimproblem` couvrent le linéaire, le quadratique et les variables
  entières. Les expressions non linéaires — un produit de trois
  variables, un logarithme — ne sont pas représentées, et `solve` ne sait
  donc pas déléguer à `fmincon` un problème écrit ainsi.
- **`solve` ne rend pas d'objet de sortie** : la solution est une
  structure à un champ par variable, non un `OptimizationResult`.
- **`fzero`, `fminbnd`, `fminsearch`, `fsolve`, `fminunc`, `fmincon`**
  suivent leurs pages (R2026b) : sorties, codes de sortie, structure de
  problème, `Display`, `OutputFcn`, défauts des tolérances. `fzero` et
  `fminbnd` retrouvent les comptes d'itérations qu'elles donnent. Ce qui
  diffère, ou que ces pages ne disent pas :
  - `fmincon` n'a que la programmation quadratique successive, quel que
    soit `Algorithm` : MATLAB part d'un point intérieur. Le minimum est le
    même, les comptes et la valeur approchée de la hessienne non, et
    `output.algorithm` vaut `'sqp'` ;
  - `fsolve` amortit Newton, puis passe à Levenberg-Marquardt : ni région
    de confiance, ni jacobien creux ; `output.algorithm` le dit ;
  - sans `Display`, `fsolve`, `fminunc` et `fmincon` ne disent rien, là où
    MATLAB écrit le message de sortie (`'final'`) ;
  - les gradients absents se prennent par différences centrées, donc deux
    évaluations par variable et par itération.
- **`coneprog`** ramène les contraintes de cône à `fmincon`, au lieu
  d'employer un point intérieur conique.
- **`linprog` et `quadprog`** minimisent une barrière logarithmique par
  Nelder-Mead : pas de simplexe, pas de base optimale, donc ni variables
  duales ni analyse de sensibilité.
- **`lsqnonlin` et `lsqcurvefit`** n'ont que Levenberg-Marquardt, résolu
  par QR du système augmenté ; l'algorithme par défaut de MATLAB,
  trust-region-reflective, n'est pas fait, et l'option `Algorithm` est
  ignorée. Les résultats coïncident à la tolérance près, non au dernier
  chiffre. `FunctionTolerance` n'arrête le calcul que si on la donne ;
  le pas des différences finies est relatif à |x| (`TypicalX` le borne
  par en dessous quand on le donne), là où MATLAB prend max(|x|, 1).

### Optimisation globale

- **`GlobalSearch` et `MultiStart`** relancent le solveur local depuis
  des points tirés dans les bornes ; `GlobalSearch` évalue d'abord un
  large échantillon et ne raffine que les meilleurs. MATLAB emploie une
  analyse de bassins d'attraction et un filtre sur les points de départ,
  ce qui lui fait économiser des appels — le résultat est le même, le
  budget diffère.
- **`createOptimProblem`** rend une structure, non un objet ; les
  solveurs locaux acceptés sont `fmincon`, `fminunc`, `lsqnonlin` et
  `lsqcurvefit`.
- **Options** : `gaoptimset`, `psoptimset` et `saoptimset` rendent des
  structures dont les champs sont ceux que MatLibre lit réellement. Les
  fonctions personnalisables de MATLAB — `MutationFcn`, `CrossoverFcn`,
  `SearchFcn`, `AnnealingFcn` — sont acceptées et sans effet.
- **Multiobjectif** : `gamultiobj` suit NSGA-II (Deb et al., 2002), là
  où MATLAB emploie une variante élitiste contrôlée par `ParetoFraction` ;
  sur ZDT1, le front trouvé est à un millième du vrai. Il prend les
  contraintes linéaires et refuse, en le disant, les contraintes non
  linéaires. `paretosearch` sonde les directions de coordonnées autour
  de chaque point de l'archive, chacun avec sa maille, et ne prend que des
  bornes. `ParetoFraction`, `DistanceMeasureFcn` et les fonctions de
  tracé sont sans effet.

### Finance

- **Les fonctions rendent des valeurs, elles ne tracent pas.**
  `HIGHLOW` rend les extrémités des barres, `POINTFIG` les colonnes et
  leurs symboles ; le tracé se fait ensuite avec `PLOT`. `COLLINTEST` et
  `PORTRAND` écrivent ou rendent, sans figure.
- **`EMAXDRAWDOWN`** repose sur une table à six décimales, obtenue en
  simulant quarante mille trajectoires de quatre mille pas par point de
  grille, avec la correction de continuité. À dérive nulle la table
  reprend la valeur exacte, racine de pi sur deux. Ailleurs, l'écart avec
  la valeur vraie est de l'ordre du millième.
- **Conventions de comptage** : les quatorze bases de `YEARFRAC` sont
  implémentées, les variantes ISMA se ramenant aux conventions
  correspondantes. La base 13, jours ouvrés sur 252, emploie le
  calendrier américain de `HOLIDAYS`.
- **`HOLIDAYS`** calcule les jours fériés du marché de New York à partir
  des règles — jour de l'an, Martin Luther King, Washington, vendredi
  saint, Souvenir, Juneteenth depuis 2022, fête nationale, travail,
  Thanksgiving, Noël — et non d'une table. Les fermetures
  exceptionnelles, funérailles nationales ou événements, n'y sont pas.
- **`CFAMOUNTS`** rend des vecteurs et non une table ; les drapeaux
  valent 0 pour l'intérêt couru, 1 pour un coupon, 3 pour le dernier
  flux.
- **`PORTOPT` et `FRONTCON`** résolvent un programme quadratique par
  point de la frontière, par la méthode des contraintes actives : les
  contraintes sont satisfaites exactement. Il n'y a pas d'objet
  `Portfolio`.
- **`PORTALPHA`** implémente `'xs'`, `'sml'`, `'capm'`, `'ml'`, `'gh1'`
  et `'gh2'`.
- **Indicateurs techniques** : les moyennes exponentielles emploient le
  facteur usuel, deux divisé par la période plus un ; `RSINDEX` emploie
  le lissage de Wilder, un sur la période. Les premières valeurs, tant
  que la fenêtre n'est pas pleine, valent NaN dans `RSINDEX` et
  `BOLLING`, et sont calculées sur la fenêtre partielle ailleurs.
- **`LINPROG` et `QUADPROG`** ont gagné une résolution exacte : quand la
  forme quadratique est définie positive, `QUADPROG` passe par la méthode
  des contraintes actives, et `LINPROG` termine sa barrière par une
  régularisation quadratique décroissante qui l'amène sur le sommet. La
  pénalisation reste le recours quand la matrice est singulière.
- **`DATENUM`, `DATEVEC`, `DATESTR` et `WEEKDAY`** acceptent désormais
  des tableaux : une matrice de dates par ligne, des composantes
  diffusées, un tableau de cellules de textes. `DATESTR` rend une
  matrice de caractères, une ligne par date.

### Gestion des risques

- **Les objets sont des `classdef` MatLibre**, non les objets de MATLAB :
  `creditDefaultCopula`, `creditMigrationCopula`, `varbacktest`,
  `esbacktest` et `creditscorecard` exposent leurs propriétés en clair, et
  les méthodes s'appellent en fonctions — `portfolioRisk(c)`,
  `runtests(v)`, `score(sc)`. `RUNTESTS` reste une méthode et non une
  fonction de fichier : le nom appartient déjà au lanceur de tests de
  MatLibre, et une fonction de fichier le masquerait.
- **`varbacktest` rend les tables de MATLAB** — `tl`, `bin`, `pof`,
  `tuff`, `cci`, `cc`, `tbfi`, `tbf`, `summary` et `runtests`, avec leurs
  colonnes (`POF`, `LRatioPOF`, `PValuePOF`, `Observations`...) et des
  verdicts catégoriels ; les valeurs des exemples de MathWorks sont
  retrouvées au chiffre près. **`esbacktest` et `bininfo` rendent encore
  des structures**, non des tables.
- **`esbacktest`** obtient ses valeurs critiques en simulant cinq mille
  fois la statistique sous l'hypothèse nulle, à graine fixée, avec mise en
  cache : deux appels identiques rendent le même verdict, mais la valeur
  diffère de celle de MATLAB à la troisième décimale. `esbacktestbysim`
  et les tests conditionnels manquent.
- **`varbacktest`** implémente les huit tests. Le feu tricolore suit la
  documentation de MathWorks — `Increase` vaut 3*(z annoncé / z observé
  - 1) en zone jaune, non la table des majorations du Comité de Bâle. Le
  test de Kupiec sur-rejette en petit échantillon quand les dépassements
  sont rares — c'est une propriété connue du test, non un défaut de
  calcul.
- **`transprob`** prend une matrice à trois colonnes — identifiant, date,
  notation — et non une table ; les notations sont des entiers, la
  première étant la meilleure.
- **`creditscorecard`** découpe les variables numériques par quantiles et
  les variables de texte par catégorie ; les découpages supervisés de
  MATLAB — monotone, arbre, khi-deux — manquent, de même que
  `modifybins`. La sélection pas à pas pénalise chaque candidate par les
  degrés de liberté que son découpage a déjà consommés, sans quoi une
  variable de bruit découpée finement passerait.
- **`concentrationIndices`** rend une structure et non une table ; les
  indices sont normalisés par défaut, entre zéro pour des expositions
  égales et un pour une exposition unique.
- **`asrf`** accepte `'CorrelationType','basel'`, qui applique la formule
  de corrélation des expositions d'entreprise ; les formules propres aux
  autres classes d'actifs manquent.

### Instruments financiers

- **Pas d'arbres de taux courts** : les modèles de Hull et White, de
  Black, Derman et Toy, de Black et Karasinski, ainsi que le cadre de
  Heath, Jarrow et Morton, ne sont pas là. Les plafonds, planchers et
  options sur échange se valorisent par le modèle de Black, les options
  sur action par formule fermée ou par arbre binomial.
- **`CRRTREE`** ne traite qu'un actif à volatilité constante et à
  dividende continu ; `BINPRICE`, lui, accepte des dividendes en espèces
  par le modèle du dividende séquestré, qui garde l'arbre recombinant.
  Les arbres d'Equal Probabilities, implicites et trinomiaux manquent.
- **`CRRPRICE` et `CRRSENS`** ne valorisent que les instruments
  `'OptStock'` d'un jeu.
- **Le jeu d'instruments** est une structure MatLibre, non l'objet de
  MATLAB : les champs `Type`, `FieldName`, `FieldClass`, `FieldData` et
  `Index` sont lisibles directement. Les types reconnus par `INSTADD`
  sont `'Bond'`, `'CashFlow'`, `'Fixed'`, `'Float'`, `'Swap'`,
  `'OptStock'`, `'Barrier'`, `'Lookback'`, `'Asian'`, `'Cap'`,
  `'Floor'` et `'Swaption'` ; `INSTADDFIELD` en crée d'autres.
  `INTENVPRICE` valorise les cinq premiers.
- **`LOOKBACKBYBLS`** prend l'extremum déjà observé égal au cours du
  jour ; il n'y a pas de champ pour un extremum antérieur.
- **`ASIANBYLEVY`** est une approximation par les deux premiers moments,
  comme dans MATLAB : l'erreur croît avec la volatilité.
- **Le contrat de protection** suppose des taux de hasard constants par
  morceaux entre les échéances cotées, la prime courue à la date de
  défaut comptée pour une demi-période, et pas de paiement initial.

### Économétrie

- **`arima` et `garch` sont des `classdef`**, non des objets MATLAB
  complets : les propriétés se lisent et s'écrivent, mais il n'y a ni
  validation à l'affectation ni affichage tabulaire. `ESTIMATE`,
  `SIMULATE`, `FORECAST`, `INFER` et `SUMMARIZE` sont des fonctions
  ordinaires qui reconnaissent le type de leur premier argument.
- **La vraisemblance est conditionnelle**, non exacte : les valeurs
  antérieures à l'échantillon sont prises à la moyenne du modèle et les
  innovations correspondantes à zéro. MATLAB emploie un filtre de Kalman
  qui les traite comme des inconnues à lisser ; l'écart s'efface quand
  l'échantillon grandit, mais sur deux cents points il se voit.
- **Les innovations sont gaussiennes.** La propriété `Distribution` est
  conservée et affichée, mais `'t'` n'est pas encore estimée.
- **Modèles saisonniers** : `Seasonality` applique une différence
  saisonnière, et `SARLags`/`SMALags` posent des coefficients aux retards
  voulus. Il n'y a pas de raccourci qui développe automatiquement un
  modèle multiplicatif complet.
- **`FORECAST` d'un GARCH rend les variances**, non des niveaux : le
  niveau d'un GARCH pur n'est pas prévisible.
- **`JCITEST` rend des vecteurs et un tableau de cellules**, non des
  tables MATLAB ; `MLES{r+1}` porte les valeurs propres, la matrice `B`
  des relations, la matrice `A` des vitesses d'ajustement et la
  log-vraisemblance du rang `r`.
- **Les valeurs critiques** des tests de racine unitaire, de Johansen et
  d'Engle-Granger ont été obtenues par simulation — huit mille tirages
  pour les premiers, six mille pour Johansen — plutôt que recopiées.
  Elles s'accordent aux tables publiées à quelques centièmes près, mais
  ce sont des estimations : sur la troisième décimale, elles diffèrent de
  celles de MATLAB.
- **`COLLINTEST`** écrit son tableau mais ne trace rien ; l'option
  `'plot'` est acceptée et sans effet.
- **`EGCITEST`** accepte `'creg'` valant `'nc'`, `'c'`, `'ct'` ou
  `'ctt'` ; les valeurs critiques tabulées vont jusqu'à cinq régresseurs,
  et `'ctt'` emploie celles de `'ct'`.

### Calcul formel

- **Des nombres flottants, non exacts.** Un `sym` numérique est un
  double : `sym(1)/3` vaut 0,333..., écrit `1/3` parce que la fraction
  redonne exactement ce double, et `pi` reste un nombre, non le symbole
  de MATLAB. L'écriture est sans perte — fraction simple quand elle
  existe, sinon le plus court décimal qui relit le double —, si bien que
  `matlabFunction` compile des coefficients justes.
- **Tableaux de `sym`** : les opérations élément par élément, le produit
  matriciel, `diff`, `int`, `subs`, `simplify` et `expand` s'appliquent à
  un tableau, et `solve` rend une colonne. `A\b`, `inv` et `det` d'une
  matrice de `sym` ne sont pas faits (`symmatrix` raisonne sur une matrice
  entière) ; `jacobian` et `hessian` rendent des cellules.
- **`simplify` regroupe, il ne transforme pas.** Il réduit les cas
  triviaux et réécrit une expression polynomiale en une variable à partir
  de ses coefficients. Les identités trigonométriques —
  sin(x)^2 + cos(x)^2 reste tel quel — et la réduction des radicaux ne
  sont pas faites. `factor` met en facteur les racines rationnelles,
  exactement, par le théorème qui les borne.
- **`solve` ne résout que le polynomial** : les racines rationnelles
  exactement, les autres par `roots` sur le quotient. Une équation
  transcendante est refusée (`vpasolve` la résout numériquement), et les
  systèmes ne sont pas gérés.
- **`int` connaît quelques règles exactes** : sommes, constantes, sinus,
  cosinus, exponentielle, logarithme et puissance d'un argument affine,
  base constante, la gaussienne exp(-a x^2 + b x + c) par la fonction
  d'erreur, et l'inverse d'un polynôme de degré un ou deux (logarithme,
  arc tangente). Hors de ces règles, il le dit. Une intégrale définie
  entre bornes numériques est recoupée par `integral`, et refusée si la
  primitive est discontinue sur l'intervalle. L'intégration par parties
  et le changement de variable ne sont pas faits.
- **`limit` est numérique**, par extrapolation de Richardson sur des pas
  géométriquement décroissants : une dizaine de chiffres justes sur les
  limites usuelles, mais aucune preuve. Une forme indéterminée que
  l'échantillonnage ne voit pas passe inaperçue.
- **`vpa` n'a pas de précision variable** : MatLibre calcule en double
  précision puis arrondit au nombre de chiffres demandé. Au-delà de
  quinze, les chiffres rendus ne sont pas justes.
- **`symsum` ne somme qu'entre bornes finies**, terme à terme : la série
  de Bâle, somme de 1/k^2 jusqu'à l'infini, est refusée.
- **Pas de transformées** : `laplace`, `ilaplace`, `fourier`, `ztrans` et
  `dsolve` n'existent pas.

### Communications

- **`gf` est une classe, non un objet natif** : les opérateurs y sont
  surchargés — `+`, `.*`, `./`, `.^`, `*`, l'indexation, la
  concaténation — mais un tableau de corps ne passe pas dans les
  fonctions natives qui attendent des nombres. `double(x)` en donne les
  valeurs.
- **`gfprimdf`** cherche le premier polynôme primitif dans l'ordre des
  codes croissants. Il coïncide avec la table de MATLAB partout sauf au
  degré sept, où MathWorks retient 1+x^3+x^7 quand la recherche trouve
  d'abord 1+x+x^7 ; les deux sont primitifs. Donnez le polynôme
  explicitement pour que deux calculs se comparent.
- **`gfadd` et `gfsub`** traitent un scalaire comme le polynôme
  constant, non comme un terme à répandre : sans cela l'identité de la
  division euclidienne ne tiendrait pas. `gfmul` et `gfdiv`, qui
  travaillent terme à terme, répandent bien le scalaire.
- **Les fonctions `gf*` d'extension** (`gfadd(a,b,field)` où le troisième
  argument est une table de corps) ne sont pas gérées : elles n'acceptent
  qu'un ordre premier. Le corps d'extension passe par la classe `gf`, ou
  par `gftable` pour lire sa table.
- **`bchdec` et `rsdec`** décodent par syndrome, Berlekamp-Massey et
  recherche de Chien, avec Forney pour les valeurs d'erreur en
  Reed-Solomon. Le décodage par effacements (`erasures`) et le décodage
  raccourci ne sont pas gérés.
- **Modulations de norme** : `dvbsapskmod` et `dvbsapskdemod` demandent
  les tables de rayons de la norme ETSI EN 302 307, une par rendement de
  code. MatLibre ne les reproduit pas : une constellation APSK
  quelconque s'écrit avec `genqammod`.
- **`semianalytic`** ramène le signal reçu à une énergie moyenne d'un, le
  rapport signal sur bruit étant défini à la réception : une atténuation
  uniforme ne change donc rien au résultat, une distorsion le dégrade.
  Sur canal parfait elle redonne exactement `berawgn` ; en modulation
  d'amplitude en quadrature, le compte des frontières la place à un
  facteur un et demi de la formule exacte.
- **`bercoding`** rend des bornes de l'union : la vraie courbe passe en
  dessous, et d'autant plus près que le rapport signal sur bruit est
  grand.

### Ondelettes

- **Familles construites, non recopiées** : `dbaux`, `symaux` et
  `biorwavf` sortent d'une factorisation spectrale, non d'une table.
  L'accord avec MATLAB est celui de la construction elle-même : exact
  pour les splines biorthogonales, et à la précision machine pour dbN et
  symN jusqu'à l'ordre vingt environ.
- **`bior5.5` et `bior6.8`** ne sont pas des splines : MATLAB les tire
  d'un ajustement au plus près de l'orthonormalité, que MatLibre ne
  reproduit pas. Ces deux noms sont refusés plutôt qu'approchés ; les
  treize autres, `bior4.4` — le couple 9/7 de JPEG 2000 — compris, sont
  là. `coifwavf` et les coiflets manquent pour la même raison.
- **Zéros de complètement** : MATLAB centre les filtres biorthogonaux
  dans un tableau de longueur commune. MatLibre les place là où
  l'alignement des deux filtres l'exige — un décalage impair changerait
  la parité du demi-bande et le repliement ne s'annulerait plus. Les
  coefficients non nuls sont les mêmes, leur position dans le tableau
  peut différer d'un rang.
- **`meyer`** échantillonne par transformée de Fourier inverse sur une
  grille dont le nombre de points doit être une puissance de deux ;
  MATLAB accepte n'importe quelle longueur.
- **Un seul mode de prolongement.** `dwt`, `wavedec` et leurs voisines
  analysent en périodique. `dwtmode` lit et pose le mode, mais refuse
  tout ce qui n'est pas `'per'` au lieu d'analyser autrement que promis ;
  `wextend`, lui, connaît les neuf prolongements.
- **`icwt`** ne rend que ce que les échelles demandées couvrent : la
  composante continue et le hors-bande sont perdus, ce qui est fidèle à
  ce que la transformée a gardé. Là où MATLAB emploie un banc de filtres
  analytique, MatLibre mesure le filtre que forment analyse et somme,
  puis l'inverse dans sa bande — quelques centièmes d'erreur relative
  loin des bords.
- **`wfbmesti`** sous-estime H d'environ cinq centièmes en dessous de
  0,5 : la relation d'échelle ne s'établit qu'aux niveaux grossiers, et
  la régression ne garde que les octaves du milieu.
- **`wvarchg`** choisit le nombre de ruptures avec une pénalité de
  4 log(n), deux fois celle du critère bayésien : celle-ci laissait
  passer une découpe de temps en temps sur du bruit pur.
- **Arbres de paquets** : MATLAB rend un objet `wptree` à méthodes ;
  MatLibre rend une structure de champ `type` valant `'wptree'`, dont
  `donnees` porte un nœud par case et `noeuds` la liste de ceux qui
  existent. Les fonctions de MATLAB — `wpcoef`, `wpsplt`, `leaves` — la
  prennent telle quelle ; `read`, `write`, `plot` et `drawtree` n'ont pas
  d'équivalent.
- **Bancs de filtres objets** : `cwtfilterbank` et `dwtfilterbank`
  n'existent pas ; `cwt` et `wavedec` prennent le nom de l'ondelette.
  `wcoherence`, `wsst`, `dualtree` et `dtfilters` manquent aussi, et
  `wavemngr` — la gestion d'une base d'ondelettes personnelles — n'a pas
  de sens ici, les familles étant construites plutôt que déclarées.

### Logique floue

- **Un système est une structure**, non un objet : `entrees` et `sorties`
  sont des cellules de variables, `regles` la matrice d'indices. Les
  fonctions modernes — `addInput`, `addMF`, `getTunableSettings` — la
  prennent telle quelle, mais la notation à points de MATLAB
  (`fis.Inputs(1).MembershipFunctions(2).Parameters`) n'existe pas.
- **`evalfis`** accepte les deux ordres d'arguments, le système se
  reconnaissant à ce qu'il est une structure.
- **`tunefis`** ne connaît que le simplexe de Nelder-Mead sur le vecteur
  des paramètres. La recherche par motifs, le recuit et les algorithmes
  génétiques de MATLAB savent sortir d'un minimum local ; celui-ci non.
  Il ne rend jamais un système plus mauvais que celui de départ.
- **`convertToSugeno`** remplace chaque modalité de sortie par son
  centre défuzzifié : la traduction est fidèle règle par règle, non point
  par point, et la sortie diffère donc de celle du Mamdani.
- **Pas de logique floue de type 2** : `mamfistype2`, `sugfistype2` et
  `convertToType2` manquent, ainsi que les arbres `fistree`.
- **`findcluster`** calcule et trace au lieu d'ouvrir une application ;
  `fuzzyLogicDesigner`, `ruleedit` et `mfedit` n'ont pas d'équivalent.

### Statistiques et apprentissage

- **Objets de modèle** : `fitlm` rend un objet `LinearModel` comme
  MATLAB — `Coefficients` en table (`Estimate`, `SE`, `tStat`,
  `pValue`), `Rsquared.Ordinary`, `Formula.Terms`, diagnostics, méthodes
  `predict`, `feval`, `random`, `coefCI`, `coefTest`, `anova` —, mais
  sans ses méthodes graphiques (`plot`, `plotResiduals`...), sans
  `step`, `addTerms`, `removeTerms`, sans `RobustOpts` ni `HatMatrix`.
  Les autres modèles — `ClassificationSVM`, `GeneralizedLinearModel`,
  `LinearMixedModel`... — sont encore des structures portant les mêmes
  champs, avec une fonction `predict` commune qui reconnaît le modèle à
  son champ `type` ; leurs `Coefficients` sont un vecteur, non une table.
- **`fitlme`** n'ajuste que les intercepts aléatoires — la forme
  `(1|g)` —, avec un ou plusieurs facteurs croisés. Les pentes
  aléatoires, `(x|g)`, et les modèles emboîtés ne le sont pas.
- **Formules de Wilkinson** : `fitlm` les lit (`+`, `-`, `*`, `:`,
  `^` sur une variable, `- 1`), mais pas la puissance d'une somme,
  `(A + B)^2`. `fitlme` ne lit que des termes séparés par `+`, et
  `fitglm` prend une matrice.
- **`nlinfit`** suit l'algorithme et les réglages de MATLAB
  (`statset('nlinfit')`, avertissements compris), mais refuse en le
  disant l'ajustement robuste (`Robust`), les poids (`Weights`) et les
  modèles d'erreur autres que `'constant'`.
- **`pca`** refuse en le disant les poids d'observation (`Weights`), un
  vecteur de `VariableWeights`, `Rows','pairwise'` et l'algorithme `als`.
- **`anova` d'un `LinearModel`** calcule les sommes de carrés de types
  1, 3 et `'h'`, non le type 2 ; le résumé n'a pas les lignes d'erreur
  d'ajustement et d'erreur pure.
- **`polytool` et `stepwise`** ne sont pas interactifs : MatLibre mène la
  procédure et rend le résultat, là où MATLAB ouvre une fenêtre où l'on
  ajoute et retire les termes à la main.
- **`eig(A,B)`** passe par la réduction de Cholesky quand B est
  symétrique définie positive, et par `B\A` sinon : une matrice B
  singulière — que MATLAB traite par la décomposition QZ, avec des
  valeurs propres infinies — n'est pas admise.

### Robustesse

Les noms sont tous présents ; ce qui suit est ce que la représentation
de MatLibre ne fait pas comme celle de MathWorks.

- **Pas de forme LFT.** MATLAB range une incertitude en transformation
  fractionnaire linéaire, ce qui rend l'analyse mu exacte. MatLibre garde
  la dépendance elle-même — la fonction des paramètres —, ce qui accepte
  une division ou une racine que la forme LFT ne représenterait qu'au
  prix d'un développement. En contrepartie, `wcgain`, `robstab` et leurs
  voisines balaient le domaine — sommets, tirages, descente locale — et
  rendent donc un **minorant** du pire cas, exact quand la dépendance est
  monotone, là où MATLAB rend un majorant par mu. Chaque fiche le dit.
- **`mussv` borne, il ne calcule pas.** La borne haute vient de la mise à
  l'échelle d'Osborne, la borne basse d'une recherche de phase ; elles se
  rejoignent sur un bloc plein et sur une structure diagonale de trois
  blocs au plus, non en général.
- **`dksyn` à D constant.** L'itération D-K emploie une mise à l'échelle
  constante en fréquence, non un ajustement rationnel de D : le
  correcteur trouvé est un peu moins bon, et d'ordre plus bas.
- **`hinfstruct` par le simplexe.** Le réglage d'un correcteur structuré
  passe par Nelder-Mead sur les paramètres, non par la méthode non lisse
  de MATLAB : plus lent, sans garantie d'optimum, mais applicable à
  n'importe quelle structure.
- **`iconnect` n'existe pas.** Les schémas s'assemblent par `sysic` ou
  par `connect`.

### Cartographie

- **Géodésie** : `distance`, `azimuth` et `reckon` suivent la forme de
  MATLAB — arc en degrés sur la sphère unité, longueur dans l'unité du
  demi-grand axe sur un ellipsoïde — ; sur l'ellipsoïde, la méthode de
  Vincenty (1975), au dixième de millimètre, qui ne converge pas pour
  deux points presque antipodaux : `distance` le dit par une erreur, là
  où MATLAB rend le résultat. La loxodromie (`'rh'`) n'est calculée que
  sur la sphère.
- **`areaint` rend l'aire exacte** du polygone à côtés de grand cercle.
  MATLAB intègre par trapèzes : sa documentation rend 0.0792 pour un
  fuseau de 30 degrés décrit avec des sommets tous les 30 degrés, dont
  l'aire exacte, 1/12, est ce que rend MatLibre.
- **`referenceEllipsoid`** connaît WGS84, GRS80, Hayford (international),
  Bessel et Clarke 1866, ou un vecteur [a e] ; pas `referenceSphere`, ni
  la base des codes EPSG. Les projections (`projcrs`, `projfwd`,
  `mfwdtran`) manquent ; `deg2utm` et `distanceGC` sont propres à
  MatLibre.

### Bio-informatique

- **`nwalign` et `swalign`** font les alignements de MATLAB — matrices
  BLOSUM45, 50, 62, 80, 90, PAM250 et NUC44, trous affines, score en
  bits —, sans le tracé de `Showscore`. Les autres matrices (`blosum(30)`,
  `pam(120)`...) sont refusées. `multialign`, `seqpdist` et les arbres
  phylogénétiques manquent.

### Aérospatial

- **`atmosisa`** couvre l'atmosphère type de -5 km à la mésopause
  (84,852 km), viscosités comprises ; `atmoscoesa`, `atmosnonstd` et les
  modèles de vent manquent.

### Radar et réseaux d'antennes

- **L'équation du radar** suit les signatures de MATLAB : `radareqpow`,
  `radareqrng` et `radareqsnr` prennent `RCS`, `Ts`, `Gain` (un gain ou
  deux, émission et réception), `Loss`, `CustomFactor`,
  `AtmosphericLoss`, `PropagationFactor` et `unitstr`, monostatique ou
  bistatique ; les exemples de MathWorks sont retrouvés aux chiffres
  imprimés. Les objets système (`phased.ULA`, `phased.MUSICEstimator`,
  `phased.RangeDopplerResponse`...) n'existent pas.
- **Estimation de direction** : `steervec` (réseau quelconque, phases
  quantifiées), `sensorcov`, `musicdoa`, `rootmusicdoa` et `espritdoa`
  suivent MATLAB ; `espritdoa` refuse en le disant une pondération des
  lignes (`RowWeighting`) autre que un. Avec une covariance exacte,
  `rootmusicdoa` rend les angles à 1e-7 près seulement : ses racines sont
  doubles sur le cercle unité, ce qui coûte la moitié des chiffres.

### Radiofréquences et antennes

- **Conversions de paramètres** : `s2z`, `z2s`, `s2y`, `y2s`, `s2abcd`,
  `abcd2s`, `gammain` et `gammaout` prennent des tableaux N x N x K, comme
  MATLAB ; l'objet `sparameters`, la lecture des fichiers Touchstone et
  les objets de circuit (`rfckt`, `circuit`) manquent.
- **Pas d'objets d'antenne** : `dipole`, `patchMicrostrip` et le calcul
  par la méthode des moments (impédance, courants, couplage) de l'Antenna
  Toolbox n'existent pas. MatLibre calcule les diagrammes analytiques —
  dipôle de longueur quelconque, facteur de réseau — et en tire
  directivité et ouverture, conformes à Balanis.

### Traitement du signal en temps réel

- **`firls`** calcule les moindres carrés intégrés en forme fermée, types
  I à IV et transformateur de Hilbert, comme MATLAB ; l'option
  `'differentiator'`, qui pondère l'erreur en 1/f², est refusée en le
  disant (`firpm` la connaît).
- **Pas d'objets système** (`dsp.FIRFilter`, `dsp.AudioFileReader`,
  `dsp.SpectrumAnalyzer`...) : le traitement par blocs s'écrit avec les
  fonctions.

### Audio

- **Descripteurs** : `spectralCentroid` et `zerocrossrate` suivent MATLAB
  — trames de 30 ms recouvertes de 20 ms, fenêtre rectangulaire, spectre
  de puissance ; méthodes `'difference'` et `'comparison'`, niveau, seuil,
  état initial. Le spectre d'une trame est |FFT|² sur les raies de 0 à
  fs/2. `audioFeatureExtractor`, `mfcc`, `melSpectrogram`, `pitch` et les
  autres descripteurs spectraux manquent ; `mfccSimple` en tient lieu.

### Communications sans fil

- **`ofdmmod` et `ofdmdemod`** suivent MATLAB : sous-porteuses de la plus
  négative à la plus positive, porteuses nulles, pilotes, préfixe variable
  d'un symbole à l'autre, fenêtre avancée dans le préfixe avec la rotation
  de phase compensée. Le suréchantillonnage (`OversamplingFactor` autre
  que un) est refusé en le disant.
- **`qammod` et `qamdemod`** placent les symboles comme MATLAB — le
  symbole 0 en haut à gauche, en descendant chaque colonne —, en ordre
  binaire, de Gray ou personnalisé, avec `UnitAveragePower` et l'entrée
  ou la sortie en bits. Les constellations en croix (M = 8, 32, 128...) et
  les sorties souples (`'llr'`, `'approxllr'`) sont refusées en le disant.

### Vision par ordinateur

- **Les points sont des tableaux**, non des objets `cornerPoints` : les
  détecteurs rendent les positions [x y] et la métrique, que
  `selectStrongest` sait trier. `detectHarrisFeatures` et
  `detectMinEigenFeatures` lisent `MinQuality`, `FilterSize` et `ROI`,
  retiennent un seul pixel par plateau et affinent la position au
  sous-pixel par une parabole dans chaque direction — la méthode de
  MATLAB n'est pas documentée, et les positions peuvent différer au
  dixième de pixel près.
- **`estimateGeometricTransform2D`** est robuste par défaut, comme MATLAB
  (MSAC, `MaxDistance` 1,5 pixel, `MaxNumTrials`, `Confidence`), et
  connaît les quatre types ; elle rend la matrice 3 x 3, non l'objet
  `rigid2d`, `affine2d` ou `projective2d`.
- **`disparityBM` n'a pas les seuils d'OpenCV** (`UniquenessThreshold`,
  `TextureThreshold`, `ContrastThreshold`) : dans une zone sans texture,
  où plusieurs décalages s'apparient aussi bien, le plus petit l'emporte,
  là où MATLAB marque le pixel comme non fiable.

### Robotique

- **Quaternions** : `quatmultiply`, `quatdivide`, `quatconj`,
  `quatnormalize`, `quatinv`, `quatrotate`, `quatnorm` et `quatmod`
  suivent l'Aerospace Toolbox, ligne par ligne sur des tableaux M x 4 :
  `quatdivide(q,r)` rend inv(r) x q, `quatrotate` fait une rotation
  passive et `quatnorm` rend la somme des carrés. L'objet `quaternion`
  n'existe pas.
- **Trajectoires** : `cubicpolytraj`, `quinticpolytraj` et `trapveltraj`
  rendent la forme `pp` de MATLAB, que `ppval` évalue. Sans paramètre,
  `trapveltraj` prend une durée d'un par segment et une rampe d'un tiers
  du temps — MATLAB ne documente pas sa règle par défaut, les profils
  peuvent donc différer quand on ne fixe rien.
- **Arbres de corps rigides** : `rigidBodyTree` lit les URDF
  (`importrobot`) et porte la cinématique et la dynamique (`massMatrix`,
  `inverseDynamics`, `gravityTorque`, `forwardDynamics`) ; la détection de
  collisions (`checkCollision`) manque. `ikine2R`, `fkine2R` et
  `jacobian2R` sont propres à MatLibre.

### Identification de systèmes

- **Critères** : `aic` rend par défaut le critère normalisé nAIC, comme
  MATLAB, et `Report.Fit` porte `FitPercent`, `LossFcn`, `MSE`, `FPE`,
  `AIC`, `AICc`, `nAIC` et `BIC` selon les formules de sa documentation.
- **Estimation** : ARX par moindres carrés sur les échantillons qui ont
  tout leur passé ; ARMAX, OE, BJ et PEM minimisent l'erreur de
  prédiction avec des conditions initiales nulles, par Levenberg-Marquardt.
  L'option `InitialCondition` de MATLAB (`'estimate'`, `'backcast'`) n'est
  pas faite : sur des données courtes, les estimations diffèrent des
  siennes du poids des premiers échantillons.

### Navigation, fusion de capteurs, commande prédictive

- **Fonctions propres à MatLibre** : `haversine`, `azimuthTo`, `astar`,
  `ekfPredict`, `ekfUpdate`, `kalmanFilter`, `madgwickUpdate`,
  `complementaryFilter` et `trackAssign` rendent des tableaux ; les objets
  de MATLAB (`trackingEKF`, `trackingKF`, `imufilter`, `ahrsfilter`,
  `plannerAStarGrid`, `occupancyMap` complet) n'existent pas.
  `assignmunkres` suit la signature de MATLAB.
- **`trackAssign`** affecte au plus proche voisin global, exactement, par
  l'algorithme de Munkres ; `madgwickUpdate` suit le filtre de Madgwick
  (2010) au dernier chiffre près du paquet Python `ahrs`.
- **Commande prédictive** : `mpcSetup`, `mpcmove` et `mpcsim` traitent une
  entrée et une sortie, sans l'objet `mpc` de MATLAB : pas de poids sur
  les variations de commande, ni de contraintes sur les sorties. Les
  bornes de commande sont respectées exactement, par `quadprog`.

### Lidar, véhicule, conduite automatisée

- **ICP point à point** (`icpRegister`, en deux dimensions) : la
  transformation est exacte quand les appariements initiaux sont justes ;
  plus loin, sur une courbe échantillonnée régulièrement, il s'arrête dans
  le minimum local où les points ont glissé d'un pas. `pcregistericp` de
  la boîte vision traite les nuages 3-D.
- **Fonctions d'école** : `bicycleModel` (cinématique, pas d'Euler),
  `tireForce` (formule magique de Pacejka à quatre coefficients),
  `longitudinal`, `purePursuit`, `smoothPath`, `laneOffset` et
  `timeToCollision` sont propres à MatLibre ; les blocs et objets du
  Vehicle Dynamics Blockset et de l'Automated Driving Toolbox
  (`drivingScenario`, `referencePathFrenet`, `lateralControllerStanley`)
  manquent.

### Apprentissage profond, renforcement, analyse de texte

- **Convolution** : `dlconv` et `convolution2dLayer` calculent, comme
  MATLAB, Keras, PyTorch et ONNX, une corrélation — le filtre n'est pas
  retourné, comme dans `filter2` et non dans `conv2` : des poids appris
  ailleurs donnent les mêmes sorties. L'import et l'export de réseaux
  (`importONNXNetwork`, `importKerasNetwork`, `exportONNXNetwork`)
  manquent.
- **Renforcement** : `gridworld`, `pasGrille`, `qlearning`, `sarsa` et
  `greedyPolicy` sont propres à MatLibre et tabulaires : ils rendent une
  table Q. Les agents et environnements de MATLAB (`rlQAgent`,
  `rlDQNAgent`, `rlPPOAgent`, `rlFunctionEnv`, `train`) n'existent pas.
- **Documents** : un document est une cellule de mots, non un objet
  `tokenizedDocument`, et le sac de mots est le couple
  `[C, V] = bagOfWords(...)` (effectifs, vocabulaire), non un objet.
  `tokenizedDocument` d'un tableau de textes rend un document par texte.
  `normalizeWords` fait la racinisation de Porter, pour l'anglais : la
  lemmatisation (`'Style','lemma'`) et les autres langues sont refusées.
  `tfidf` et `editDistance` suivent les formules et les options de
  MATLAB. Pas de modèles de thèmes (`fitlda`, `fitlsa`) ni de plongements
  de mots (`wordEmbedding`).

### Maintenance prédictive, imagerie médicale

- **Maintenance prédictive** : `faultFeatures`, `healthIndicator`,
  `rulDegradation` et `rulSimilarity` sont propres à MatLibre et rendent
  des nombres et des structures ; `rulDegradation` extrapole la droite
  des moindres carrés. Les modèles de durée de vie de MATLAB
  (`linearDegradationModel`, `exponentialDegradationModel`,
  `residualSimilarityModel`, avec `fit` et `predictRUL`) et le Diagnostic
  Feature Designer manquent.
- **Imagerie médicale** : `radonTransform` et `iradonTransform` appellent
  `radon` et `iradon` ; `diceIndex`, `hausdorffDist` et `windowLevel` sont
  propres à MatLibre. Les objets `medicalVolume` et `medicalImage` et la
  lecture DICOM (`dicomread`, `dicominfo`) manquent.

### Virgule fixe, Stateflow, Simscape

- **Virgule fixe** : `fi`, `numerictype` et `fimath` suivent
  Fixed-Point Designer — six arrondis, saturation ou repli, pleine
  précision des sommes et des produits —, mais les entiers stockés sont
  des doubles : au-delà de 53 bits, les derniers se perdent. `quantizer`,
  `quantize`, les fonctions CORDIC (`cordicsincos`, `cordicsqrt`...),
  `fiaccel` et le Fixed-Point Tool manquent.
- **Stateflow** : une machine se construit par des fonctions (`sfchart`,
  `sfstate`, `sftransition`...), non dans l'éditeur graphique ; l'API
  d'objets de MATLAB (`sfnew`, `sfroot`, `Stateflow.State`) n'existe pas.
  Les étiquettes s'écrivent dans la syntaxe de Stateflow,
  `evenement[condition]{action de condition}/action de transition`.
- **Circuits** : `circuit`, `solveDC` et `solveTransient` sont propres à
  MatLibre et ne traitent que des réseaux linéaires (résistances,
  condensateurs, bobines, sources). L'intégration suit la règle des
  trapèzes de SPICE, au départ de condensateurs déchargés et de bobines
  sans courant ; pas d'analyse en fréquence, ni de composants non
  linéaires (un schéma Simulink les prend), ni de langage Simscape
  (`.ssc`, `ssc_build`). Les blocs
  Simscape des schémas Simulink sont décrits avec Simulink.
- **Le bloc Gain** en `Matrix(K*u)` prend une matrice n×q et rend une
  matrice m×q. Un signal [1 N] y passe pour un vecteur, comme un [N 1] :
  MatLibre ne distingue pas un vecteur sans orientation — une constante
  `[1 2 3]` — d'une matrice d'une ligne, dont la page ne dit pas le sort.
- **Signal Specification** qui annonce une autre période que celle de son
  entrée : le diagnostic `SigSpecEnsureSampleTimeMsg` (`'warning'`
  d'office) le dit, et le signal passe comme il est. Une constante, de
  période `Inf`, va avec toute période annoncée : les pages n'en disent
  rien. Celle du diagnostic ajoute que son réglage est ignoré quand
  « Default parameter behavior » vaut « Tunable », sans dire ce qui se
  passe alors ; MatLibre le suit toujours.
- **Composants non linéaires des schémas Simulink** : `diode`,
  `electricalswitch`, `nchannelmosfet`, `npnbipolartransistor`,
  `translationalhardstop`, `rotationalhardstop`, `translationalfriction` et
  `rotationalfriction` suivent les équations de leurs pages de référence.
  La méthode de Newton les résout avec le réseau à chaque évaluation, et le
  solveur à pas variable localise le seuil d'une diode, d'un interrupteur ou
  d'une butée sans transition. Ce que les pages ne disent pas, et ce que
  MatLibre fait :
  - butée, modèle par défaut : la page dit que l'effort monte « smoothly »
    à travers la région de transition, sans écrire la courbe ; c'est ici
    `3 z^2 - 2 z^3`. Le modèle « Based on coefficient of restitution » est
    refusé ;
  - la position de départ d'une butée se donne par `x` (ou `phi`), 0 d'office ;
  - MOSFET : la page n'écrit le courant que pour une tension drain-source
    positive ; en dessous, le drain et la source s'échangent. Le gain tiré de
    `RDS_on`, `Ids` et `Vgs` est celui de l'équation de la région linéaire,
    sans retrancher `RS` et `RD`. La conductance GMIN en parallèle au canal
    vaut `1e-12` S. Une capacité drain-source négative (`Coss < Crss`, le cas
    des valeurs d'office) compte pour zéro. Trois bornes, sans diode de
    structure : on la pose à côté ;
  - une bobine ou un transistor avec une diode bloquée font un modèle très
    raide : prendre `ode15s`, `ode23t` ou `ode23tb`, qui dérivent la tangente
    exacte du réseau ; `ode45` peut y passer un temps démesuré ;
  - transistor NPN : le courant de saturation tiré de `Vbe` et `Ib` est celui
    de l'équation de la base, jonction du collecteur bloquée. Ni temps de
    transit, ni dépendance à la température ;
  - les pages des deux transistors ne donnent pas les noms de leurs
    paramètres : ceux de MatLibre abrègent les libellés.

### Calcul parallèle, base de données, acquisition, instruments

- **Calcul parallèle** : un pool de fils sur une machine ; le corps d'un
  `parfor` voit les fonctions locales du fichier qui le contient. Les
  travailleurs ne survivent pas d'une boucle à l'autre : chaque `parfor`
  en démarre de neufs, une dizaine de millisecondes de coût fixe. Comme
  sous MATLAB, les objets « handle » et les `containers.Map` y entrent et en
  sortent par copie, chaque ouvrier tire ses propres nombres aléatoires, et
  ce qu'il affiche paraît chez l'appelant. Manquent : `gpuArray`,
  `parallel.pool.DataQueue`, `PollableDataQueue` et `parallel.pool.Constant`,
  `afterEach` et `afterAll` ; `distributed` est l'identité. Les pages ne
  disent pas, et c'est un choix d'ici :
  - un `parfor` qui tourne sur place (un seul tour, un seul ouvrier, un
    corps que MATLAB refuserait de classer, comme celui qui efface un
    élément, `A(i) = []`) travaille aussi sur des copies des objets, part à
    chaque tour de temporaires effacées et ne rend rien s'il échoue, pour
    que le résultat ne dépende pas du nombre de cœurs.
    Restent partagés, dans une boucle non classable, les objets que contient
    une variable que le corps écrit : `c{4 - k}.n = 1` change celui de
    l'appelant ;
  - un `parfor` sur une colonne, `(1:3)'`, n'a qu'un tour, celui de `for` ;
    la page demande des entiers un à un ;
  - la copie d'un objet qu'un ouvrier reçoit meurt sans sa méthode `delete`.
    Les ouvriers de MATLAB sont d'autres processus ; ceux d'ici partagent les
    fichiers ouverts de l'appelant, que ce `delete` fermerait. Un `fclose` ou
    un `delete` que le corps écrit lui-même agit, lui, sur ces fichiers ;
  - un tour rend l'état de ses objets à la fin de ce tour, même si le même
    ouvrier les change au suivant ;
  - écrire une entrée d'une `containers.Map`, `m(k) = v`, change la copie de
    l'ouvrier et ne revient pas ;
  - le texte qu'affiche un tour paraît entier, sans en-tête, quand ce tour
    finit ; celui d'un ouvrier de `spmd`, sous « Worker 1: », à la fin du
    bloc ;
  - `saveobj`, `loadobj` et les propriétés `Transient` n'interviennent pas :
    la copie est entière.
- **Base de données** : `dbTable`, `dbSelect`, `dbGroupSum`... sont des
  tables en mémoire propres à MatLibre, sauvées en CSV (RFC 4180, nombres
  à dix-sept chiffres). L'interface SQL de la Database Toolbox
  (`database`, `sqlite`, `fetch`, `sqlread`, `sqlwrite`, `execute`)
  manque.
- **Acquisition** : la session de `daq` est simulée — chaque voie est une
  fonction du temps — et son horloge avance d'une lecture à l'autre. Les
  fonctions de MATLAB (`addinput`, `read`, `write`, `start`) manquent :
  `addAnalogInput`, `readData` et `writeData` en tiennent lieu.
- **Instruments** : `visadev`, `writeline`, `readline` et `writeread`
  suivent MATLAB, mais l'instrument est simulé (un multimètre et une
  alimentation SCPI). `tcpclient`, `tcpserver`, `echotcpip`, `serialport`
  et `serialportlist` sont de vraies liaisons. Manquent : VISA et GPIB
  réels, `udpport`, `tcpclientfind`, `tcpserverfind`, `serialportfind`,
  `readbinblock` et `writebinblock`.
  - Les rappels (`BytesAvailableFcn`, `ConnectionChangedFcn`) partent
    pendant `pause`, `drawnow`, `uiwait`, à l'invite de la console et au
    repos dans le bureau, mais pas entre deux instructions ;
    `ErrorOccurredFcn` se garde sans être appelée ;
  - au bout du délai, `read` rend ce qui est arrivé, avec l'avertissement
    « 'tcpclient' unable to read all requested data. » : la page dit
    seulement que l'attente s'arrête ;
  - les pages ne donnent ni le texte ni l'identifiant des erreurs de
    connexion et d'écriture : ceux de MatLibre sont les siens ;
  - un second client d'un `tcpserver` attend que le premier parte ;
  - `clear` ferme la liaison même si son rappel nomme l'objet
    (`@(~,~) readline(t)`), mais pas si l'objet est pris plus loin, dans
    un champ ou par une fonction imbriquée : il faut alors `delete(t)` ;
  - chaque `pause` ou `drawnow` traite ce qui est arrivé à son début, et
    ne dépasse son délai que d'un rappel ;
  - l'écriture sur un port série s'arrête toujours au bout de `Timeout`
    (`EnableWriteTimeout` manque).

### Coder, Compiler

- **Coder** : l'arithmétique entière du C produit se calcule en double,
  puis s'arrondit et sature comme MATLAB ; pour `int64` et `uint64`,
  au-delà de 2^53, le dernier chiffre peut se perdre là où MATLAB est
  exact.
  La puissance d'une matrice (`A^2`, que MATLAB Coder traduit) et les
  divisions de matrices ne se traduisent pas : `codegen` les refuse, avec
  la ligne.
- **Compiler** : `mcc -m` fabrique un lanceur qui appelle l'interpréteur
  MatLibre — l'équivalent du MATLAB Runtime, qu'il faut installer — et
  non un binaire autonome. Options reconnues : `-m`, `-o`, `-d`, `-a`,
  `-v` ; les autres (`-W`, `-T`, `-R`...), les bibliothèques partagées et
  `compiler.build` sont refusés ou absents.

### Calcul

- **Décomposition de Schur** : `schur` (formes réelle et complexe), `hess`
  et `sylvester` sont là, écrits à la main ; `ordschur` (réordonner la
  forme) et `qz` (la forme généralisée) manquent encore.
- **Puissances de matrices** (`^`) : la page « mpower » dit que `s^A`
  passe par les valeurs propres, sans parler d'une matrice défective, qui
  n'a pas de base de vecteurs propres ; MatLibre calcule alors
  `expm(log(s)*A)`, qui en est la définition. Choix d'ici, que la page ne
  décrit pas : une matrice à la fois singulière et défective, élevée à une
  puissance non entière, rend `NaN`, comme une matrice qui contient `NaN`
  ou `Inf` ; et une matrice d'entiers rend un `double`. `sqrtm` suit la
  même règle, et `logm` d'une matrice singulière contient des `NaN` : les
  pages disent seulement que le résultat peut ne pas exister. Elles disent
  aussi qu'un avertissement s'affiche, ce que MatLibre ne fait pas.
  Autre choix : une valeur propre négative multiple, que l'arrondi sépare de
  part et d'autre de l'axe réel négatif, se prend d'un seul côté de cet axe,
  au-dessus pour une matrice réelle (la racine de -1 est `1i`). Une paire
  conjuguée si proche de l'axe qu'il ne reste pas trois chiffres justes à sa
  racine est prise pour une telle valeur.
  Et une valeur propre de -1e-16, zéro à l'arrondi près, se prend positive :
  la racine d'une covariance singulière est réelle.
- **La classe `single`** : les opérateurs la gardent, complexes compris,
  mais `inv`, `\`, `det`, `eig`, `svd`, `norm`, `expm`, `fft`, `kron` et
  quelques autres rendent un `double` quand leur argument est `single`.
- **Matrices creuses** : elles existent, mais les factorisations creuses
  (`chol`, `lu`, `qr` creux) travaillent en dense, et `A\b` creux, au-delà
  de deux cents inconnues, est itératif — BiCGSTAB sans préconditionneur,
  arrêté à un résidu relatif de 1e-12 — : la solution est juste à 1e-10
  environ, non à la précision machine du solveur direct de MATLAB.
- **`format short`** suit MATLAB pour les cas courants : dix colonnes par
  nombre, facteur commun d'une matrice (« 1.0e+03 * ») dès mille ou sous
  un millième, entiers mêlés de `NaN` ou `Inf` sans décimales, un entier
  d'un milliard ou plus en notation exponentielle, complexes
  `1.0000 + 2.0000i`. La largeur des colonnes d'entiers de plus de cinq
  chiffres n'a pas été confrontée à MATLAB.
- **Précision variable** (`vpa`) et calcul symbolique complet : la boîte
  Symbolique couvre le dérivé, l'intégré simple et la résolution
  polynomiale, non l'algèbre générale.
