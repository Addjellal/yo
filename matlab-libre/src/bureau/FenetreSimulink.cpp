// FenetreSimulink.cpp — l'éditeur Simulink du bureau.
#include "FenetreSimulink.h"

#include <QAction>
#include <QGuiApplication>
#include <QDockWidget>
#include <QComboBox>
#include <QFileDialog>
#include <QFrame>
#include <QEvent>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QLabel>
#include <QTimer>
#include <QLineEdit>
#include <QListWidget>
#include <QPalette>
#include <QPushButton>
#include <QKeySequence>
#include <QKeyEvent>
#include <QScreen>
#include <QStatusBar>
#include <QToolBar>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QSet>
#include <functional>
#include <algorithm>
#include <QVBoxLayout>
#include <QWidget>

#include "Ruban.h"
#include "Theme.h"
#include "DialogueBloc.h"
#include "DialogueConfiguration.h"
#include "EditeurMasque.h"
#include "ToileSimulink.h"

namespace {

// La bibliothèque, rangée comme celle de Simulink : par ce que le bloc
// fait, non par ordre alphabétique. Les paramètres donnés sont ceux
// qu'ADD_BLOCK reconnaît, avec une valeur par défaut qui simule.
const BlocBibliotheque blocs[] = {
    {"Sources", "constant", "Une valeur constante", "'Value', 1"},
    {"Sources", "enumeratedconstant", "Un membre d'une énumération, constant",
     "'Value', 'SlDemoSign.Positive'"},
    {"Sources", "step", "Un échelon à l'instant dit", "'Time', 1, 'After', 1"},
    {"Sources", "ramp", "Une rampe de pente donnée", "'Slope', 1"},
    {"Sources", "sine", "Une sinusoïde", "'Amplitude', 1, 'Frequency', 1"},
    {"Sources", "inport", "L'entrée du modèle, vue par LINMOD", "'Port', 1"},
    {"Sources", "fromworkspace", "Un signal lu dans l'espace de travail",
     "'VariableName', 'signal'"},
    {"Sources", "fromspreadsheet", "Un signal lu dans un tableur (CSV)",
     "'FileName', 'signal.csv'"},
    {"Sources", "repeatingsequenceinterpolated", "Une séquence datée, répétée",
     "'tsamp', 0.01"},
    {"Sources", "signaleditor", "Rejoue un scénario : un Dataset d'un fichier MAT",
     "'FileName', 'scenario.mat'"},
    {"Sources", "clock", "Le temps de la simulation", ""},
    {"Sources", "digitalclock", "Le temps, échantillonné", "'SampleTime', 0.1"},
    {"Sources", "pulsegenerator", "Un train d'impulsions",
     "'Amplitude', 1, 'Period', 1, 'PulseWidth', 50"},
    {"Sources", "repeatingsequence", "Une séquence périodique",
     "'rep_seq_t', [0 1 2], 'rep_seq_y', [0 1 0]"},
    {"Sources", "randomnumber", "Un bruit gaussien", "'Seed', 0, 'SampleTime', 0.1"},
    {"Sources", "uniformrandomnumber", "Un bruit uniforme",
     "'Seed', 0, 'SampleTime', 0.1"},
    {"Sources", "chirp", "Une sinusoïde dont la fréquence croît", "'f1', 0.1, 'T', 10, 'f2', 1"},
    {"Sources", "signalgenerator", "Sinus, carré, dent de scie ou bruit",
     "'WaveForm', 'square', 'Units', 'Hertz'"},
    {"Sources", "bandlimitedwhitenoise", "Un bruit blanc de puissance donnée",
     "'Cov', 0.1, 'Ts', 0.01"},
    {"Sources", "counterlimited", "Compte jusqu'à sa limite, puis repart de zéro",
     "'uplimit', 7"},
    {"Sources", "counterfreerunning", "Compte sans fin, modulo 2^NumBits", "'NumBits', 8"},
    {"Sources", "repeatingsequencestair", "Une suite de valeurs, tour à tour",
     "'OutValues', [3 1 4 2 1]"},
    {"Sources", "ground", "Un zéro, pour une entrée qu'on ne veut pas laisser en l'air",
     ""},

    {"Opérations", "gain", "Multiplie par un gain", "'Gain', 1"},
    {"Opérations", "bias", "Ajoute une constante", "'Bias', 0"},
    {"Opérations", "sum", "Somme ses entrées, selon les signes", "'Signs', '+-'"},
    {"Opérations", "product", "Multiplie ses entrées", ""},
    {"Opérations", "abs", "Valeur absolue", ""},
    {"Opérations", "sign", "Le signe : -1, 0 ou 1", ""},
    {"Opérations", "complextorealimag", "Les parties réelle et imaginaire d'un complexe", ""},
    {"Opérations", "realimagtocomplex", "Un complexe, de ses parties réelle et imaginaire",
     ""},
    {"Opérations", "complextomagnitudeangle", "Le module et l'argument d'un complexe", ""},
    {"Opérations", "magnitudeangletocomplex", "Un complexe, de son module et de son argument",
     ""},
    {"Opérations", "math", "Carré, racine, exponentielle, logarithme, inverse",
     "'Operator', 'square'"},
    {"Opérations", "trigonometry", "Sinus, cosinus, tangente et leurs réciproques",
     "'Operator', 'sin'"},
    {"Opérations", "minmax", "Le plus petit ou le plus grand de ses entrées",
     "'Function', 'max'"},
    {"Opérations", "unaryminus", "L'opposé", ""},
    {"Opérations", "rounding", "Arrondit : floor, ceil, round, fix",
     "'Operator', 'floor'"},
    {"Opérations", "polynomial", "Évalue un polynôme en son entrée", "'coefs', [1 0 0]"},
    {"Opérations", "sqrt", "Racine carrée", ""},
    {"Opérations", "sinewavefunction", "A sin(F u + P) + B : l'entrée tient lieu de temps",
     "'Amplitude', 1, 'Frequency', 1"},
    {"Opérations", "permutedimensions", "Réordonne les dimensions de l'entrée",
     "'Order', [2 1]"},
    {"Opérations", "squeeze", "Ôte les dimensions de taille 1", ""},
    {"Opérations", "incrementrealworld", "u + 1, un entier se repliant", ""},
    {"Opérations", "decrementrealworld", "u - 1, un entier se repliant", ""},
    {"Opérations", "incrementstoredinteger", "Un pas de plus à l'entier stocké", ""},
    {"Opérations", "decrementstoredinteger", "Un pas de moins à l'entier stocké", ""},
    {"Opérations", "decrementtozero", "u - 1, sans descendre sous zéro", ""},
    {"Opérations", "sampletimemath", "L'entrée et w Ts, Ts sa période",
     "'TsampMathOp', '*', 'weightValue', 1"},
    {"Opérations", "minmaxrunningresettable", "Le plus grand ou le plus petit des u passés",
     "'Function', 'max'"},
    {"Opérations", "algebraicconstraint", "Rend z tel que son entrée f(z) s'annule",
     "'InitialGuess', 0"},
    {"Opérations", "dotproduct", "Le produit scalaire de ses deux entrées", ""},
    {"Opérations", "datatypeconversion",
     "Convertit le signal : entier, simple, booléen, virgule fixe", "'OutDataTypeStr', 'int8'"},
    {"Opérations", "datatypescalingstrip", "L'entier stocké d'une virgule fixe", ""},
    {"Matrices", "transpose", "La transposée : u.'", ""},
    {"Matrices", "hermitiantranspose", "La transposée conjuguée : u'", ""},
    {"Matrices", "creatediagonalmatrix", "La matrice de diagonale u : diag(u)", ""},
    {"Matrices", "extractdiagonal", "La diagonale principale, en vecteur", ""},
    {"Matrices", "matrixsquare", "u' * u", ""},
    {"Matrices", "crossproduct", "Le produit vectoriel de deux vecteurs à trois éléments", ""},
    {"Matrices", "identitymatrix", "Une matrice identité", "'OutputDimensions', 3"},
    {"Matrices", "expandscalar", "Une matrice dont chaque élément vaut le scalaire donné",
     "'ElementValue', 1, 'OutputDimensions', 3"},
    {"Matrices", "ishermitian", "Vrai si l'entrée est hermitienne", "'Mode', 'Hermitian'"},
    {"Matrices", "issymmetric", "Vrai si l'entrée est symétrique", "'Mode', 'Symmetric'"},
    {"Matrices", "istriangular", "Vrai si l'entrée est triangulaire", "'Mode', 'Upper'"},
    {"Matrices", "permutematrix", "Réordonne les lignes ou les colonnes selon P",
     "'mode', 'Rows'"},
    {"Matrices", "submatrix", "Des lignes et des colonnes contiguës de l'entrée",
     "'RowSpan', 'All rows', 'ColSpan', 'All columns'"},

    {"Logique", "logic", "ET, OU, NON, OU exclusif", "'Operator', 'AND'"},
    {"Logique", "relational", "Compare deux entrées", "'Operator', '<'"},
    {"Logique", "combinatoriallogic", "La ligne d'une table de vérité que désignent ses entrées",
     "'TruthTable', [0; 1]"},
    {"Logique", "switch", "Aiguille selon un seuil sur la deuxième entrée",
     "'Threshold', 0"},
    {"Logique", "comparetoconstant", "Compare l'entrée à une constante",
     "'relop', '>=', 'const', 0"},
    {"Logique", "comparetozero", "Compare l'entrée à zéro", "'relop', '>'"},
    {"Logique", "detectchange", "Vaut 1 quand l'entrée change", ""},
    {"Logique", "detectincrease", "Vaut 1 quand l'entrée augmente", ""},
    {"Logique", "detectdecrease", "Vaut 1 quand l'entrée diminue", ""},
    {"Logique", "intervaltest", "Vaut 1 quand l'entrée est dans l'intervalle",
     "'uplimit', 0.5, 'lowlimit', -0.5"},
    {"Logique", "intervaltestdynamic", "Vaut 1 quand u est entre les signaux lo et up", ""},
    {"Logique", "detectrisepositive", "Vaut 1 quand l'entrée devient positive", ""},
    {"Logique", "detectrisenonnegative", "Vaut 1 quand l'entrée devient positive ou nulle",
     ""},
    {"Logique", "detectfallnegative", "Vaut 1 quand l'entrée devient négative", ""},
    {"Logique", "detectfallnonpositive", "Vaut 1 quand l'entrée devient négative ou nulle",
     ""},
    {"Logique", "bitwiseoperator", "ET, OU, OU exclusif bit à bit sur des entiers",
     "'logicop', 'AND', 'BitMask', 15"},
    {"Logique", "bitset", "Met un bit à 1", "'iBit', 0"},
    {"Logique", "bitclear", "Met un bit à 0", "'iBit', 0"},
    {"Logique", "shiftarithmetic", "Décale les bits d'un entier", "'BitShiftNumber', 1"},

    {"Non-linéarités", "saturation", "Borne le signal",
     "'UpperLimit', 1, 'LowerLimit', -1"},
    {"Non-linéarités", "deadzone", "Annule une bande autour de zéro",
     "'UpperValue', 0.5, 'LowerValue', -0.5"},
    {"Non-linéarités", "quantizer", "Arrondit à un pas donné",
     "'QuantizationInterval', 0.5"},
    {"Non-linéarités", "lookup", "Interpole dans une table",
     "'BreakpointsData', [0 1 2], 'TableData', [0 1 4]"},
    {"Non-linéarités", "ratelimiter", "Borne la pente du signal",
     "'RisingSlewLimit', 1, 'FallingSlewLimit', -1"},
    {"Non-linéarités", "relay", "Bascule à deux seuils",
     "'OnSwitch', 0.5, 'OffSwitch', -0.5, 'OnOutput', 1, 'OffOutput', 0"},
    {"Non-linéarités", "hitcrossing", "Vaut 1 quand l'entrée franchit un seuil",
     "'HitCrossingOffset', 0"},
    {"Non-linéarités", "backlash", "Un jeu mécanique", "'BacklashWidth', 1"},
    {"Non-linéarités", "coulombfriction", "Frottement sec et visqueux",
     "'Offset', 1, 'Gain', 1"},
    {"Non-linéarités", "saturationdynamic", "Borne u entre les signaux lo et up", ""},
    {"Non-linéarités", "deadzonedynamic", "Annule u entre les signaux lo et up", ""},
    {"Non-linéarités", "ratelimiterdynamic", "Borne la pente de u entre les signaux lo et up",
     ""},
    {"Non-linéarités", "wraptozero", "L'entrée, ou zéro au-delà du seuil", "'Threshold', 255"},
    {"Non-linéarités", "directlookup", "L'élément de la table que l'entrée désigne",
     "'Table', [4 5 6 7]"},
    {"Non-linéarités", "lookup2d", "Interpole dans une table à deux entrées",
     "'BreakpointsForDimension1', [0 1], 'BreakpointsForDimension2', [0 1], "
     "'Table', [0 1; 1 2]"},
    {"Non-linéarités", "lookuptabledynamic", "Interpole x dans la table xdat, ydat de ses entrées",
     ""},
    {"Non-linéarités", "prelookup", "L'indice et la fraction de l'entrée parmi les points",
     "'BreakpointsData', [0 1 2 3]"},
    {"Non-linéarités", "interpolationusingprelookup",
     "Interpole une table aux indices et fractions de Prelookup",
     "'NumberOfTableDimensions', 1, 'Table', [0 1 4 9]"},
    {"Non-linéarités", "sinecosine", "sin(2 pi u) et cos(2 pi u), lus dans une table",
     "'Formula', 'sin(2*pi*u) and cos(2*pi*u)'"},

    // L'aiguillage fait voyager les signaux vecteurs : on les réunit, on
    // les sépare, on en prend des éléments, on les envoie au loin.
    {"Aiguillage", "mux", "Réunit ses entrées en un vecteur", "'Inputs', 2"},
    {"Aiguillage", "demux", "Sépare un vecteur en ses parties", "'Outputs', 2"},
    {"Aiguillage", "selector", "Choisit des éléments par leurs indices", "'Indices', 1"},
    {"Aiguillage", "concatenate", "Met ses entrées bout à bout", "'NumInputs', 2"},
    {"Aiguillage", "multiportswitch", "La première entrée choisit laquelle passe",
     "'Inputs', 2, 'DataPortOrder', 'Zero-based contiguous'"},
    {"Aiguillage", "multiportswitch", "L'élément de l'entrée que la commande désigne",
     "'Inputs', 1, 'DataPortOrder', 'Zero-based contiguous'",
     "simulink/Signal Routing/Index Vector"},
    {"Aiguillage", "environmentcontroller", "Rend l'entrée Sim en simulation", ""},
    {"Aiguillage", "bustovector", "Un bus de scalaires, en vecteur", ""},
    {"Aiguillage", "busassignment", "Remplace des éléments d'un bus par leur nom",
     "'AssignedSignals', 'signal1'"},
    {"Aiguillage", "reshape", "Change les dimensions du signal", ""},
    {"Aiguillage", "probe", "Mesure son entrée : largeur, période, complexité", ""},
    {"Aiguillage", "datatypeduplicate", "Exige que ses entrées soient d'un même type", ""},
    {"Aiguillage", "goto", "Envoie son entrée aux blocs From de même étiquette",
     "'GotoTag', 'A'"},
    {"Aiguillage", "from", "Rend le signal du Goto de même étiquette", "'GotoTag', 'A'"},
    {"Aiguillage", "gototagvisibility",
     "Ouvre à son système la portée d'un Goto « scoped » de même étiquette", "'GotoTag', 'A'"},
    {"Aiguillage", "signalconversion", "Laisse passer son entrée", ""},
    {"Aiguillage", "manualswitch", "L'une ou l'autre entrée, au choix", "'sw', '1'"},
    {"Aiguillage", "datastorememory", "Une mémoire partagée, désignée par son nom",
     "'DataStoreName', 'A', 'InitialValue', 0"},
    {"Aiguillage", "datastoreread", "Lit la mémoire partagée de son nom", "'DataStoreName', 'A'"},
    {"Aiguillage", "datastorewrite", "Écrit dans la mémoire partagée de son nom",
     "'DataStoreName', 'A'"},
    {"Aiguillage", "ratetransition", "Passe d'une période d'échantillonnage à une autre",
     "'OutPortSampleTime', 0.1"},
    {"Aiguillage", "ic", "Sa valeur au premier instant, puis son entrée", "'Value', 0"},
    {"Aiguillage", "width", "Le nombre d'éléments de son entrée", ""},
    {"Aiguillage", "buscreator", "Réunit ses entrées en un bus, chacune sous son nom",
     "'Inputs', 'a,b'"},
    {"Aiguillage", "busselector", "Reprend des éléments d'un bus par leur nom",
     "'OutputSignals', 'a'"},
    {"Aiguillage", "merge", "Rend la sortie du sous-système qui vient de calculer",
     "'Inputs', 2"},
    {"Aiguillage", "assignment", "Remplace des éléments de Y0 par ceux de U",
     "'IndexParamArray', {'1'}"},
    {"Aiguillage", "signalspecification", "Laisse passer en vérifiant dimensions et type", ""},
    {"Aiguillage", "variantsource", "Laisse passer l'entrée dont la condition est vraie",
     "'VariantControls', {'V == 1', 'V == 2'}"},
    {"Aiguillage", "variantsink", "Envoie son entrée à la sortie dont la condition est vraie",
     "'VariantControls', {'V == 1', 'V == 2'}"},

    {"Continu", "integrator", "Intègre : 1/s", "'InitialCondition', 0"},
    {"Continu", "secondorderintegrator", "Intègre deux fois : x et dx/dt",
     "'ICX', 0, 'ICDXDT', 0"},
    {"Continu", "secondorderintegratorlimited",
     "Intègre deux fois, x tenu entre ses bornes, dx/dt nul à la borne",
     "'UpperLimitX', 1, 'LowerLimitX', 0"},
    {"Continu", "derivative", "Dérive : du/dt", ""},
    {"Continu", "transferfcn", "Une transmittance en s",
     "'Numerator', 1, 'Denominator', [1 1]"},
    {"Continu", "statespace", "Une représentation d'état",
     "'A', 0, 'B', 1, 'C', 1, 'D', 0"},
    {"Continu", "pidcontroller", "Un PID, borné, à remise, parallèle ou idéal",
     "'P', 1, 'I', 0, 'D', 0, 'N', 100"},
    {"Continu", "transportdelay", "Retarde le signal d'une durée",
     "'DelayTime', 1, 'InitialOutput', 0"},
    {"Continu", "variabletransportdelay", "Retarde u de la durée que donne l'entrée tau",
     "'VariableDelayType', 'Variable time delay'"},
    {"Continu", "zeropole", "Une transmittance par ses zéros, ses pôles et son gain",
     "'Zeros', [], 'Poles', -1, 'Gain', 1"},
    {"Continu", "PID Controller (2DOF)",
     "Un PID à deux degrés de liberté : consigne et mesure, poids b et c", ""},
    {"Continu", "descriptorstatespace", "E dx/dt = A x + B u, E singulière permise",
     "'E', 1, 'A', -1, 'B', 1, 'C', 1, 'D', 0"},

    {"Discret", "delay", "Retard d'un pas : 1/z", "'InitialCondition', 0",
     "simulink/Discrete/Unit Delay"},
    {"Discret", "memory", "La valeur du pas précédent", "'InitialCondition', 0"},
    {"Discret", "zoh", "Tenue d'ordre zéro", "'SampleTime', 0.1"},
    {"Discret", "discretederivative", "K (u - u d'avant) / Ts", "'gainval', 1"},
    {"Discret", "difference", "u - u d'avant", ""},
    {"Discret", "tappeddelay", "Les N dernières valeurs, en un vecteur",
     "'NumDelays', 4, 'samptime', 0.1"},
    {"Discret", "discretezeropole", "Une transmittance en z par ses zéros et pôles",
     "'Zeros', [], 'Poles', 0.5, 'Gain', 1, 'SampleTime', 0.1"},
    {"Discret", "discreteintegrator", "Intègre à période fixe",
     "'SampleTime', 0.1, 'IntegratorMethod', 'ForwardEuler'"},
    {"Discret", "discretetransferfcn", "Une transmittance en z",
     "'Numerator', [0 1], 'Denominator', [1 -0.5], 'SampleTime', 0.1"},
    {"Discret", "discretestatespace", "Une représentation d'état échantillonnée",
     "'A', 0.5, 'B', 1, 'C', 1, 'D', 0, 'SampleTime', 0.1"},
    {"Discret", "discretefilter", "Un filtre en puissances de z^-1",
     "'Numerator', 1, 'Denominator', [1 -0.5], 'SampleTime', 0.1"},
    {"Discret", "transferfcndirectformii", "Une transmittance en forme directe II",
     "'NumCoefVec', [0.2 0.3 0.2], 'DenCoefVec', [-0.9 0.6]"},
    {"Discret", "delay", "Se remet par l'entrée R, repart de x0",
     "'ExternalReset', 'Rising', 'InitialConditionSource', 'Input port', 'SampleTime', 0.1",
     "simulink/Discrete/Resettable Delay"},
    {"Discret", "delay", "Tient sa sortie tant que enable est nul",
     "'ShowEnablePort', 'on', 'SampleTime', 0.1", "simulink/Discrete/Enabled Delay"},
    {"Discret", "delay", "Un retard dont la longueur vient de l'entrée d",
     "'DelayLengthSource', 'Input port', 'SampleTime', 0.1",
     "simulink/Discrete/Variable Integer Delay"},
    {"Discret", "discretefirfilter", "Un filtre à réponse impulsionnelle finie",
     "'Coefficients', [0.5 0.5], 'SampleTime', 0.1"},
    {"Discret", "transferfcnfirstorder", "(1 - p) z / (z - p)", "'PoleZ', 0.95"},
    {"Discret", "pidcontroller", "Un PID discret, borné, à remise",
     "'TimeDomain', 'Discrete-time', 'SampleTime', 0.1",
     "simulink/Discrete/Discrete PID Controller"},
    {"Discret", "transferfcnleadorlag", "K (z - zéro) / (z - pôle)",
     "'PoleZ', 0.95, 'ZeroZ', 0.75"},
    {"Discret", "transferfcnrealzero", "(z - zéro) / z", "'ZeroZ', 0.75"},
    {"Discret", "firstorderhold", "Prolonge les deux derniers échantillons", "'Ts', 0.1"},

    // Les blocs de code : une expression, une fonction MATLAB, et la
    // machine à états de Stateflow.
    {"Fonctions", "fcn", "Une expression de l'entrée u : u(1)*sin(u(2))", "'Expr', 'u^2'"},
    {"Fonctions", "Simulink Function", "Une fonction faite de blocs, appelée par son nom : y = f(u)",
     ""},
    {"Fonctions", "functioncaller", "Appelle un Simulink Function par son prototype",
     "'FunctionPrototype', 'y = f(u)'"},
    {"Fonctions", "matlabfunction",
     "Une fonction MATLAB : ses arguments sont les entrées, ses sorties les sorties", ""},
    {"Fonctions", "interpretedmatlabfunction", "Une fonction MATLAB appliquée à l'entrée",
     "'MATLABFcn', 'sin'"},
    {"Stateflow", "chart", "Une machine à états, bâtie par SFCHART, un pas par instant",
     "'Chart', sfstate(sfchart('machine'), 'repos')"},

    // Un sous-système pose un modèle entier dans un bloc. Celui qu'on
    // pose par défaut est le plus court qui serve à quelque chose : une
    // entrée reliée à une sortie, qu'on garnit en l'ouvrant.
    {"Sous-systèmes", "subsystem",
     "Un schéma entier abrégé en un bloc ; un double-clic l'ouvre",
     "'Model', add_line(add_block(add_block(new_system('sousSysteme'), "
     "'inport', 'e', 'Port', 1), 'outport', 's', 'Port', 1), 'e', 's')"},
    // Les sous-systèmes conditionnels arrivent garnis de leurs ports de
    // contrôle ; les ports eux-mêmes se posent aussi dans un sous-système
    // qu'on a ouvert.
    {"Sous-systèmes", "Enabled Subsystem",
     "Ne calcule que quand son entrée Enable est positive", ""},
    {"Sous-systèmes", "Triggered Subsystem",
     "Ne calcule qu'aux fronts de son entrée Trigger", ""},
    {"Sous-systèmes", "If Action Subsystem", "Calcule quand un If ou un Switch Case le désigne",
     ""},
    {"Sous-systèmes", "Function-Call Subsystem",
     "Calcule quand un Function-Call Generator l'appelle", ""},
    {"Sous-systèmes", "functioncallsplit", "Partage un appel entre plusieurs sous-systèmes",
     "'NumOutputPorts', 2"},
    {"Sous-systèmes", "Resettable Subsystem",
     "Ses états reviennent à leurs conditions initiales au front de son entrée Reset", ""},
    {"Sous-systèmes", "Atomic Subsystem",
     "Calcule d'un bloc ; SystemSampleTime impose sa période à ses blocs", ""},
    {"Sous-systèmes", "For Iterator Subsystem", "Calcule N fois par pas", ""},
    {"Sous-systèmes", "For Each Subsystem",
     "Calcule une fois par tranche de son entrée, chacune avec ses états", ""},
    {"Sous-systèmes", "Variant Subsystem",
     "Ne calcule que la variante dont la condition est vraie", ""},
    {"Sous-systèmes", "While Iterator Subsystem", "Calcule tant qu'une condition est vraie",
     ""},
    {"Sous-systèmes", "functioncallgenerator",
     "Appelle le sous-système relié, à chaque instant de sa période", "'sample_time', 0.1"},
    {"Sous-systèmes", "foriterator", "Posé dans un sous-système, l'y fait calculer N fois",
     "'IterationLimit', 5"},
    {"Sous-systèmes", "whileiterator",
     "Posé dans un sous-système, l'y fait calculer tant que cond est vraie",
     "'WhileBlockType', 'do-while'"},
    {"Sous-systèmes", "enableport", "Posé dans un sous-système, le rend activable", ""},
    {"Sous-systèmes", "triggerport", "Posé dans un sous-système, le rend déclenché",
     "'TriggerType', 'rising'"},
    {"Sous-systèmes", "actionport", "Posé dans un sous-système, le rend sous-système d'action",
     ""},
    {"Sous-systèmes", "resetport", "Posé dans un sous-système, le rend remettable",
     "'ResetTriggerType', 'rising'"},
    {"Sous-systèmes", "if", "Choisit une branche par des conditions sur ses entrées",
     "'IfExpression', 'u1 > 0'"},
    {"Sous-systèmes", "switchcase", "Choisit une branche selon la valeur de son entrée",
     "'CaseConditions', '{1, 2}'"},

    {"Sorties", "outport", "La sortie du modèle, vue par LINMOD", "'Port', 1"},
    {"Sorties", "scope", "Un oscilloscope : le signal est relevé", ""},
    {"Sorties", "Floating Scope", "Un oscilloscope sans entrée", ""},
    {"Sorties", "toworkspace", "Dépose le signal dans l'espace de travail",
     "'VariableName', 'simout'"},
    {"Sorties", "terminator", "Ferme une sortie qu'on ne lit pas", ""},
    {"Sorties", "checkdiscretegradient", "Échoue quand l'entrée saute de gradient ou plus",
     "'gradient', 1"},
    {"Sorties", "checkinputresolution",
     "Échoue quand l'entrée n'est pas un multiple de la résolution", "'resolution', 1"},
    {"Sorties", "docblock", "Une note qui documente le modèle", ""},
    {"Sorties", "modelinfo", "Montre des propriétés du modèle", ""},
    {"Sorties", "xygraph", "Relève y en fonction de x", ""},
    {"Sorties", "tofile", "Écrit le temps et le signal dans un fichier MAT",
     "'Filename', fullfile(tempdir, 'matlibre_tofile.mat'), 'MatrixName', 'donnees'"},
    {"Sorties", "display", "Affiche la valeur de son entrée", ""},
    {"Sorties", "stopsimulation", "Arrête la simulation quand l'entrée n'est plus nulle",
     ""},
    {"Sorties", "assertion", "Signale quand l'entrée s'annule",
     "'StopWhenAssertionFail', 'off'"},
    {"Sorties", "checkstaticrange", "Échoue quand le signal sort de [min, max]",
     "'min', 0, 'max', 1"},
    {"Sorties", "checkstaticlowerbound", "Échoue quand le signal passe sous min", "'min', 0"},
    {"Sorties", "checkstaticupperbound", "Échoue quand le signal dépasse max", "'max', 1"},
    {"Sorties", "checkstaticgap", "Échoue quand le signal tombe dans ]min, max[",
     "'min', 0, 'max', 1"},
    {"Sorties", "checkdynamicrange", "Échoue quand sig sort de ]min, max[, bornes en signaux",
     ""},
    {"Sorties", "checkdynamiclowerbound", "Échoue quand sig n'est plus au-dessus de min", ""},
    {"Sorties", "checkdynamicupperbound", "Échoue quand sig n'est plus au-dessous de max", ""},
    {"Sorties", "checkdynamicgap", "Échoue quand sig tombe entre min et max", ""},

    // Les réseaux électriques de Simscape : les ports physiques se relient
    // en tirant de l'un à l'autre, sans sens.
    {"Simscape", "solverconfiguration", "Le réglage d'un réseau physique : un par réseau",
     ""},
    {"Simscape", "electricalreference", "La référence des tensions : 0 V", ""},
    {"Simscape", "resistor", "Résistance : v = R i", "'R', 1"},
    {"Simscape", "capacitor", "Condensateur : i = C dv/dt", "'c', 1e-3"},
    {"Simscape", "inductor", "Bobine : v = L di/dt", "'l', 1e-3"},
    {"Simscape", "dcvoltagesource", "Source de tension constante", "'v0', 1"},
    {"Simscape", "dccurrentsource", "Source de courant constante", "'i0', 1"},
    {"Simscape", "acvoltagesource", "Source de tension sinusoïdale",
     "'amp', 1, 'frequency', 50"},
    {"Simscape", "accurrentsource", "Source de courant sinusoïdale",
     "'amp', 1, 'frequency', 50"},
    {"Simscape", "controlledvoltagesource", "Source de tension que commande un signal", ""},
    {"Simscape", "controlledcurrentsource", "Source de courant que commande un signal", ""},
    {"Simscape", "voltagesensor", "Mesure la tension entre ses deux ports", ""},
    {"Simscape", "currentsensor", "Mesure le courant qui la traverse", ""},
    {"Simscape", "mechanicaltranslationalreference", "Le repère fixe de la translation", ""},
    {"Simscape", "mass", "Masse : F = m dv/dt", "'mass', 1"},
    {"Simscape", "translationalspring", "Ressort : F = k x", "'spr_rate', 1000"},
    {"Simscape", "translationaldamper", "Amortisseur : F = D v", "'D', 100"},
    {"Simscape", "idealforcesource", "Force que commande un signal", ""},
    {"Simscape", "idealtranslationalvelocitysource", "Vitesse que commande un signal", ""},
    {"Simscape", "idealtranslationalmotionsensor", "Mesure la vitesse et la position", ""},
    {"Simscape", "idealforcesensor", "Mesure la force qui le traverse", ""},
    {"Simscape", "mechanicalrotationalreference", "Le repère fixe de la rotation", ""},
    {"Simscape", "inertia", "Inertie : T = J dw/dt", "'inertia', 0.01"},
    {"Simscape", "rotationalspring", "Ressort de torsion : T = k phi", "'spr_rate', 10"},
    {"Simscape", "rotationaldamper", "Amortisseur de rotation : T = D w", "'D', 0.001"},
    {"Simscape", "idealtorquesource", "Couple que commande un signal", ""},
    {"Simscape", "idealangularvelocitysource", "Vitesse angulaire que commande un signal", ""},
    {"Simscape", "idealrotationalmotionsensor", "Mesure la vitesse angulaire et l'angle", ""},
    {"Simscape", "idealtorquesensor", "Mesure le couple qui le traverse", ""},
    {"Simscape", "rotationalelectromechanicalconverter",
     "Moteur à courant continu : v = K w, couple = K i", "'K', 0.1"},
    {"Simscape", "thermalreference", "Le zéro absolu des températures", ""},
    {"Simscape", "thermalmass", "Masse thermique : Q = m c dT/dt", "'mass', 1"},
    {"Simscape", "conductiveheattransfer", "Conduction : Q = k S (TA - TB) / e", ""},
    {"Simscape", "convectiveheattransfer", "Convection : Q = h S (TA - TB)", ""},
    {"Simscape", "idealtemperaturesource", "Température que commande un signal", ""},
    {"Simscape", "idealheatflowsource", "Flux de chaleur que commande un signal", ""},
    {"Simscape", "idealtemperaturesensor", "Mesure T(A) - T(B)", ""},
    {"Simscape", "idealheatflowsensor", "Mesure le flux de chaleur qui le traverse", ""},
    {"Simscape", "perfectinsulator", "Paroi parfaitement isolante", ""},
    {"Simscape", "diode", "Diode : passante au-delà de Vf", "'Vf', 0.6"},
    {"Simscape", "electricalswitch", "Interrupteur que commande un signal physique", "'Threshold', 0.5"},
    {"Simscape", "nchannelmosfet", "Transistor MOS à canal N", "'Vth', 1.7"},
    {"Simscape", "npnbipolartransistor", "Transistor bipolaire NPN", "'BF', 100"},
    {"Simscape", "translationalhardstop", "Butée : une force rappelle R au-delà des bornes",
     "'upper_bnd', 0.1, 'lower_bnd', -0.1"},
    {"Simscape", "translationalfriction", "Frottement sec, d'arrachement et visqueux", ""},
    {"Simscape", "rotationalhardstop", "Butée en rotation", "'upper_bnd', 0.1, 'lower_bnd', -0.1"},
    {"Simscape", "rotationalfriction", "Frottement sec, d'arrachement et visqueux, en rotation", ""},
    {"Simscape", "opamp", "Amplificateur opérationnel idéal : v(+) = v(-)", ""},
    {"Simscape", "idealtransformer", "Transformateur idéal : v1 = n v2", "'n', 2"},
    {"Simscape", "mutualinductor", "Inductances couplées : M = k sqrt(L1 L2)", ""},
    {"Simscape", "voltagecontrolledvoltagesource", "Tension de sortie K (v(+) - v(-))", ""},
    {"Simscape", "currentcontrolledvoltagesource", "Tension de sortie K i", ""},
    {"Simscape", "opencircuit", "Un port électrique que rien ne traverse", ""},
    {"Simscape", "translationalelectromechanicalconverter",
     "Moteur linéaire : v = K u, force = K i", "'K', 0.1"},
    {"Simscape", "translationalinerter", "Inerteur : F = B d(vR - vC)/dt", ""},
    {"Simscape", "rotationalinerter", "Inerteur de rotation : T = B d(wR - wC)/dt", ""},
    {"Simscape", "translationalfreeend", "Un port de translation libre", ""},
    {"Simscape", "rotationalfreeend", "Un port de rotation libre", ""},
    {"Simscape", "gearbox", "Réducteur : w(S) = N w(O)", "'ratio', 5"},
    {"Simscape", "wheelandaxle", "Roue et essieu : v(P) = r w(A)", ""},
    {"Simscape", "psconstant", "Un signal physique constant", "'Constant', 1"},
    {"Simscape", "psgain", "Multiplie un signal physique", "'Gain', 2"},
    {"Simscape", "psadd", "La somme de deux signaux physiques", ""},
    {"Simscape", "pssubtract", "La différence de deux signaux physiques", ""},
    {"Simscape", "psproduct", "Le produit de deux signaux physiques", ""},
    {"Simscape", "psdivide", "Le quotient de deux signaux physiques", ""},
    {"Simscape", "psmax", "Le plus grand de deux signaux physiques", ""},
    {"Simscape", "psmin", "Le plus petit de deux signaux physiques", ""},
    {"Simscape", "psabs", "Valeur absolue d'un signal physique", ""},
    {"Simscape", "pssign", "Le signe d'un signal physique", ""},
    {"Simscape", "psceil", "Arrondi vers plus l'infini", ""},
    {"Simscape", "psfloor", "Arrondi vers moins l'infini", ""},
    {"Simscape", "psround", "Arrondi à l'entier le plus proche", ""},
    {"Simscape", "psfix", "Arrondi vers zéro", ""},
    {"Simscape", "psmathfunction", "Une fonction d'un signal physique", ""},
    {"Simscape", "psintegrator", "Intègre un signal physique", ""},
    {"Simscape", "pssaturation", "Borne un signal physique", ""},
    {"Simscape", "psdeadzone", "Zone morte d'un signal physique", ""},
    {"Simscape", "psswitch", "I1 si la commande atteint le seuil, I3 sinon", ""},
    {"Simscape", "psconstantdelay", "Retarde un signal physique", ""},
    {"Simscape", "pslookuptable1d", "Une table d'une dimension", ""},
    {"Simscape", "pslookuptable2d", "Une table de deux dimensions", ""},
    {"Simscape", "psterminator", "Ferme un signal physique", ""},
    {"Simscape", "simulinkpsconverter", "Un signal devenu signal physique", ""},
    {"Simscape", "pssimulinkconverter", "Un signal physique devenu signal", ""},
    {nullptr, nullptr, nullptr, nullptr},
};

}  // namespace

const BlocBibliotheque* bibliothequeSimulink() { return blocs; }

FenetreSimulink::FenetreSimulink(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Simulink — éditeur de schémas"));
    setWindowIcon(iconeDessinee(QStringLiteral("simulink"), 32));
    // Une fenêtre pleine, pas un panneau : c'est ainsi que MATLAB ouvre
    // Simulink, et le bureau reste utilisable derrière. Elle prend la
    // presque totalité de l'écran — un schéma large ne se lit pas dans
    // une lucarne — sans pour autant se mettre en plein écran, ce qui
    // cacherait le bureau qu'on veut garder sous la main.
    QRect ecran;
    if (QScreen* principal = QGuiApplication::primaryScreen())
        ecran = principal->availableGeometry();
    // En deçà, le compte de pourcentage donnerait une lucarne : on garde
    // alors la taille de référence, quitte à déborder d'un écran étroit.
    if (ecran.width() >= 1340 && ecran.height() >= 900) {
        QSize taille(int(ecran.width() * 0.88), int(ecran.height() * 0.88));
        resize(taille);
        move(ecran.left() + (ecran.width() - taille.width()) / 2,
             ecran.top() + (ecran.height() - taille.height()) / 2);
    } else {
        resize(1180, 780);
    }

    construireBarre();

    // --- au centre : la toile, où le schéma se dessine ------------------
    auto* centre = new QWidget;
    auto* colonne = new QVBoxLayout(centre);
    colonne->setContentsMargins(0, 0, 0, 0);
    colonne->setSpacing(0);

    titreToile_ = new QLabel;
    titreToile_->setContentsMargins(10, 6, 10, 6);
    QFont grasse = titreToile_->font();
    grasse.setBold(true);
    titreToile_->setFont(grasse);
    colonne->addWidget(titreToile_);

    auto* cadre = new QFrame;
    cadre->setFrameShape(QFrame::StyledPanel);
    auto* dansCadre = new QVBoxLayout(cadre);
    dansCadre->setContentsMargins(1, 1, 1, 1);
    toile_ = new ToileSimulink;
    dansCadre->addWidget(toile_);
    colonne->addWidget(cadre, 1);
    setCentralWidget(centre);

    // --- à gauche : la bibliothèque, détachable -------------------------
    dockBibliotheque_ = new QDockWidget(QStringLiteral("Bibliothèque de blocs"), this);
    dockBibliotheque_->setObjectName(QStringLiteral("dockBibliothequeSimulink"));
    auto* gauche = new QWidget;
    auto* colonneGauche = new QVBoxLayout(gauche);
    colonneGauche->setContentsMargins(6, 6, 6, 6);
    bibliotheque_ = new QTreeWidget;
    bibliotheque_->setHeaderLabels({QStringLiteral("Bloc"), QStringLiteral("Ce qu'il fait")});
    bibliotheque_->header()->setStretchLastSection(true);
    bibliotheque_->setColumnWidth(0, 215);
    // On traîne un bloc de la bibliothèque jusqu'à la feuille, comme dans
    // Simulink ; à défaut, « Insérer » écrit sa ligne dans l'éditeur.
    bibliotheque_->setDragEnabled(true);
    bibliotheque_->setDragDropMode(QAbstractItemView::DragOnly);
    // La recherche, au-dessus de l'arbre, comme dans le navigateur de
    // Simulink : « gain », « delay », « intégr »…
    rechercheBibliotheque_ = new QLineEdit;
    rechercheBibliotheque_->setPlaceholderText(QStringLiteral("Rechercher un bloc"));
    rechercheBibliotheque_->setClearButtonEnabled(true);
    connect(rechercheBibliotheque_, &QLineEdit::textChanged, this,
            &FenetreSimulink::filtrerBibliotheque);
    colonneGauche->addWidget(rechercheBibliotheque_);
    colonneGauche->addWidget(bibliotheque_, 1);
    description_ = new QLabel;
    description_->setWordWrap(true);
    description_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    description_->setStyleSheet(
        QStringLiteral("color:%1;").arg(theme::texteEteint().name()));
    colonneGauche->addWidget(description_);
    bInserer_ = new QPushButton(QStringLiteral("Insérer la ligne ADD_BLOCK"));
    bInserer_->setEnabled(false);
    colonneGauche->addWidget(bInserer_);
    dockBibliotheque_->setWidget(gauche);
    addDockWidget(Qt::LeftDockWidgetArea, dockBibliotheque_);

    // --- à droite : les modèles, et l'inventaire de celui qu'on regarde -
    auto* dockModeles = new QDockWidget(QStringLiteral("Modèles de l'espace de travail"),
                                        this);
    dockModeles->setObjectName(QStringLiteral("dockModelesSimulink"));
    auto* droite = new QWidget;
    auto* colonneDroite = new QVBoxLayout(droite);
    colonneDroite->setContentsMargins(6, 6, 6, 6);
    modeles_ = new QListWidget;
    modeles_->setMaximumHeight(150);
    colonneDroite->addWidget(modeles_);
    etatModeles_ = new QLabel;
    etatModeles_->setWordWrap(true);
    etatModeles_->setStyleSheet(
        QStringLiteral("color:%1;").arg(theme::texteEteint().name()));
    colonneDroite->addWidget(etatModeles_);
    explorateur_ = new QTreeWidget;
    explorateur_->setHeaderLabels({QStringLiteral("Contenu du modèle")});
    explorateur_->header()->setStretchLastSection(true);
    colonneDroite->addWidget(explorateur_, 1);
    dockModeles->setWidget(droite);
    addDockWidget(Qt::RightDockWidgetArea, dockModeles);

    statusBar()->showMessage(QStringLiteral("Prêt."));
    // L'instant simulé, à droite de la barre d'état, comme dans Simulink
    // (« The status bar shows the simulation time of the time step that
    // most recently computed output values »).
    tempsSimule_ = new QLabel;
    tempsSimule_->setObjectName(QStringLiteral("tempsSimule"));
    statusBar()->addPermanentWidget(tempsSimule_);
    construireBibliotheque();
    definirModeles({});

    connect(bibliotheque_, &QTreeWidget::currentItemChanged, this,
            &FenetreSimulink::montrerBloc);
    connect(bibliotheque_, &QTreeWidget::itemDoubleClicked, this,
            [this](QTreeWidgetItem*, int) { insererBloc(); });
    connect(bInserer_, &QPushButton::clicked, this, &FenetreSimulink::insererBloc);
    connect(modeles_, &QListWidget::currentRowChanged, this,
            [this](int) { surModeleChoisi(); });
    connect(modeles_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem*) { ouvrirSchema(); });

    // Les gestes de la toile deviennent des commandes sur le modele : c'est
    // ce qui fait qu'une modification a la souris se relit au clavier, et
    // que l'espace de travail reste le seul etat.
    connect(toile_, &ToileSimulink::blocsDeplaces, this,
            &FenetreSimulink::surBlocsDeplaces);
    connect(toile_, &ToileSimulink::lienDemande, this,
            &FenetreSimulink::surLienDemande);
    connect(toile_, &ToileSimulink::liensDemandes, this,
            &FenetreSimulink::surLiensDemandes);
    connect(toile_, &ToileSimulink::sousSystemeDemande, this, &FenetreSimulink::grouperBlocs);
    connect(toile_, &ToileSimulink::renommageDemande, this, &FenetreSimulink::renommerBloc);
    connect(toile_, &ToileSimulink::zoneDemandee, this, &FenetreSimulink::poserZone);
    connect(toile_, &ToileSimulink::annotationsDeplacees, this,
            &FenetreSimulink::deplacerAnnotations);
    connect(toile_, &ToileSimulink::annotationEditee, this, &FenetreSimulink::editerAnnotation);
    connect(toile_, &ToileSimulink::annotationSupprimee, this,
            &FenetreSimulink::retirerAnnotation);
    connect(toile_, &ToileSimulink::blocsSupprimes, this,
            &FenetreSimulink::surBlocsSupprimes);
    connect(toile_, &ToileSimulink::annulationDemandee, this,
            &FenetreSimulink::surAnnulation);
    connect(toile_, &ToileSimulink::retablissementDemande, this,
            &FenetreSimulink::surRetablissement);
    connect(toile_, &ToileSimulink::lienSupprime, this,
            &FenetreSimulink::surLienSupprime);
    connect(toile_, &ToileSimulink::connexionDemandee, this,
            &FenetreSimulink::surConnexionDemandee);
    connect(toile_, &ToileSimulink::connexionSupprimee, this,
            &FenetreSimulink::surConnexionSupprimee);
    connect(toile_, &ToileSimulink::signalNomme, this, &FenetreSimulink::surSignalNomme);
    connect(toile_, &ToileSimulink::journalisationDemandee, this,
            &FenetreSimulink::surJournalisation);
    connect(toile_, &ToileSimulink::blocOuvert, this, &FenetreSimulink::surBlocOuvert);
    connect(toile_, &ToileSimulink::parametresDemandes, this, &FenetreSimulink::reglerBloc);
    connect(toile_, &ToileSimulink::masqueDemande, this, &FenetreSimulink::editerMasque);
    connect(toile_, &ToileSimulink::dessousDemande, this, &FenetreSimulink::regarderSousMasque);
    connect(toile_, &ToileSimulink::blocDepose, this, &FenetreSimulink::surBlocDepose);
    connect(toile_, &ToileSimulink::insertionRapideDemandee, this,
            &FenetreSimulink::ouvrirInsertionRapide);
    connect(toile_, &ToileSimulink::rotationDemandee, this, &FenetreSimulink::tournerBlocs);
    connect(toile_, &ToileSimulink::retournementDemande, this,
            &FenetreSimulink::retournerBlocs);
    connect(toile_, &ToileSimulink::copieDemandee, this, &FenetreSimulink::copierBlocs);
    connect(toile_, &ToileSimulink::coupeDemandee, this, &FenetreSimulink::couperBlocs);
    connect(toile_, &ToileSimulink::collageDemande, this, &FenetreSimulink::collerBlocs);
    connect(toile_, &ToileSimulink::etatChange, this, &FenetreSimulink::poserEtat);
}

// Un nombre tel qu'un programme le relira : assez de chiffres pour que la
// place retrouvee soit la place posee.
static QString ecrireNombre(double v) {
    return QString::number(v, 'g', 12);
}

// Une chaîne telle que MATLAB la relira entre apostrophes : défini plus
// bas, avec les autres utilitaires d'écriture.
static QString chaineMatlab(const QString& texte);

// Toute modification passe par ici : une seule ligne, precedee de la mise
// en reserve de l'etat courant, sans laquelle Ctrl+Z n'aurait rien a
// defaire. Si la console calcule, la ligne attend son tour
// (FenetrePrincipale::envoyerDeSimulink).
void FenetreSimulink::envoyerModification(const QString& corps,
                                          const QString& annonce) {
    modifierSysteme(ancreAffichee(), corps, annonce);
}

void FenetreSimulink::modifierSysteme(const QString& ancre, const QString& corps,
                                      const QString& annonce) {
    const int barre = ancre.indexOf(QLatin1Char('/'));
    const QString modele = ancre.left(barre);
    const QString chemin = barre < 0 ? QString() : ancre.mid(barre + 1);
    if (modele.isEmpty() || corps.isEmpty()) return;
    QString ligne;
    if (chemin.isEmpty()) {
        ligne = QStringLiteral("matlibre_sl_pile('poser', %1); %2").arg(modele, corps);
    } else {
        // Dans un sous-systeme, le geste ne porte pas sur le modele mais
        // sur celui qu'il abrite : on le sort, on le modifie, on le
        // repose. Le tout tient en une ligne -- il le faut, la console
        // refusant la seconde -- et Ctrl+Z le defait d'un coup, puisque
        // c'est le modele entier qui est mis en reserve avant.
        ligne = QStringLiteral("matlibre_sl_pile('poser', %1); "
                               "matlibre_sl_travail = matlibre_sl_dedans(%1, %2); %3 "
                               "%1 = matlibre_sl_remplacer(%1, %2, matlibre_sl_travail); "
                               "clear matlibre_sl_travail;")
                    .arg(modele, chaineMatlab(chemin), corps);
    }
    // Un modèle qu'on change ne se simule plus comme avant : la simulation
    // en cours, qui repartirait d'un état qui ne lui correspond plus,
    // s'arrête.
    const bool montre = modele == modeleChoisi();
    const QString arret = arretAvantModification(modele);
    emit commandeDemandee(arret + ligne);
    poserEtat(arret.isEmpty() || !montre
                              ? annonce
                              : annonce + QStringLiteral(" La simulation en cours s'arrête."));
}

QString FenetreSimulink::arretAvantModification(const QString& modele) {
    // La fenêtre ne sait où en est que le modèle qu'elle montre : la
    // simulation d'un autre s'arrête s'il en avait une en pause.
    const QString arret = QStringLiteral("matlibre_sl_pas('arreter', '%1'); ").arg(modele);
    if (modele != modeleChoisi()) return arret;
    if (!lecture_ && !attendReponse_ && !dernier_.simulation.active) return QString();
    lecture_ = false;
    arretDemande_ = true;
    dernier_.simulation = SimulationSchema();
    ajusterBoutons();
    return arret;
}

// La variable sur laquelle les gestes ecrivent. En surface, c'est le
// modele lui-meme ; dans un sous-systeme, la variable de passage
// qu'ENVOYERMODIFICATION sort et repose autour du geste.
QString FenetreSimulink::cibleModele() const {
    return cibleDe(ancreAffichee());
}

QString FenetreSimulink::cibleDe(const QString& ancre) {
    return ancre.contains(QLatin1Char('/')) ? QStringLiteral("matlibre_sl_travail") : ancre;
}

// Le modele et le chemin reunis : « asservi » en surface,
// « asservi/correcteur » une fois descendu. C'est ce que le moteur
// attend, et ce que le schema rendu porte en retour.
QString FenetreSimulink::ancreAffichee() const {
    const QString modele = modeleChoisi();
    if (modele.isEmpty() || chemin_.isEmpty()) return modele;
    return modele + QLatin1Char('/') + chemin_;
}

void FenetreSimulink::remonter() {
    if (chemin_.isEmpty()) return;
    const int barre = chemin_.lastIndexOf(QLatin1Char('/'));
    chemin_ = barre < 0 ? QString() : chemin_.left(barre);
    majChemin();
    const QString ancre = ancreAffichee();
    if (!ancre.isEmpty()) emit schemaDemande(ancre);
}

void FenetreSimulink::surRemontee() { remonter(); }

// Le bouton qui remonte n'a de sens qu'une fois descendu.
void FenetreSimulink::majChemin() {
    if (aRemonter_) aRemonter_->setEnabled(!chemin_.isEmpty());
}

void FenetreSimulink::surBlocsDeplaces(const QStringList& noms,
                                       const QVector<QRectF>& places) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    QStringList morceaux;
    for (int k = 0; k < noms.size() && k < places.size(); ++k)
        morceaux << QStringLiteral("%1 = set_param(%1, %2, 'Position', "
                                   "[%3 %4 %5 %6]);")
                        .arg(modele, chaineMatlab(noms[k]), ecrireNombre(places[k].left()),
                             ecrireNombre(places[k].top()),
                             ecrireNombre(places[k].right()),
                             ecrireNombre(places[k].bottom()));
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        noms.size() == 1
                            ? QStringLiteral("« %1 » deplace ; sa place est "
                                             "enregistree dans le modele.")
                                  .arg(noms.first())
                            : QStringLiteral("%1 blocs deplaces.").arg(noms.size()));
}


void FenetreSimulink::surLienDemande(const QString& source, const QString& cible,
                                     int port, int sortie) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    // La sortie ne parait dans la commande que si ce n'est pas la
    // premiere : la commande reste celle qu'on aurait tapee.
    const QString commande =
        sortie > 1 ? QStringLiteral("%1 = add_line(%1, %2, %3, %4, %5);")
                         .arg(modele, chaineMatlab(source), chaineMatlab(cible))
                         .arg(port)
                         .arg(sortie)
                   : QStringLiteral("%1 = add_line(%1, %2, %3, %4);")
                         .arg(modele, chaineMatlab(source), chaineMatlab(cible))
                         .arg(port);
    envoyerModification(commande,
                        sortie > 1
                            ? QStringLiteral("La sortie %1 de « %2 » alimente l'entree %3 "
                                             "de « %4 ».")
                                  .arg(sortie)
                                  .arg(source)
                                  .arg(port)
                                  .arg(cible)
                            : QStringLiteral("« %1 » alimente l'entree %2 de « %3 ».")
                                  .arg(source)
                                  .arg(port)
                                  .arg(cible));
}

// Ctrl+clic : les blocs choisis reliés d'un coup au bloc désigné. Une
// seule ligne, que Ctrl+Z défait d'un coup.
void FenetreSimulink::surLiensDemandes(const QStringList& sources, const QString& cible,
                                       const QVector<int>& ports,
                                       const QVector<int>& sorties) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || sources.isEmpty()) return;
    QStringList morceaux;
    for (int k = 0; k < sources.size() && k < ports.size() && k < sorties.size(); ++k) {
        QString ligne = QStringLiteral("%1 = add_line(%1, %2, %3, %4")
                            .arg(modele, chaineMatlab(sources[k]), chaineMatlab(cible))
                            .arg(ports[k]);
        if (sorties[k] > 1) ligne += QStringLiteral(", %1").arg(sorties[k]);
        morceaux << ligne + QStringLiteral(");");
    }
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        sources.size() == 1
                            ? QStringLiteral("« %1 » alimente l'entree %2 de « %3 ».")
                                  .arg(sources[0])
                                  .arg(ports[0])
                                  .arg(cible)
                            : QStringLiteral("%1 blocs relies a « %2 ».")
                                  .arg(sources.size())
                                  .arg(cible));
}

// Deux ports physiques reliés : un même nœud du réseau, sans sens.
void FenetreSimulink::surConnexionDemandee(const QString& a, const QString& b) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(QStringLiteral("%1 = add_line(%1, %2, %3);")
                            .arg(modele, chaineMatlab(a), chaineMatlab(b)),
                        QStringLiteral("« %1 » et « %2 » font un même nœud.").arg(a, b));
}

void FenetreSimulink::surConnexionSupprimee(const QString& a, const QString& b) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(QStringLiteral("%1 = delete_line(%1, %2, %3);")
                            .arg(modele, chaineMatlab(a), chaineMatlab(b)),
                        QStringLiteral("« %1 » et « %2 » ne sont plus reliés.").arg(a, b));
}

namespace {
// {'a', 'b'} : une cellule de noms, apostrophes doublées.
QString celluleNoms(const QStringList& noms) {
    QStringList cites;
    for (const QString& n : noms) cites << chaineMatlab(n);
    return QLatin1Char('{') + cites.join(QStringLiteral(", ")) + QLatin1Char('}');
}
}  // namespace

// Ctrl+G : les blocs choisis dans un sous-système neuf, que le moteur
// bâtit comme SIMULINK.BLOCKDIAGRAM.CREATESUBSYSTEM : les fils coupés
// deviennent ses Inport et ses Outport.
void FenetreSimulink::grouperBlocs(const QStringList& noms) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || noms.isEmpty()) return;
    envoyerModification(
        QStringLiteral("%1 = matlibre_sl_restructurer('regrouper', %1, %2, '', true, %3);")
            .arg(modele, celluleNoms(noms), chaineMatlab(ancreAffichee())),
        noms.size() == 1
            ? QStringLiteral("« %1 » rangé dans un sous-système.").arg(noms[0])
            : QStringLiteral("%1 blocs rangés dans un sous-système.").arg(noms.size()));
}

// Un clic sur le nom d'un bloc, un nom tapé : SET_PARAM(…, 'Name', …).
void FenetreSimulink::renommerBloc(const QString& ancien, const QString& nouveau) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    demanderRenommage(ancien);
    envoyerModification(QStringLiteral("%1 = set_param(%1, %2, 'Name', %3);")
                            .arg(modele, chaineMatlab(ancien), chaineMatlab(nouveau)),
                        QStringLiteral("« %1 » s'appelle désormais « %2 ».").arg(ancien, nouveau));
}

// Une annotation de texte, posée par l'insertion rapide à l'endroit du
// double-clic, à la taille par défaut de Simulink.Annotation (28 × 14
// pixels). Vide, on en tape le texte aussitôt.
void FenetreSimulink::poserAnnotation(const QPointF& place, const QString& texte) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    if (texte.isEmpty()) toile_->attendreTexte();
    envoyerModification(
        QStringLiteral("%1 = matlibre_sl_annotations('ajouter', %1, 'note', %2, "
                       "'Position', [%3 %4 %5 %6]);")
            .arg(modele, chaineMatlab(texte), ecrireNombre(place.x()), ecrireNombre(place.y()),
                 ecrireNombre(place.x() + 0.7), ecrireNombre(place.y() + 0.35)),
        QStringLiteral("Annotation posée sur la feuille."));
}

void FenetreSimulink::poserZone(const QRectF& cadre) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(
        QStringLiteral("%1 = matlibre_sl_annotations('ajouter', %1, 'area', '', "
                       "'Position', [%2 %3 %4 %5]);")
            .arg(modele, ecrireNombre(cadre.left()), ecrireNombre(cadre.top()),
                 ecrireNombre(cadre.right()), ecrireNombre(cadre.bottom())),
        QStringLiteral("Zone créée : tapez son titre."));
}

// Une zone déplacée emporte ce qu'elle contient : tout part en une ligne,
// pour qu'un seul Ctrl+Z la remette en place.
void FenetreSimulink::deplacerAnnotations(const QVector<int>& ids, const QVector<QRectF>& cadres,
                                          const QStringList& blocs,
                                          const QVector<QRectF>& places) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || ids.isEmpty()) return;
    QStringList morceaux;
    for (int k = 0; k < ids.size() && k < cadres.size(); ++k)
        morceaux << QStringLiteral("%1 = matlibre_sl_annotations('regler', %1, %2, "
                                   "'Position', [%3 %4 %5 %6]);")
                        .arg(modele, QString::number(ids[k]), ecrireNombre(cadres[k].left()),
                             ecrireNombre(cadres[k].top()), ecrireNombre(cadres[k].right()),
                             ecrireNombre(cadres[k].bottom()));
    for (int k = 0; k < blocs.size() && k < places.size(); ++k)
        morceaux << QStringLiteral("%1 = set_param(%1, %2, 'Position', [%3 %4 %5 %6]);")
                        .arg(modele, chaineMatlab(blocs[k]), ecrireNombre(places[k].left()),
                             ecrireNombre(places[k].top()), ecrireNombre(places[k].right()),
                             ecrireNombre(places[k].bottom()));
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        blocs.isEmpty() && ids.size() == 1
                            ? QStringLiteral("Annotation déplacée.")
                            : QStringLiteral("Zone déplacée avec son contenu."));
}

void FenetreSimulink::editerAnnotation(int id, const QString& texte) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(QStringLiteral("%1 = matlibre_sl_annotations('ecrire', %1, %2, "
                                       "%3);")
                            .arg(modele, QString::number(id), chaineMatlab(texte)),
                        QStringLiteral("Texte de l'annotation changé."));
}

void FenetreSimulink::retirerAnnotation(int id) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(QStringLiteral("%1 = matlibre_sl_annotations('retirer', %1, %2);")
                            .arg(modele, QString::number(id)),
                        QStringLiteral("Annotation retirée."));
}

void FenetreSimulink::orienterBlocs(const QStringList& noms, int (*nouvelle)(int),
                                    bool tourne, const QString& annonce) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || noms.isEmpty()) return;
    static const char* const nomsOrientation[] = {"right", "down", "left", "up"};
    QStringList morceaux;
    for (const BlocSchema& b : dernier_.blocs) {
        if (!noms.contains(b.nom)) continue;
        const int o = nouvelle(b.orientation) & 3;
        QString ligne = QStringLiteral("%1 = set_param(%1, %2, 'Orientation', '%3'")
                            .arg(modele, chaineMatlab(b.nom),
                                 QLatin1String(nomsOrientation[o]));
        if (tourne) {
            // Le cadre tourne autour de son centre : largeur et hauteur
            // s'échangent, comme dans Simulink.
            const double cx = (b.gauche + b.droite) / 2, cy = (b.haut + b.bas) / 2;
            const double l = b.droite - b.gauche, h = b.bas - b.haut;
            ligne += QStringLiteral(", 'Position', [%1 %2 %3 %4]")
                         .arg(ecrireNombre(cx - h / 2), ecrireNombre(cy - l / 2),
                              ecrireNombre(cx + h / 2), ecrireNombre(cy + l / 2));
        }
        morceaux << ligne + QStringLiteral(");");
    }
    if (morceaux.isEmpty()) return;
    envoyerModification(morceaux.join(QLatin1Char(' ')), annonce);
}

void FenetreSimulink::tournerBlocs(const QStringList& noms) {
    orienterBlocs(noms, [](int o) { return o + 1; }, true,
                  QStringLiteral("Bloc(s) tourné(s) d'un quart de tour."));
}

void FenetreSimulink::retournerBlocs(const QStringList& noms) {
    orienterBlocs(noms, [](int o) { return o + 2; }, false,
                  QStringLiteral("Bloc(s) retourné(s)."));
}

void FenetreSimulink::copierBlocs(const QStringList& noms) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || noms.isEmpty()) return;
    // Copier ne change pas le modèle : rien à défaire.
    emit commandeDemandee(QStringLiteral("matlibre_sl_pressepapiers('copier', %1, %2);")
                              .arg(modele, celluleNoms(noms)));
    collages_ = 0;
    presseRempli_ = true;
    poserEtat(noms.size() == 1 ? QStringLiteral("« %1 » copié ; Ctrl+V le colle.").arg(noms[0])
                               : QStringLiteral("%1 blocs copiés, avec les liens qui les "
                                                "relient ; Ctrl+V les colle.")
                                     .arg(noms.size()));
}

void FenetreSimulink::couperBlocs(const QStringList& noms) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || noms.isEmpty()) return;
    QStringList morceaux;
    morceaux << QStringLiteral("matlibre_sl_pressepapiers('copier', %1, %2);")
                    .arg(modele, celluleNoms(noms));
    for (const QString& nom : noms)
        morceaux << QStringLiteral("%1 = delete_block(%1, %2);").arg(modele, chaineMatlab(nom));
    collages_ = 0;
    presseRempli_ = true;
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        QStringLiteral("%1 bloc(s) coupé(s) ; Ctrl+V les colle.")
                            .arg(noms.size()));
}

void FenetreSimulink::collerBlocs() {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    if (!presseRempli_) {
        poserEtat(QStringLiteral("Rien à coller : choisissez des blocs et copiez-les "
                                 "(Ctrl+C)."));
        return;
    }
    ++collages_;
    envoyerModification(QStringLiteral("%1 = matlibre_sl_pressepapiers('coller', %1, [%2 %3]);")
                            .arg(modele, QString::number(collages_),
                                 QString::number(collages_)),
                        QStringLiteral("Blocs collés, décalés de la copie."));
}

void FenetreSimulink::surBlocsSupprimes(const QStringList& noms) {
    const QString modele = cibleModele();
    if (modele.isEmpty() || noms.isEmpty()) return;
    QStringList morceaux;
    for (const QString& nom : noms)
        morceaux << QStringLiteral("%1 = delete_block(%1, %2);").arg(modele, chaineMatlab(nom));
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        noms.size() == 1
                            ? QStringLiteral("« %1 » retire, avec les liens qui y "
                                             "touchaient.").arg(noms.first())
                            : QStringLiteral("%1 blocs retires, avec leurs liens.")
                                  .arg(noms.size()));
}

void FenetreSimulink::surAnnulation() {
    const QString modele = modeleChoisi();
    if (modele.isEmpty()) return;
    // Le modèle change : la simulation en cours n'est plus la sienne.
    emit commandeDemandee(arretAvantModification(modele) +
                          QStringLiteral("%1 = matlibre_sl_pile('annuler', %1);").arg(modele));
    poserEtat(QStringLiteral("Annulé."));
}

void FenetreSimulink::surRetablissement() {
    const QString modele = modeleChoisi();
    if (modele.isEmpty()) return;
    emit commandeDemandee(arretAvantModification(modele) +
                          QStringLiteral("%1 = matlibre_sl_pile('refaire', %1);").arg(modele));
    poserEtat(QStringLiteral("Rétabli."));
}

void FenetreSimulink::surLienSupprime(const QString& source, const QString& cible,
                                      int port, int sortie) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    const QString commande =
        sortie > 1 ? QStringLiteral("%1 = delete_line(%1, %2, %3, %4, %5);")
                         .arg(modele, chaineMatlab(source), chaineMatlab(cible))
                         .arg(port)
                         .arg(sortie)
                   : QStringLiteral("%1 = delete_line(%1, %2, %3, %4);")
                         .arg(modele, chaineMatlab(source), chaineMatlab(cible))
                         .arg(port);
    envoyerModification(commande,
                        QStringLiteral("Le lien de « %1 » vers « %2 » est retire.")
                            .arg(source, cible));
}

// Un signal se règle sur le port de sortie d'où il part, par sa poignée :
// la commande est celle qu'on taperait, en une ligne.
static QString portDeSortie(const QString& modele, const QString& source, int sortie) {
    return QStringLiteral("getfield(get_param(%1, %2, 'PortHandles'), 'Outport', {%3})")
        .arg(modele, chaineMatlab(source))
        .arg(sortie);
}

void FenetreSimulink::surSignalNomme(const QString& source, int sortie, const QString& nom) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(
        QStringLiteral("%1 = set_param(%1, %2, 'Name', %3);")
            .arg(modele, portDeSortie(modele, source, sortie), chaineMatlab(nom)),
        nom.isEmpty() ? QStringLiteral("Le signal de « %1 » n'a plus de nom.").arg(source)
                      : QStringLiteral("Le signal de « %1 » s'appelle « %2 ».")
                            .arg(source, nom));
}

void FenetreSimulink::surJournalisation(const QString& source, int sortie, bool actif) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    envoyerModification(
        QStringLiteral("%1 = set_param(%1, %2, 'DataLogging', '%3');")
            .arg(modele, portDeSortie(modele, source, sortie),
                 actif ? QStringLiteral("on") : QStringLiteral("off")),
        actif ? QStringLiteral("Le signal de « %1 » est journalisé : SIM le range "
                               "dans logsout.").arg(source)
              : QStringLiteral("Le signal de « %1 » n'est plus journalisé.").arg(source));
}

void FenetreSimulink::surBlocOuvert(const QString& nom) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    const BlocSchema* bloc = nullptr;
    for (const BlocSchema& b : dernier_.blocs)
        if (b.nom == nom) bloc = &b;
    if (!bloc) return;
    // Un sous-systeme ne se regle pas : il s'ouvre. C'est ce que fait
    // Simulink, et c'est la seule facon de voir le schema qu'il abrege.
    if (bloc->type == QLatin1String("subsystem") && !bloc->masque) {
        chemin_ = chemin_.isEmpty() ? nom : chemin_ + QLatin1Char('/') + nom;
        majChemin();
        emit schemaDemande(ancreAffichee());
        poserEtat(QStringLiteral("Ouvert « %1 ». « Remonter » ramene au schema "
                                 "du dessus.").arg(ancreAffichee()));
        return;
    }
    // Un Scope s'ouvre sur ses courbes, comme dans Simulink : celles de la
    // dernière simulation, ou une fenêtre vide qui attend qu'on simule.
    // Ses paramètres sont dans le menu du bloc.
    if (bloc->type == QLatin1String("scope")) {
        const QString racine = modeleChoisi();
        emit commandeDemandee(
            QStringLiteral("if exist('resultatSimulink', 'var'), "
                           "matlibre_sl_oscillo(resultatSimulink, %1, %2); else, "
                           "matlibre_sl_oscillo([], %1, %2); end")
                .arg(racine, chaineMatlab(chemin_.isEmpty() ? nom
                                                            : chemin_ + QLatin1Char('/') + nom)));
        poserEtat(QStringLiteral("« %1 » ouvert sur la dernière simulation ; ses "
                                 "paramètres sont dans son menu (clic droit).")
                      .arg(nom));
        return;
    }
    reglerBloc(nom);
}

void FenetreSimulink::reglerBloc(const QString& nom) {
    const QString modele = cibleModele();
    if (modele.isEmpty()) return;
    const BlocSchema* bloc = nullptr;
    for (const BlocSchema& b : dernier_.blocs)
        if (b.nom == nom) bloc = &b;
    if (!bloc) return;
    // Tous les réglages du type, avec leur valeur — donnée ou par défaut —
    // quand le schéma les porte : c'est la boîte de Simulink, où l'on voit
    // tout ce qui se règle. Seuls les champs touchés en ressortent.
    // Un masque dont tous les paramètres sont cachés n'en montre aucun : ses
    // réglages internes ne sont pas à montrer à leur place.
    const bool complet = bloc->masque || !bloc->parametresNoms.isEmpty();
    DialogueBloc boite(bloc->nom, bloc->type,
                       complet ? bloc->parametresNoms : bloc->reglagesNoms,
                       complet ? bloc->parametresValeurs : bloc->reglagesValeurs,
                       complet ? bloc->parametresChoix : QStringList(), this);
    if (bloc->masque)
        boite.montrerMasque(bloc->typeMasque, bloc->description, bloc->parametresLibelles);
    if (boite.exec() != QDialog::Accepted) return;

    // Une seule commande, quoi qu'on ait change : la console refuse ce
    // qu'on lui envoie pendant qu'elle calcule, si bien que deux commandes
    // d'affilee auraient perdu la seconde -- changer un reglage et
    // renommer aurait perdu le renommage. Le renommage vient en dernier
    // dans la ligne : ce qui precede designe encore le bloc par son
    // ancien nom.
    // Chaque valeur passe en chaîne MATLAB, apostrophes doublées : une
    // expression « u' * K » ou un nom « l'entrée » restaient sinon coupés
    // en deux. Un code sur plusieurs lignes se recoud par char(10).
    QStringList morceaux;
    for (const auto& couple : boite.changements())
        morceaux << QStringLiteral("%1 = set_param(%1, %2, '%3', %4);")
                        .arg(modele, chaineMatlab(nom), couple.first,
                             chaineMatlab(couple.second));
    const QString neuf = boite.nomDemande();
    if (!neuf.isEmpty() && neuf != nom) {
        demanderRenommage(nom);
        morceaux << QStringLiteral("%1 = set_param(%1, %2, 'Name', %3);")
                        .arg(modele, chaineMatlab(nom), chaineMatlab(neuf));
    }
    if (morceaux.isEmpty()) {
        poserEtat(QStringLiteral("Rien n'a change pour « %1 ».").arg(nom));
        return;
    }
    envoyerModification(morceaux.join(QLatin1Char(' ')),
                        QStringLiteral("Reglages de « %1 » enregistres dans le "
                                       "modele.")
                            .arg(neuf.isEmpty() ? nom : neuf));
}

void FenetreSimulink::surBlocDepose(const QPointF& place) {
    QTreeWidgetItem* item = bibliotheque_->currentItem();
    const QString type = item ? item->data(0, Qt::UserRole).toString() : QString();
    if (type.isEmpty()) {
        poserEtat(QStringLiteral("Choisissez un bloc dans la bibliotheque avant de "
                                 "le poser."));
        return;
    }
    const QString parametres = item->data(1, Qt::UserRole).toString();
    // Le bloc prend le nom qu'il porte dans la bibliothèque, numéroté s'il
    // est déjà pris : « Sine Wave », « Sine Wave1 », comme dans Simulink.
    const QString nom = nomLibre(item->text(0));
    nomsPoses_.insert(nom);
    // Un bloc pose garde la place ou on l'a lache : c'est POSITION qui la
    // retient, et le schema ne se replace donc plus tout seul.
    const double demiL = type == QLatin1String("sum") ? 0.5 : 0.85;
    QString arguments = QStringLiteral("'%1', '%2'").arg(type, nom);
    if (!parametres.isEmpty()) arguments += QStringLiteral(", ") + parametres;
    arguments += QStringLiteral(", 'Position', [%1 %2 %3 %4]")
                     .arg(ecrireNombre(place.x() - demiL), ecrireNombre(place.y() - 0.5),
                          ecrireNombre(place.x() + demiL), ecrireNombre(place.y() + 0.5));
    const QString modele = cibleModele();
    if (modele.isEmpty()) {
        // Aucun modele ouvert : comme dans Simulink, le bloc lache sur la
        // feuille ne se perd pas, il ouvre un modele neuf qui le porte.
        attendreNouveauModele();
        emit commandeDemandee(QStringLiteral("matlibre_sl_nouveau(%1);").arg(arguments));
        poserEtat(QStringLiteral("Un modèle neuf s'ouvre, avec « %1 ».").arg(nom));
        return;
    }
    envoyerModification(QStringLiteral("%1 = add_block(%1, %2);").arg(modele, arguments),
                        QStringLiteral("« %1 » pose sur la feuille.").arg(nom));
}

void FenetreSimulink::ajusterVue() {
    toile_->ajusterVue();
    toile_->update();
}

void FenetreSimulink::construireBarre() {
    auto* barre = addToolBar(QStringLiteral("Simulink"));
    barre->setObjectName(QStringLiteral("barreSimulink"));
    barre->setMovable(false);
    barre->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction* aNouveau = barre->addAction(iconeDessinee(QStringLiteral("modele"), 20),
                                         QStringLiteral("Nouveau modèle"));
    aNouveau->setToolTip(QStringLiteral(
        "Ouvrir un modèle vide sur la feuille, comme Simulink : « untitled »"));
    connect(aNouveau, &QAction::triggered, this, &FenetreSimulink::nouveauModele);
    QAction* aOuvrirFichier = barre->addAction(
        iconeDessinee(QStringLiteral("ouvrir"), 20), QStringLiteral("Ouvrir"));
    aOuvrirFichier->setToolTip(QStringLiteral(
        "Relire un modèle écrit en .m, et le poser dans l'espace de travail"));
    connect(aOuvrirFichier, &QAction::triggered, this, &FenetreSimulink::ouvrirModele);
    aEnregistrer_ = barre->addAction(iconeDessinee(QStringLiteral("enregistrer"), 20),
                                     QStringLiteral("Enregistrer"));
    aEnregistrer_->setToolTip(QStringLiteral(
        "Écrire un .m qui rebâtit le modèle : le format .slx n'est pas public"));
    connect(aEnregistrer_, &QAction::triggered, this,
            &FenetreSimulink::enregistrerModele);
    aProgramme_ = barre->addAction(iconeDessinee(QStringLiteral("script"), 20),
                                   QStringLiteral("Générer le .m"));
    aProgramme_->setToolTip(QStringLiteral(
        "Écrire le programme qui fait ce que le schéma fait, sans Simulink"));
    connect(aProgramme_, &QAction::triggered, this, &FenetreSimulink::genererProgramme);
    barre->addSeparator();

    aRemonter_ = barre->addAction(iconeDessinee(QStringLiteral("dossier-parent"), 20),
                                  QStringLiteral("Remonter"));
    aRemonter_->setToolTip(QStringLiteral(
        "Revenir au schéma qui contient le sous-système ouvert"));
    aRemonter_->setEnabled(false);
    connect(aRemonter_, &QAction::triggered, this, &FenetreSimulink::surRemontee);
    aOuvrir_ = barre->addAction(iconeDessinee(QStringLiteral("simulink"), 20),
                                QStringLiteral("Redessiner"));
    aOuvrir_->setToolTip(QStringLiteral("Retracer le schéma du modèle choisi"));
    connect(aOuvrir_, &QAction::triggered, this, &FenetreSimulink::ouvrirSchema);
    barre->addSeparator();

    // Les commandes de la simulation, avec les raccourcis de Simulink
    // (« Keyboard Shortcuts and Mouse Actions » : « Start simulation
    // Ctrl+T or F5 », « Stop simulation Ctrl+Shift+T »).
    aSimuler_ = barre->addAction(iconeDessinee(QStringLiteral("executer"), 20),
                                 QStringLiteral("Simuler"));
    aSimuler_->setShortcuts({QKeySequence(QStringLiteral("Ctrl+T")), QKeySequence(Qt::Key_F5)});
    aSimuler_->setToolTip(QStringLiteral("Lancer la simulation, ou la reprendre après une "
                                         "pause (Ctrl+T, F5)"));
    connect(aSimuler_, &QAction::triggered, this, &FenetreSimulink::simuler);
    aPause_ = barre->addAction(iconeDessinee(QStringLiteral("pause"), 20),
                               QStringLiteral("Pause"));
    aPause_->setToolTip(QStringLiteral("Suspendre la simulation ; « Simuler » la reprend"));
    connect(aPause_, &QAction::triggered, this, &FenetreSimulink::mettreEnPause);
    aPas_ = barre->addAction(iconeDessinee(QStringLiteral("pasapas"), 20),
                             QStringLiteral("Pas suivant"));
    aPas_->setToolTip(QStringLiteral("Avancer la simulation d'un pas ; le premier s'arrête "
                                     "à l'instant initial"));
    connect(aPas_, &QAction::triggered, this, &FenetreSimulink::pasSuivant);
    aArreter_ = barre->addAction(iconeDessinee(QStringLiteral("arret"), 20),
                                 QStringLiteral("Arrêter"));
    aArreter_->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+T")));
    aArreter_->setToolTip(QStringLiteral("Arrêter la simulation (Ctrl+Maj+T)"));
    connect(aArreter_, &QAction::triggered, this, &FenetreSimulink::arreterSimulation);
    barre->addWidget(new QLabel(QStringLiteral("  durée ")));
    duree_ = new QLineEdit(QStringLiteral("10"));
    duree_->setMaximumWidth(70);
    duree_->setToolTip(QStringLiteral("Instant final de la simulation, en secondes"));
    barre->addWidget(duree_);
    connect(duree_, &QLineEdit::editingFinished, this, &FenetreSimulink::surDureeChangee);
    barre->addWidget(new QLabel(QStringLiteral("  solveur ")));
    solveur_ = new QComboBox();
    solveur_->addItems({QStringLiteral("ode1"), QStringLiteral("ode2"),
                        QStringLiteral("ode3"), QStringLiteral("ode4"),
                        QStringLiteral("ode5"), QStringLiteral("FixedStepDiscrete")});
    solveur_->setToolTip(QStringLiteral(
        "Le solveur du modèle. ode1 : Euler explicite. ode2 à ode5 évaluent la "
        "dérivée en des points intermédiaires du pas et gagnent un ordre chacun ; "
        "ode14x et ode1be, implicites, tiennent les systèmes raides ; odeN applique la "
        "formule qu'on lui choisit. À pas variable, ode45 d'abord, ode15s ou daessc "
        "pour les systèmes raides. Le choix se pose sur le modèle ; Ctrl+E ouvre tous "
        "les réglages."));
    connect(solveur_, &QComboBox::currentIndexChanged, this,
            &FenetreSimulink::surSolveurChoisi);
    barre->addWidget(solveur_);
    barre->addWidget(new QLabel(QStringLiteral(" s  ")));
    aConfiguration_ = barre->addAction(QStringLiteral("Configuration"));
    aConfiguration_->setShortcut(QKeySequence(QStringLiteral("Ctrl+E")));
    aConfiguration_->setToolTip(QStringLiteral(
        "Paramètres de configuration (Ctrl+E) : temps, solveur, pas, tolérances, "
        "import et export des données, diagnostics"));
    connect(aConfiguration_, &QAction::triggered, this,
            &FenetreSimulink::ouvrirConfiguration);
    QAction* aInspecteur = barre->addAction(iconeDessinee(QStringLiteral("trace"), 20),
                                            QStringLiteral("Inspecteur de données"));
    aInspecteur->setToolTip(QStringLiteral(
        "Les signaux enregistrés par les simulations : les tracer, les superposer, "
        "comparer deux passages (Simulink.sdi.view)"));
    connect(aInspecteur, &QAction::triggered, this, &FenetreSimulink::inspecteurDemande);
    // Ctrl+U : sous le masque d'un sous-système, comme dans Simulink — le
    // double-clic, lui, en règle les paramètres.
    aSousMasque_ = new QAction(QStringLiteral("Regarder sous le masque"), this);
    aSousMasque_->setShortcut(QKeySequence(QStringLiteral("Ctrl+U")));
    connect(aSousMasque_, &QAction::triggered, this,
            [this] { regarderSousMasque(toile_->blocChoisi()); });
    addAction(aSousMasque_);
    auto* aMasque = new QAction(QStringLiteral("Éditer le masque"), this);
    aMasque->setObjectName(QStringLiteral("actionMasque"));
    aMasque->setShortcut(QKeySequence(QStringLiteral("Ctrl+M")));
    connect(aMasque, &QAction::triggered, this, [this] { editerMasque(toile_->blocChoisi()); });
    addAction(aMasque);
    barre->addSeparator();

    QAction* aAjuster = barre->addAction(QStringLiteral("Ajuster"));
    aAjuster->setToolTip(QStringLiteral("Ramener tout le schéma dans la vue"));
    connect(aAjuster, &QAction::triggered, this, &FenetreSimulink::ajusterVue);
    QAction* aPlus = barre->addAction(QStringLiteral("+"));
    aPlus->setToolTip(QStringLiteral("Agrandir"));
    connect(aPlus, &QAction::triggered, this, [this] { toile_->zoomer(1.25); });
    QAction* aMoins = barre->addAction(QStringLiteral("−"));
    aMoins->setToolTip(QStringLiteral("Réduire"));
    connect(aMoins, &QAction::triggered, this, [this] { toile_->zoomer(1 / 1.25); });
    barre->addSeparator();

    QAction* aBibliotheque = barre->addAction(QStringLiteral("Bibliothèque"));
    aBibliotheque->setCheckable(true);
    aBibliotheque->setChecked(true);
    connect(aBibliotheque, &QAction::toggled, this,
            [this](bool montrer) { dockBibliotheque_->setVisible(montrer); });
}

namespace {

// La place d'un bloc dans les bibliothèques de Simulink, d'après son
// chemin : « simulink/Sources/Sine Wave » est dans Simulink, famille
// Sources ; « fl_lib/Electrical/Electrical Elements/Resistor » dans
// Simscape, famille Electrical ; « sflib/Chart » dans Stateflow.
struct PlaceSimulink {
    QString bibliotheque;
    QString famille;
    QString nom;
};

PlaceSimulink placeDeChemin(const QString& chemin) {
    const QStringList morceaux = chemin.split(QLatin1Char('/'));
    PlaceSimulink p;
    p.nom = morceaux.last();
    const QString racine = morceaux.first();
    if (racine == QLatin1String("simulink")) {
        p.bibliotheque = QStringLiteral("Simulink");
        p.famille = morceaux.size() > 2 ? morceaux[1] : QString();
    } else if (racine == QLatin1String("fl_lib")) {
        p.bibliotheque = QStringLiteral("Simscape");
        p.famille = morceaux.size() > 2 ? morceaux[1] : QString();
    } else if (racine == QLatin1String("nesl_utility")) {
        p.bibliotheque = QStringLiteral("Simscape");
        p.famille = QStringLiteral("Utilities");
    } else if (racine == QLatin1String("sflib")) {
        p.bibliotheque = QStringLiteral("Stateflow");
    } else {
        p.bibliotheque = racine;
        p.famille = morceaux.size() > 2 ? morceaux[1] : QString();
    }
    return p;
}

// La famille de Simulink qui répond à une famille de la table, pour un
// bloc que le catalogue ne connaîtrait pas.
PlaceSimulink placeParDefaut(const BlocBibliotheque& b) {
    static const QMap<QString, QString> familles = {
        {QStringLiteral("Sources"), QStringLiteral("Sources")},
        {QStringLiteral("Sorties"), QStringLiteral("Sinks")},
        {QStringLiteral("Continu"), QStringLiteral("Continuous")},
        {QStringLiteral("Discret"), QStringLiteral("Discrete")},
        {QString::fromUtf8("Opérations"), QStringLiteral("Math Operations")},
        {QStringLiteral("Matrices"), QStringLiteral("Matrix Operations")},
        {QStringLiteral("Logique"), QStringLiteral("Logic and Bit Operations")},
        {QString::fromUtf8("Non-linéarités"), QStringLiteral("Discontinuities")},
        {QStringLiteral("Aiguillage"), QStringLiteral("Signal Routing")},
        {QStringLiteral("Fonctions"), QStringLiteral("User-Defined Functions")},
        {QString::fromUtf8("Sous-systèmes"), QStringLiteral("Ports & Subsystems")}};
    PlaceSimulink p;
    p.nom = QLatin1String(b.type);
    const QString famille = QString::fromUtf8(b.famille);
    if (famille == QLatin1String("Simscape")) {
        p.bibliotheque = QStringLiteral("Simscape");
        p.famille = QStringLiteral("Utilities");
    } else if (famille == QLatin1String("Stateflow")) {
        p.bibliotheque = QStringLiteral("Stateflow");
    } else {
        p.bibliotheque = QStringLiteral("Simulink");
        p.famille = familles.value(famille, famille);
    }
    return p;
}

const QString kCourants = QStringLiteral("Commonly Used Blocks");

QTreeWidgetItem* nouvelleFamille(QTreeWidgetItem* parent, QTreeWidget* arbre,
                                 const QString& nom) {
    auto* f = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(arbre);
    f->setText(0, nom);
    QFont grasse = f->font(0);
    grasse.setBold(true);
    f->setFont(0, grasse);
    // Une famille ne se glisse pas sur la feuille : seuls les blocs le font.
    f->setFlags(f->flags() & ~Qt::ItemIsDragEnabled);
    return f;
}

}  // namespace

void FenetreSimulink::construireBibliotheque() {
    bibliotheque_->clear();
    auto feuille = [](QTreeWidgetItem* parent, const BlocBibliotheque& b, const QString& nom) {
        auto* entree = new QTreeWidgetItem(parent);
        entree->setText(0, nom);
        entree->setText(1, QString::fromUtf8(b.resume));
        entree->setToolTip(0, QStringLiteral("%1 — %2").arg(nom, QString::fromUtf8(b.resume)));
        entree->setData(0, Qt::UserRole, QLatin1String(b.type));
        entree->setData(1, Qt::UserRole, QString::fromUtf8(b.parametres));
        return entree;
    };

    if (catalogue_.isEmpty()) {
        // En attendant le catalogue, que publie le fil de calcul : les
        // familles de la table, les blocs sous leur type.
        QTreeWidgetItem* famille = nullptr;
        QString familleCourante;
        for (const BlocBibliotheque* b = blocs; b->famille; ++b) {
            // Le fichier est en UTF-8 : lire « Opérations » comme du
            // Latin-1 donnait « OpÃ©rations » dans l'arbre.
            if (familleCourante != QString::fromUtf8(b->famille)) {
                familleCourante = QString::fromUtf8(b->famille);
                famille = nouvelleFamille(nullptr, bibliotheque_, familleCourante);
                famille->setExpanded(true);
            }
            feuille(famille, *b, QLatin1String(b->type));
        }
        filtrerBibliotheque(rechercheBibliotheque_ ? rechercheBibliotheque_->text() : QString());
        return;
    }

    // Comme le navigateur de bibliothèques de Simulink : « Simulink »,
    // « Simscape », « Stateflow », et dans chacune ses familles par ordre
    // alphabétique — « Commonly Used Blocks » en tête —, les blocs sous le
    // nom qu'ils y portent, eux aussi dans l'ordre alphabétique.
    struct Place {
        PlaceSimulink ou;
        const BlocBibliotheque* bloc;
    };
    QVector<Place> places;
    for (const BlocBibliotheque* b = blocs; b->famille; ++b) {
        const QStringList chemins = catalogue_.value(QLatin1String(b->type));
        QString chemin = b->chemin ? QLatin1String(b->chemin) : QString();
        if (chemin.isEmpty())
            for (const QString& c : chemins)
                if (!c.contains(QLatin1String("/") + kCourants + QLatin1String("/"))) {
                    chemin = c;
                    break;
                }
        PlaceSimulink ou = chemin.isEmpty() ? placeParDefaut(*b) : placeDeChemin(chemin);
        places.push_back({ou, b});
        // Les blocs de tous les jours sont aussi rangés à part, comme dans
        // Simulink.
        if (ou.bibliotheque == QLatin1String("Simulink") &&
            chemins.contains(QStringLiteral("simulink/") + kCourants + QLatin1Char('/') + ou.nom))
            places.push_back({{ou.bibliotheque, kCourants, ou.nom}, b});
    }
    auto rangBibliotheque = [](const QString& n) {
        if (n == QLatin1String("Simulink")) return 0;
        if (n == QLatin1String("Simscape")) return 1;
        if (n == QLatin1String("Stateflow")) return 2;
        return 3;
    };
    std::stable_sort(places.begin(), places.end(), [&](const Place& a, const Place& b) {
        const int ra = rangBibliotheque(a.ou.bibliotheque);
        const int rb = rangBibliotheque(b.ou.bibliotheque);
        if (ra != rb) return ra < rb;
        if (a.ou.bibliotheque != b.ou.bibliotheque) return a.ou.bibliotheque < b.ou.bibliotheque;
        if (a.ou.famille != b.ou.famille) {
            if (a.ou.famille == kCourants) return true;
            if (b.ou.famille == kCourants) return false;
            return a.ou.famille.compare(b.ou.famille, Qt::CaseInsensitive) < 0;
        }
        return a.ou.nom.compare(b.ou.nom, Qt::CaseInsensitive) < 0;
    });
    QTreeWidgetItem* bibliotheque = nullptr;
    QTreeWidgetItem* famille = nullptr;
    for (const Place& p : places) {
        if (!bibliotheque || bibliotheque->text(0) != p.ou.bibliotheque) {
            bibliotheque = nouvelleFamille(nullptr, bibliotheque_, p.ou.bibliotheque);
            bibliotheque->setExpanded(true);
            famille = nullptr;
        }
        QTreeWidgetItem* parent = bibliotheque;
        if (!p.ou.famille.isEmpty()) {
            if (!famille || famille->text(0) != p.ou.famille) {
                famille = nouvelleFamille(bibliotheque, nullptr, p.ou.famille);
                famille->setExpanded(p.ou.famille == kCourants);
            }
            parent = famille;
        }
        feuille(parent, *p.bloc, p.ou.nom);
    }
    filtrerBibliotheque(rechercheBibliotheque_ ? rechercheBibliotheque_->text() : QString());
}

void FenetreSimulink::definirCatalogue(const QMap<QString, QStringList>& chemins) {
    if (chemins.isEmpty() || chemins == catalogue_) return;
    catalogue_ = chemins;
    construireBibliotheque();
}

// La recherche montre les blocs dont le nom, le type ou la description
// contient le texte, et ouvre leurs familles ; vide, elle rend l'arbre tel
// qu'il était rangé.
void FenetreSimulink::filtrerBibliotheque(const QString& texte) {
    const QString cherche = texte.trimmed();
    std::function<bool(QTreeWidgetItem*)> visiter = [&](QTreeWidgetItem* item) {
        if (item->childCount() == 0 && !item->data(0, Qt::UserRole).toString().isEmpty()) {
            const bool garde =
                cherche.isEmpty() || item->text(0).contains(cherche, Qt::CaseInsensitive) ||
                item->text(1).contains(cherche, Qt::CaseInsensitive) ||
                item->data(0, Qt::UserRole).toString().contains(cherche, Qt::CaseInsensitive);
            item->setHidden(!garde);
            return garde;
        }
        bool visible = false;
        for (int k = 0; k < item->childCount(); ++k) visible = visiter(item->child(k)) || visible;
        item->setHidden(!visible);
        if (!cherche.isEmpty() && visible) item->setExpanded(true);
        else if (cherche.isEmpty())
            item->setExpanded(!item->parent() || item->text(0) == kCourants ||
                              catalogue_.isEmpty());
        return visible;
    };
    for (int k = 0; k < bibliotheque_->topLevelItemCount(); ++k)
        visiter(bibliotheque_->topLevelItem(k));
}

QTreeWidgetItem* FenetreSimulink::entreeBibliotheque(const QString& type) const {
    for (QTreeWidgetItemIterator it(bibliotheque_); *it; ++it)
        if ((*it)->data(0, Qt::UserRole).toString() == type) return *it;
    return nullptr;
}

QList<QTreeWidgetItem*> FenetreSimulink::blocsPour(const QString& texte) const {
    const QString cherche = texte.trimmed();
    QList<QTreeWidgetItem*> debut, dedans, ailleurs;
    QSet<QString> vus;
    for (QTreeWidgetItemIterator it(bibliotheque_); *it; ++it) {
        QTreeWidgetItem* item = *it;
        const QString type = item->data(0, Qt::UserRole).toString();
        if (type.isEmpty()) continue;
        // Un bloc rangé aussi dans « Commonly Used Blocks » ne se propose
        // qu'une fois.
        const QString cle = item->text(0) + QLatin1Char('|') + type + QLatin1Char('|') +
                            item->data(1, Qt::UserRole).toString();
        if (vus.contains(cle)) continue;
        vus.insert(cle);
        if (cherche.isEmpty() || item->text(0).startsWith(cherche, Qt::CaseInsensitive))
            debut << item;
        else if (item->text(0).contains(cherche, Qt::CaseInsensitive))
            dedans << item;
        else if (item->text(1).contains(cherche, Qt::CaseInsensitive) ||
                 type.contains(cherche, Qt::CaseInsensitive))
            ailleurs << item;
    }
    auto parNom = [](QTreeWidgetItem* a, QTreeWidgetItem* b) {
        return a->text(0).compare(b->text(0), Qt::CaseInsensitive) < 0;
    };
    std::stable_sort(debut.begin(), debut.end(), parNom);
    std::stable_sort(dedans.begin(), dedans.end(), parNom);
    std::stable_sort(ailleurs.begin(), ailleurs.end(), parNom);
    return debut + dedans + ailleurs;
}

void FenetreSimulink::poserBloc(QTreeWidgetItem* entree, const QPointF& place) {
    if (!entree) return;
    bibliotheque_->setCurrentItem(entree);
    surBlocDepose(place);
}

namespace {

// La liste de l'insertion rapide : un champ où l'on tape, les blocs qui
// répondent dessous. Entrée pose le bloc choisi, Échap referme ; les
// flèches parcourent la liste sans quitter le champ.
class InsertionRapide : public QFrame {
public:
    using Chercher = std::function<QList<QTreeWidgetItem*>(const QString&)>;
    InsertionRapide(QWidget* parent, Chercher chercher,
                    std::function<void(QTreeWidgetItem*)> choisir,
                    std::function<void(const QString&)> annoter)
        : QFrame(parent, Qt::Popup), chercher_(std::move(chercher)), choisir_(std::move(choisir)),
          annoter_(std::move(annoter)) {
        setObjectName(QStringLiteral("insertionRapide"));
        setFrameShape(QFrame::StyledPanel);
        setAttribute(Qt::WA_DeleteOnClose);
        auto* colonne = new QVBoxLayout(this);
        colonne->setContentsMargins(4, 4, 4, 4);
        champ_ = new QLineEdit;
        champ_->setPlaceholderText(
            QStringLiteral("Nom d'un bloc (gain, sine, scope…) ou texte d'une annotation"));
        liste_ = new QListWidget;
        liste_->setMinimumSize(340, 220);
        colonne->addWidget(champ_);
        colonne->addWidget(liste_);
        champ_->installEventFilter(this);
        QObject::connect(champ_, &QLineEdit::textChanged, this, [this] { remplir(); });
        QObject::connect(champ_, &QLineEdit::returnPressed, this, [this] { accepter(); });
        QObject::connect(liste_, &QListWidget::itemActivated, this, [this] { accepter(); });
        remplir();
        champ_->setFocus();
    }
    QLineEdit* champ() const { return champ_; }
    QListWidget* liste() const { return liste_; }

protected:
    bool eventFilter(QObject* objet, QEvent* evenement) override {
        if (objet == champ_ && evenement->type() == QEvent::KeyPress) {
            auto* touche = static_cast<QKeyEvent*>(evenement);
            if (touche->key() == Qt::Key_Down || touche->key() == Qt::Key_Up) {
                const int pas = touche->key() == Qt::Key_Down ? 1 : -1;
                const int rang = qBound(0, liste_->currentRow() + pas, liste_->count() - 1);
                liste_->setCurrentRow(rang);
                return true;
            }
            if (touche->key() == Qt::Key_Escape) {
                close();
                return true;
            }
        }
        return QFrame::eventFilter(objet, evenement);
    }

private:
    // Champ vide, « Créer une annotation » vient en tête : c'est l'option
    // par défaut de Simulink. Un texte tapé : les blocs qui y répondent,
    // puis l'annotation qui porte ce texte.
    void remplir() {
        liste_->clear();
        const QString texte = champ_->text();
        entrees_ = chercher_(texte);
        rangAnnotation_ = -1;
        if (texte.isEmpty()) {
            rangAnnotation_ = 0;
            new QListWidgetItem(QStringLiteral("Créer une annotation"), liste_);
        }
        for (QTreeWidgetItem* e : entrees_) {
            auto* ligne = new QListWidgetItem(
                QStringLiteral("%1   —   %2").arg(e->text(0), e->text(1)), liste_);
            ligne->setToolTip(e->data(0, Qt::UserRole).toString());
        }
        if (!texte.isEmpty()) {
            rangAnnotation_ = liste_->count();
            new QListWidgetItem(QStringLiteral("Créer une annotation « %1 »").arg(texte), liste_);
        }
        if (liste_->count() > 0) liste_->setCurrentRow(0);
    }
    void accepter() {
        const int rang = liste_->currentRow();
        if (rang == rangAnnotation_) {
            const QString texte = champ_->text();
            close();
            annoter_(texte);
            return;
        }
        const int k = (rangAnnotation_ == 0) ? rang - 1 : rang;
        if (k < 0 || k >= entrees_.size()) return;
        QTreeWidgetItem* choisi = entrees_[k];
        close();
        choisir_(choisi);
    }

    Chercher chercher_;
    std::function<void(QTreeWidgetItem*)> choisir_;
    std::function<void(const QString&)> annoter_;
    int rangAnnotation_ = -1;
    QLineEdit* champ_;
    QListWidget* liste_;
    QList<QTreeWidgetItem*> entrees_;
};

}  // namespace

void FenetreSimulink::ouvrirInsertionRapide(const QPointF& place, const QPoint& ecran) {
    auto* liste = new InsertionRapide(
        this, [this](const QString& texte) { return blocsPour(texte); },
        [this, place](QTreeWidgetItem* entree) { poserBloc(entree, place); },
        [this, place](const QString& texte) { poserAnnotation(place, texte); });
    liste->move(ecran);
    liste->show();
    poserEtat(QStringLiteral("Tapez le nom d'un bloc, puis Entrée pour le poser ici ; "
                             "Entrée sur un champ vide crée une annotation."));
}

QString FenetreSimulink::nomLibre(const QString& base) const {
    // Les noms qu'on vient de demander comptent aussi : deux blocs lâchés
    // avant que le schéma ne revienne n'ont pas à porter le même nom.
    QSet<QString> pris = nomsPoses_;
    for (const BlocSchema& b : dernier_.blocs) pris.insert(b.nom);
    if (!pris.contains(base)) return base;
    for (int k = 1;; ++k) {
        const QString nom = base + QString::number(k);
        if (!pris.contains(nom)) return nom;
    }
}

void FenetreSimulink::definirModeles(const QStringList& noms) {
    const QString choisi = modeleChoisi();
    modeles_->blockSignals(true);
    modeles_->clear();
    for (const QString& nom : noms) modeles_->addItem(nom);
    if (!choisi.isEmpty())
        // Garder la sélection quand le modèle est toujours là : sans cela,
        // chaque commande tapée dans la console la ferait sauter.
        for (int k = 0; k < modeles_->count(); ++k)
            if (modeles_->item(k)->text() == choisi) modeles_->setCurrentRow(k);
    // Le modele qu'on vient de creer, s'il est arrive : on l'ouvre, comme
    // Simulink ouvre le modele neuf. Le moteur publie la liste apres
    // chaque commande ; au-dela de quelques publications sans lui, la
    // creation a echoue et l'on cesse de l'attendre.
    if (attenteNouveau_ > 0) {
        for (int k = 0; k < modeles_->count(); ++k)
            if (!avantNouveau_.contains(modeles_->item(k)->text())) {
                modeles_->setCurrentRow(k);
                attenteNouveau_ = 0;
                break;
            }
        if (attenteNouveau_ > 0) --attenteNouveau_;
    }
    if (modeles_->currentRow() < 0 && modeles_->count() > 0) modeles_->setCurrentRow(0);
    modeles_->blockSignals(false);

    if (noms.isEmpty()) {
        etatModeles_->setText(QStringLiteral(
            "Aucun modèle dans l'espace de travail. « Nouveau modèle » en ouvre "
            "un vide ; un bloc glissé sur la feuille aussi."));
    } else {
        etatModeles_->setText(QStringLiteral(
            "%1 modèle(s). Les variables sont partagées : un paramètre écrit "
            "« K » vaut ce que vaut K dans l'espace de travail.").arg(noms.size()));
    }
    ajusterBoutons();
    // Le modèle affiché a pu changer sous nos pieds — une commande de la
    // console peut lui ajouter un bloc. On redemande son schéma, qui est
    // ainsi toujours celui de la valeur d'à présent.
    const QString courant = modeleChoisi();
    if (courant != modeleLu_) quitterLecture();
    // Si le modele affiche a change sous nos pieds -- efface de l'espace
    // de travail, par exemple --, le chemin ouvert designait ses blocs :
    // il n'a plus de sens dans celui qui prend sa place.
    if (courant != choisi && !chemin_.isEmpty()) {
        chemin_.clear();
        majChemin();
    }
    // Seulement si la fenêtre est ouverte : retracer un schéma après
    // chaque commande de la console coûterait un dessin à qui ne le
    // regarde pas.
    if (!courant.isEmpty() && (isVisible() || attendReponse_)) emit schemaDemande(ancreAffichee());
    if (courant.isEmpty()) {
        affiche_.clear();
        titreToile_->setText(QStringLiteral("Aucun schéma"));
        explorateur_->clear();
    }
}

void FenetreSimulink::definirSchema(const SchemaSimulink& recu) {
    if (recu.nom != ancreAffichee()) return;   // une réponse en retard
    SchemaSimulink schema = recu;
    // Un point d'arrêt atteint au milieu d'un morceau : la simulation n'est
    // plus dans sa table pendant qu'elle avance, et ne dit rien de neuf.
    if (schema.simulation.enSuspens) schema.simulation = dernier_.simulation;
    for (const BlocSchema& b : schema.blocs) nomsPoses_.remove(b.nom);
    explorateur_->clear();
    if (!schema.erreur.isEmpty()) {
        titreToile_->setText(QStringLiteral("%1 — %2").arg(schema.nom, schema.erreur));
        toile_->vider();
        quitterLecture();
        poserEtat(schema.erreur);
        return;
    }
    affiche_ = schema.nom;
    dernier_ = schema;
    toile_->definirSchema(schema);
    suivreMasque(schema);
    const QString etatSimulation = suivreSimulation(schema.simulation);
    // La barre montre les réglages du modèle : son solveur, sa durée. Ce
    // n'est pas un choix de l'utilisateur, rien ne doit partir.
    if (chemin_.isEmpty() && !schema.configuration.isEmpty()) {
        majReglages_ = true;
        const QStringList offerts = schema.solveursFixes + schema.solveursVariables;
        if (!offerts.isEmpty()) {
            QStringList actuels;
            for (int k = 0; k < solveur_->count(); ++k) actuels << solveur_->itemText(k);
            if (actuels != offerts) {
                solveur_->clear();
                solveur_->addItems(offerts);
            }
        }
        const int rang = solveur_->findText(schema.configuration.value(QStringLiteral("Solver")),
                                            Qt::MatchFixedString);
        if (rang >= 0) solveur_->setCurrentIndex(rang);
        const QString fin = schema.configuration.value(QStringLiteral("StopTime"));
        dureeModele_ = fin;
        // Une durée qu'on est en train de taper reste ; le focus seul ne la
        // garde pas, sans quoi « Simuler » imposerait un StopTime périmé.
        if (!fin.isEmpty() && !(duree_->hasFocus() && duree_->isModified())) duree_->setText(fin);
        majReglages_ = false;
    }
    titreToile_->setText(QStringLiteral("%1 — %2 bloc(s), %3 lien(s)")
                             .arg(schema.nom)
                             .arg(schema.blocs.size())
                             .arg(schema.liens.size()));
    auto* rubriqueBlocs = new QTreeWidgetItem(explorateur_);
    rubriqueBlocs->setText(0, QStringLiteral("Blocs (%1)").arg(schema.blocs.size()));
    QFont grasse = rubriqueBlocs->font(0);
    grasse.setBold(true);
    rubriqueBlocs->setFont(0, grasse);
    for (const BlocSchema& b : schema.blocs)
        (new QTreeWidgetItem(rubriqueBlocs))
            ->setText(0, QStringLiteral("%1 — %2").arg(b.nom, b.type));
    rubriqueBlocs->setExpanded(true);
    auto* rubriqueLiens = new QTreeWidgetItem(explorateur_);
    rubriqueLiens->setText(0, QStringLiteral("Liens (%1)").arg(schema.liens.size()));
    rubriqueLiens->setFont(0, grasse);
    for (const LienSchema& l : schema.liens) {
        const QString source = (l.source >= 1 && l.source <= schema.blocs.size())
                                   ? schema.blocs[l.source - 1].nom
                                   : QStringLiteral("?");
        const QString cible = (l.cible >= 1 && l.cible <= schema.blocs.size())
                                  ? schema.blocs[l.cible - 1].nom
                                  : QStringLiteral("?");
        QString texte = l.sortie > 1 ? QStringLiteral("%1 (sortie %2) → %3 (entrée %4)")
                                           .arg(source)
                                           .arg(l.sortie)
                                           .arg(cible)
                                           .arg(l.port)
                                     : QStringLiteral("%1 → %2 (entrée %3)")
                                           .arg(source, cible)
                                           .arg(l.port);
        if (!l.nom.isEmpty()) texte += QStringLiteral(" : « %1 »").arg(l.nom);
        if (l.journal) texte += QStringLiteral(", journalisé");
        (new QTreeWidgetItem(rubriqueLiens))->setText(0, texte);
    }
    rubriqueLiens->setExpanded(true);
    if (!schema.connexions.isEmpty()) {
        auto* rubriqueConnexions = new QTreeWidgetItem(explorateur_);
        rubriqueConnexions->setText(
            0, QStringLiteral("Connexions (%1)").arg(schema.connexions.size()));
        rubriqueConnexions->setFont(0, grasse);
        auto nomPort = [&schema](int bloc, int code) {
            const QString nom = (bloc >= 1 && bloc <= schema.blocs.size())
                                    ? schema.blocs[bloc - 1].nom
                                    : QStringLiteral("?");
            return QStringLiteral("%1/%2%3")
                .arg(nom, code > 0 ? QStringLiteral("LConn") : QStringLiteral("RConn"))
                .arg(qAbs(code));
        };
        for (const ConnexionSchema& c : schema.connexions)
            (new QTreeWidgetItem(rubriqueConnexions))
                ->setText(0, QStringLiteral("%1 — %2").arg(nomPort(c.a, c.pa),
                                                           nomPort(c.b, c.pb)));
        rubriqueConnexions->setExpanded(true);
    }
    if (!etatSimulation.isEmpty())
        poserEtat(etatSimulation);
    else if (!lecture_)
        poserEtat(QStringLiteral("Schéma de « %1 » à jour.").arg(schema.nom));
}

QString FenetreSimulink::modeleChoisi() const {
    QListWidgetItem* item = modeles_->currentItem();
    return item ? item->text() : QString();
}

QString FenetreSimulink::ligneInsertion() const {
    QTreeWidgetItem* item = bibliotheque_->currentItem();
    if (!item || item->data(0, Qt::UserRole).toString().isEmpty()) return QString();
    const QString type = item->data(0, Qt::UserRole).toString();
    const QString parametres = item->data(1, Qt::UserRole).toString();
    // Le nom du bloc dans la bibliothèque, « Sine Wave » : il suffit d'un
    // nom, et celui-là se renomme d'un geste dans l'éditeur.
    QString nom = item->text(0);
    nom.replace(QLatin1Char('\''), QStringLiteral("''"));
    QString ligne = QStringLiteral("m = add_block(m, '%1', '%2'").arg(type, nom);
    if (!parametres.isEmpty()) ligne += QStringLiteral(", ") + parametres;
    ligne += QStringLiteral(");");
    return ligne;
}

void FenetreSimulink::montrerBloc() {
    QTreeWidgetItem* item = bibliotheque_->currentItem();
    const QString type = item ? item->data(0, Qt::UserRole).toString() : QString();
    bInserer_->setEnabled(!type.isEmpty());
    if (type.isEmpty()) {
        description_->setText(QStringLiteral(
            "Choisissez un bloc, puis glissez-le sur la feuille ; « Insérer » "
            "écrit plutôt sa ligne ADD_BLOCK dans l'éditeur."));
        return;
    }
    description_->setText(QStringLiteral("%1 (%2) — %3\n%4")
                              .arg(item->text(0), type, item->text(1), ligneInsertion()));
}

void FenetreSimulink::ajusterBoutons() {
    const bool choisi = !modeleChoisi().isEmpty();
    if (aOuvrir_) aOuvrir_->setEnabled(choisi);
    if (aSimuler_) aSimuler_->setEnabled(choisi && !lecture_);
    const bool active = choisi && dernier_.simulation.active;
    if (aPause_) aPause_->setEnabled(lecture_);
    if (aPas_) aPas_->setEnabled(choisi && !lecture_);
    if (aArreter_) aArreter_->setEnabled(lecture_ || active);
    if (aEnregistrer_) aEnregistrer_->setEnabled(choisi);
    if (aProgramme_) aProgramme_->setEnabled(choisi);
}

void FenetreSimulink::surModeleChoisi() {
    // Un modele choisi a la main l'emporte sur celui qu'on attendait.
    attenteNouveau_ = 0;
    // Changer de modele ferme les sous-systemes ouverts : le chemin
    // designait des blocs de l'ancien, et n'a plus de sens dans le neuf.
    chemin_.clear();
    majChemin();
    if (modeleChoisi() != modeleLu_) quitterLecture();
    // L'état de la simulation montré était celui de l'ancien.
    dernier_.simulation = SimulationSchema();
    ajusterBoutons();
    const QString nom = modeleChoisi();
    if (!nom.isEmpty()) emit schemaDemande(nom);
}

void FenetreSimulink::poserEtat(const QString& texte) {
    statusBar()->showMessage(texte);
}

void FenetreSimulink::insererBloc() {
    const QString ligne = ligneInsertion();
    if (ligne.isEmpty()) return;
    emit insertionDemandee(ligne);
    poserEtat(QStringLiteral("Ligne écrite dans l'éditeur : %1").arg(ligne));
}

void FenetreSimulink::ouvrirSchema() {
    const QString ancre = ancreAffichee();
    if (!ancre.isEmpty()) emit schemaDemande(ancre);
}

void FenetreSimulink::simuler() {
    const QString nom = modeleChoisi();
    if (nom.isEmpty() || lecture_) return;
    if (!dureeValable()) return;
    // Le résultat reste dans l'espace de travail sous « resultatSimulink » :
    // la simulation n'est pas un cul-de-sac, on la reprend au clavier. Le
    // solveur est sur le modèle, où la barre et la boîte de configuration
    // l'ont posé, et SIM l'y lit. Une simulation en pause reprend où elle
    // en était.
    const bool reprise = simulationEnCours();
    // Une durée tapée sans être validée vaut quand même : elle devient le
    // StopTime du modèle, que la simulation en pause suit aussi.
    surDureeChangee();
    lecture_ = true;
    envoyerMorceau(QStringLiteral("'morceau'"), !reprise);
    const QString choisi = solveur_ ? solveur_->currentText() : QString();
    poserEtat(reprise ? QStringLiteral("Simulation de « %1 » reprise.").arg(nom)
                      : QStringLiteral("Simulation de « %1 » sur %2 s par %3 ; ses Scopes "
                                       "montrent le résultat, et le relevé entier est dans "
                                       "resultatSimulink.")
                            .arg(nom, duree_->text(),
                                 choisi.isEmpty() ? QStringLiteral("ode1") : choisi));
    ajusterBoutons();
}

// Une simulation à poursuivre : celle que montre le schéma, ou celle qu'une
// demande encore sans réponse vient de commencer.
bool FenetreSimulink::simulationEnCours() const {
    if (attendReponse_ && modeleLu_ == modeleChoisi()) return !arretDemande_;
    return dernier_.simulation.active && !dernier_.simulation.terminee;
}

// Un morceau de simulation : MATLIBRE_SL_PAS avance du morceau DUREE. Une
// simulation neuve abandonne la précédente.
void FenetreSimulink::envoyerMorceau(const QString& duree, bool neuve) {
    const QString nom = modeleChoisi();
    if (nom.isEmpty()) return;
    modeleLu_ = nom;
    attendReponse_ = true;
    arretDemande_ = false;
    ++jeton_;
    emit commandeDemandee(
        (neuve ? QStringLiteral("matlibre_sl_pas('arreter', '%1'); ").arg(nom) : QString()) +
        QStringLiteral("matlibre_sl_pas('avancer', '%1', %2, [], %3);")
            .arg(nom, duree, QString::number(jeton_)));
}

// La pause : aucun morceau ne suit celui qui est parti, et ce que la
// simulation a relevé va dans l'espace de travail, comme dans Simulink
// (« the simulation writes logged data to the workspace »).
void FenetreSimulink::mettreEnPause() {
    if (!lecture_) return;
    lecture_ = false;
    emit commandeDemandee(QStringLiteral("matlibre_sl_pas('relever', '%1');").arg(modeleLu_));
    poserEtat(QStringLiteral("La simulation se met en pause à la fin du morceau en cours."));
    ajusterBoutons();
}

void FenetreSimulink::definirArretDebogueur(bool arrete) {
    if (arrete)
        poserEtat(QStringLiteral("Calcul arrêté sur un point d'arrêt : les gestes de l'éditeur "
                                 "passeront à la reprise."));
}

void FenetreSimulink::quitterLecture() {
    if (lecture_)
        emit commandeDemandee(
            QStringLiteral("matlibre_sl_pas('relever', '%1');").arg(modeleLu_));
    lecture_ = false;
    attendReponse_ = false;
    ajusterBoutons();
}

bool FenetreSimulink::dureeValable() {
    // StopTime peut être une expression, « Tf » : le moteur l'évaluera.
    bool nombre = false;
    const QString texte = duree_->text().trimmed();
    const double fin = texte.toDouble(&nombre);
    if (!texte.isEmpty() && (!nombre || fin > 0)) return true;
    poserEtat(QStringLiteral("La durée doit être un nombre de secondes positif."));
    return false;
}

void FenetreSimulink::pasSuivant() {
    if (modeleChoisi().isEmpty() || lecture_ || !dureeValable()) return;
    const bool neuve = !simulationEnCours();
    surDureeChangee();
    envoyerMorceau(QStringLiteral("'pas'"), neuve);
    poserEtat(QStringLiteral("Un pas de simulation."));
}

void FenetreSimulink::arreterSimulation() {
    const QString nom = modeleChoisi();
    if (nom.isEmpty()) return;
    lecture_ = false;
    arretDemande_ = true;
    dernier_.simulation = SimulationSchema();
    emit commandeDemandee(QStringLiteral("matlibre_sl_pas('arreter', '%1');").arg(nom));
    poserEtat(QStringLiteral("Simulation arrêtée ; son relevé reste dans resultatSimulink."));
    ajusterBoutons();
}

// Chaque schéma porte l'état de la simulation : l'instant simulé pour la
// barre d'état, les valeurs des ports pour les étiquettes des fils, et la
// réponse à la dernière demande d'avancer — en lecture, on envoie alors le
// morceau suivant, ou l'on s'arrête à la fin ou sur une erreur.
QString FenetreSimulink::suivreSimulation(const SimulationSchema& simulation) {
    const QString prefixe = chemin_.isEmpty() ? QString() : chemin_ + QLatin1Char('/');
    QMap<QString, QString> vue;
    for (auto it = simulation.valeurs.constBegin(); it != simulation.valeurs.constEnd(); ++it) {
        if (!it.key().startsWith(prefixe)) continue;
        const QString reste = it.key().mid(prefixe.size());
        const int deuxPoints = reste.lastIndexOf(QLatin1Char(':'));
        if (deuxPoints < 0 || reste.left(deuxPoints).contains(QLatin1Char('/'))) continue;
        vue.insert(reste, it.value());
    }
    toile_->definirValeurs(vue, simulation.active, simulation.course, simulation.morceaux);
    tempsSimule_->setText(simulation.active
                              ? QStringLiteral("T=%1").arg(simulation.t, 0, 'g', 6)
                              : QString());
    QString annonce;
    if (attendReponse_ && simulation.jeton == jeton_) {
        attendReponse_ = false;
        if (!simulation.erreur.isEmpty()) {
            lecture_ = false;
            annonce = QStringLiteral("Simulation interrompue : %1").arg(simulation.erreur);
        } else if (!simulation.active || simulation.terminee) {
            lecture_ = false;
            annonce = QStringLiteral("Simulation terminée à T=%1.").arg(simulation.t, 0, 'g', 6);
        } else if (lecture_) {
            envoyerMorceau(QStringLiteral("'morceau'"), false);
        }
    }
    if (annonce.isEmpty() && !lecture_ && !attendReponse_ && simulation.active &&
        !simulation.terminee)
        annonce = QStringLiteral("Simulation en pause à T=%1 ; « Simuler » la reprend, « Pas "
                                 "suivant » avance d'un pas.")
                      .arg(simulation.t, 0, 'g', 6);
    ajusterBoutons();
    return annonce;
}

// La liste des solveurs a changé. Quand c'est l'utilisateur, le choix se
// pose sur le modèle — une seule commande, qu'on peut défaire.
void FenetreSimulink::surSolveurChoisi(int rang) {
    if (majReglages_ || rang < 0) return;
    const QString modele = modeleChoisi();
    if (modele.isEmpty()) return;
    const QString choisi = solveur_->itemText(rang);
    if (choisi == dernier_.configuration.value(QStringLiteral("Solver"))) return;
    envoyerModification(QStringLiteral("%1 = set_param(%1, 'Solver', %2);")
                            .arg(modele, chaineMatlab(choisi)),
                        QStringLiteral("Le solveur de « %1 » est désormais %2.")
                            .arg(modele, choisi));
}

// La durée de la barre est le StopTime du modèle, comme dans Simulink. Ce
// réglage ne passe pas par ENVOYERMODIFICATION : il se change pendant la
// simulation (« Modify some configuration parameters, including the stop
// time »), qui continue ; et il est du modèle, même vu d'un sous-système.
void FenetreSimulink::surDureeChangee() {
    if (majReglages_) return;
    const QString modele = modeleChoisi();
    const QString texte = duree_->text().trimmed();
    duree_->setModified(false);
    if (modele.isEmpty() || dureeModele_.isEmpty() || texte.isEmpty() || texte == dureeModele_)
        return;
    dureeModele_ = texte;
    emit commandeDemandee(QStringLiteral("matlibre_sl_pile('poser', %1); "
                                         "%1 = set_param(%1, 'StopTime', %2);")
                              .arg(modele, chaineMatlab(texte)));
    poserEtat(QStringLiteral("La simulation de « %1 » s'arrêtera à %2 s.").arg(modele, texte));
}

// Ctrl+U : ouvrir le sous-système choisi, fût-il masqué.
void FenetreSimulink::regarderSousMasque(const QString& nom) {
    for (const BlocSchema& b : dernier_.blocs) {
        if (b.nom != nom || b.type != QLatin1String("subsystem")) continue;
        chemin_ = chemin_.isEmpty() ? nom : chemin_ + QLatin1Char('/') + nom;
        majChemin();
        emit schemaDemande(ancreAffichee());
        poserEtat(QStringLiteral("Sous le masque de « %1 ». « Remonter » ramène au "
                                 "schéma du dessus.").arg(nom));
        return;
    }
    poserEtat(QStringLiteral("Choisissez d'abord un sous-système."));
}

// --- l'editeur de masque ------------------------------------------------------

// Un seul editeur a la fois : ouvrir le masque d'un autre bloc perdrait ce
// qu'on n'a pas encore enregistre dans le premier.
void FenetreSimulink::editerMasque(const QString& nom) {
    if (nom.isEmpty() || ancreAffichee().isEmpty()) {
        poserEtat(QStringLiteral("Choisissez d'abord le bloc à masquer."));
        return;
    }
    if (editeurMasque_) {
        editeurMasque_->show();
        editeurMasque_->raise();
        editeurMasque_->activateWindow();
        if (editeurMasque_->bloc() != nom || ancreMasque_ != ancreAffichee())
            poserEtat(QStringLiteral("L'éditeur de masque est ouvert sur « %1 » : fermez-le "
                                     "d'abord.").arg(editeurMasque_->bloc()));
        return;
    }
    ancreMasque_ = ancreAffichee();
    apercuMasque_ = ApercuMasque::Aucun;
    ++numeroMasque_;
    editeurMasque_ = new EditeurMasque(nom, this);
    editeurMasque_->setAttribute(Qt::WA_DeleteOnClose);
    connect(editeurMasque_, &QDialog::finished, this, [this] { editeurMasque_ = nullptr; });
    connect(editeurMasque_, &EditeurMasque::essaiDemande, this, [this](FicheMasque::But but) {
        FicheMasque fiche = editeurMasque_->fiche();
        fiche.ancre = ancreMasque_;
        fiche.bloc = editeurMasque_->bloc();
        fiche.but = but;
        fiche.editeur = numeroMasque_;
        emit essaiMasqueDemande(fiche);
    });
    connect(editeurMasque_, &EditeurMasque::suppressionDemandee, this, [this] {
        const QString bloc = editeurMasque_->bloc();
        const QString modele = cibleDe(ancreMasque_);
        modifierSysteme(ancreMasque_,
                        QStringLiteral("%1 = matlibre_sl_editeur_masque('demasquer', %1, %2);")
                            .arg(modele, chaineMatlab(bloc)),
                        QStringLiteral("« %1 » n'a plus de masque.").arg(bloc));
        editeurMasque_->noterEnregistre(editeurMasque_->fiche());
        editeurMasque_->close();
    });
    suivreMasque(dernier_);
    editeurMasque_->show();
}

// Le schéma vient de changer : l'aperçu de l'icône, et le masque s'il a
// changé ailleurs — Ctrl+Z, SET_PARAM, la boîte du bloc.
void FenetreSimulink::suivreMasque(const SchemaSimulink& schema) {
    suivreNomMasque(schema);
    if (!editeurMasque_) return;
    if (apercuMasque_ == ApercuMasque::AttendSchema) {
        apercuMasque_ = ApercuMasque::Aucun;
        const QString nom = editeurMasque_->bloc();
        if (schema.nom == ancreMasque_)
            QTimer::singleShot(0, this, [this, nom] { reglerBloc(nom); });
        else
            poserEtat(QStringLiteral("La boîte de « %1 » ne s'ouvre que devant son schéma, "
                                     "« %2 ».").arg(nom, ancreMasque_));
    }
    if (schema.nom != ancreMasque_) return;
    for (const BlocSchema& b : schema.blocs)
        if (b.nom == editeurMasque_->bloc()) editeurMasque_->definirBloc(b);
    emit masqueDemande(ancreMasque_, editeurMasque_->bloc());
}

// Le bloc de l'éditeur, ou un sous-système qui le contient, peut changer de
// nom : dans le schéma, dans sa boîte, dans la console, par Ctrl+Z.
void FenetreSimulink::suivreNomMasque(const SchemaSimulink& schema) {
    QVector<BlocVu> blocs;
    for (const BlocSchema& b : schema.blocs)
        blocs.push_back({b.nom, b.type,
                         QRectF(QPointF(b.gauche, b.haut), QPointF(b.droite, b.bas))});
    const QVector<BlocVu> avant = vus_.value(schema.nom);
    vus_[schema.nom] = blocs;
    if (!editeurMasque_ || avant.size() != blocs.size()) return;
    const QString entier = ancreMasque_ + QLatin1Char('/') + editeurMasque_->bloc();
    for (int k = 0; k < avant.size(); ++k) {
        const QString ancien = schema.nom + QLatin1Char('/') + avant[k].nom;
        if (entier != ancien && !entier.startsWith(ancien + QLatin1Char('/'))) continue;
        const auto porte = [&](const QString& nom) {
            return std::any_of(blocs.begin(), blocs.end(),
                               [&](const BlocVu& b) { return b.nom == nom; });
        };
        if (porte(avant[k].nom) || blocs[k].type != avant[k].type ||
            blocs[k].place != avant[k].place)
            return;
        if (entier == ancien)
            editeurMasque_->renommer(blocs[k].nom);
        else
            ancreMasque_ = schema.nom + QLatin1Char('/') + blocs[k].nom +
                           ancreMasque_.mid(ancien.size());
        return;
    }
}

// Un renommage part vers la console. Tant qu'il n'a pas eu lieu, on ne sait
// sous quel nom enregistrer.
void FenetreSimulink::demanderRenommage(const QString& bloc) {
    if (!editeurMasque_) return;
    const QString entier = ancreMasque_ + QLatin1Char('/') + editeurMasque_->bloc();
    const QString change = ancreAffichee() + QLatin1Char('/') + bloc;
    if (entier == change || entier.startsWith(change + QLatin1Char('/'))) renommageParti_ = true;
}

void FenetreSimulink::surCommandesFinies() {
    renommageParti_ = false;
    if (apercuMasque_ != ApercuMasque::AttendCommande) return;
    // Un schéma lu avant la commande est déjà arrivé : le prochain la suit.
    apercuMasque_ = ApercuMasque::AttendSchema;
    emit schemaDemande(ancreAffichee());
}

void FenetreSimulink::definirMasque(const FicheMasque& fiche) {
    if (editeurMasque_ && fiche.ancre == ancreMasque_ && fiche.bloc == editeurMasque_->bloc())
        editeurMasque_->definirFiche(fiche);
}

void FenetreSimulink::surMasqueEssaye(const FicheMasque& fiche, const QString& texte, bool refus,
                                      bool joue) {
    if (!editeurMasque_ || fiche.editeur != numeroMasque_) return;
    if (refus || fiche.but == FicheMasque::But::Essayer) {
        const QString bon =
            joue ? QStringLiteral("Les valeurs et le code s'évaluent sans erreur.")
                 : QStringLiteral("Les valeurs s'évaluent sans erreur. Le code n'a pas été "
                                  "exécuté : il peut changer le modèle, et ne tourne qu'une "
                                  "fois enregistré.");
        editeurMasque_->dire(texte.isEmpty() ? bon : texte, !texte.isEmpty());
        return;
    }
    if (renommageParti_ || fiche.ancre != ancreMasque_ || fiche.bloc != editeurMasque_->bloc()) {
        editeurMasque_->dire(QStringLiteral("Rien n'est enregistré : le bloc change de nom. "
                                            "Recommencez dans un instant."), true);
        return;
    }
    enregistrerMasque(fiche);
    QString dit = texte.isEmpty() ? QStringLiteral("Masque enregistré.")
                                  : QStringLiteral("Masque enregistré, mais : ") + texte;
    apercuMasque_ = ApercuMasque::Aucun;
    if (fiche.but == FicheMasque::But::Apercu) {
        if (ancreAffichee() == ancreMasque_)
            apercuMasque_ = ApercuMasque::AttendCommande;
        else
            dit += QStringLiteral(" Pour voir la boîte de « %1 », revenez au schéma « %2 ».")
                       .arg(fiche.bloc, ancreMasque_);
    }
    // Un masque dont le code ne tourne pas encore s'enregistre quand même :
    // il peut attendre une variable de l'espace de travail.
    editeurMasque_->dire(dit, !texte.isEmpty());
}

// La fiche qu'on vient d'essayer, et non les champs, qui ont pu changer depuis.
void FenetreSimulink::enregistrerMasque(const FicheMasque& fiche) {
    const auto cellule = [](const QStringList& textes) {
        QStringList ecrits;
        for (const QString& t : textes) ecrits << chaineMatlab(t);
        return QLatin1Char('{') + ecrits.join(QStringLiteral(", ")) + QLatin1Char('}');
    };
    QStringList parametres;
    for (const auto& p : fiche.parametres) parametres << cellule(FicheMasque::parametreDit(p));
    modifierSysteme(
        ancreMasque_,
        QStringLiteral("%1 = matlibre_sl_editeur_masque('poser', %1, %2, %3, {%4});")
            .arg(cibleDe(ancreMasque_), chaineMatlab(fiche.bloc), cellule(fiche.reglagesDits()),
                 parametres.join(QStringLiteral(", "))),
        QStringLiteral("Masque de « %1 » enregistré.").arg(fiche.bloc));
    editeurMasque_->noterEnregistre(fiche);
}

// Ctrl+E : les réglages de simulation du modèle, dans une boîte à volets.
// Ce qu'on y change part en un seul SET_PARAM.
void FenetreSimulink::ouvrirConfiguration() {
    const QString modele = modeleChoisi();
    if (modele.isEmpty()) {
        poserEtat(QStringLiteral("Choisissez d'abord un modèle."));
        return;
    }
    if (!chemin_.isEmpty()) {
        poserEtat(QStringLiteral("Les réglages de simulation sont ceux du modèle : "
                                 "remontez à sa surface pour les changer."));
        return;
    }
    if (dernier_.configuration.isEmpty()) {
        poserEtat(QStringLiteral("Le schéma n'est pas encore relevé."));
        return;
    }
    QStringList fixes = dernier_.solveursFixes;
    if (fixes.isEmpty()) fixes << QStringLiteral("ode1");
    DialogueConfiguration boite(modele, dernier_.configuration, fixes,
                                dernier_.solveursVariables, this);
    if (boite.exec() != QDialog::Accepted) return;
    const auto changements = boite.changements();
    if (changements.isEmpty()) {
        poserEtat(QStringLiteral("Rien n'a changé dans la configuration."));
        return;
    }
    QStringList couples;
    for (const auto& couple : changements)
        couples << QStringLiteral("'%1', %2").arg(couple.first, chaineMatlab(couple.second));
    envoyerModification(QStringLiteral("%1 = set_param(%1, %2);")
                            .arg(modele, couples.join(QStringLiteral(", "))),
                        QStringLiteral("Configuration de « %1 » enregistrée dans le "
                                       "modèle.").arg(modele));
}

// Un chemin peut porter une apostrophe — « /home/…/l'essai/pid.m » —, et
// dans une chaîne MATLAB elle se double. Sans cela la chaîne se
// refermerait au milieu du chemin, et la fin passerait pour du code. Un
// texte de plusieurs lignes — le nom d'un bloc écrit sur deux lignes, le
// code d'un bloc MATLAB Function — ne tient pas dans une chaîne MATLAB :
// ses lignes s'y recousent par char(10).
static QString chaineMatlab(const QString& texte) {
    QStringList lignes;
    for (QString ligne : texte.split(QLatin1Char('\n')))
        lignes << QLatin1Char('\'') +
                      ligne.replace(QLatin1Char('\''), QLatin1String("''")) + QLatin1Char('\'');
    if (lignes.size() == 1) return lignes.first();
    return QStringLiteral("strjoin({%1}, char(10))").arg(lignes.join(QStringLiteral(", ")));
}

void FenetreSimulink::enregistrerModele() {
    const QString nom = modeleChoisi();
    if (nom.isEmpty()) return;
    const QString chemin = QFileDialog::getSaveFileName(
        this, QStringLiteral("Enregistrer le modèle"), nom + QStringLiteral(".m"),
        QStringLiteral("Programmes MatLibre (*.m);;Modèles Simulink (*.slx)"));
    if (!chemin.isEmpty()) enregistrerVers(chemin);
}

// Le .m qui rebatit le modele : NEW_SYSTEM, ADD_BLOCK, ADD_LINE — ou le
// .slx de Simulink, si c'est l'extension choisie. C'est l'aller du schema ;
// LOAD_SYSTEM en est le retour.
void FenetreSimulink::enregistrerVers(const QString& chemin) {
    const QString nom = modeleChoisi();
    if (nom.isEmpty() || chemin.isEmpty()) return;
    emit commandeDemandee(
        QStringLiteral("save_system(%1, %2);").arg(nom, chaineMatlab(chemin)));
    poserEtat(chemin.endsWith(QLatin1String(".slx"), Qt::CaseInsensitive)
                  ? QStringLiteral("« %1 » écrit dans %2, au format de Simulink.")
                        .arg(nom, chemin)
                  : QStringLiteral("« %1 » écrit dans %2 — un programme qui le rebâtit.")
                        .arg(nom, chemin));
}

void FenetreSimulink::genererProgramme() {
    const QString nom = modeleChoisi();
    if (nom.isEmpty()) return;
    const QString chemin = QFileDialog::getSaveFileName(
        this, QStringLiteral("Générer le programme de simulation"),
        nom + QStringLiteral("_simule.m"), QStringLiteral("Programmes MatLibre (*.m)"));
    if (!chemin.isEmpty()) genererVers(chemin);
}

// Le .m qui *fait ce que le schema fait* : des variables, une boucle, de
// l'arithmetique. Les reglages y sont inscrits tels qu'ils valent ; le
// programme ne depend donc de rien, et rend les memes nombres que SIM.
void FenetreSimulink::genererVers(const QString& chemin) {
    const QString nom = modeleChoisi();
    if (nom.isEmpty() || chemin.isEmpty()) return;
    emit commandeDemandee(
        QStringLiteral("matlibre_sl_ecrire(%1, %2);").arg(nom, chaineMatlab(chemin)));
    poserEtat(QStringLiteral("Le programme qui simule « %1 » est écrit dans %2.")
                  .arg(nom, chemin));
}

void FenetreSimulink::ouvrirModele() {
    const QString chemin = QFileDialog::getOpenFileName(
        this, QStringLiteral("Ouvrir un modèle"), QString(),
        QStringLiteral("Modèles (*.m *.slx *.mdl);;Programmes MatLibre (*.m);;"
                       "Modèles Simulink (*.slx *.mdl)"));
    if (!chemin.isEmpty()) ouvrirDepuis(chemin);
}

// Le modele relu ne reste pas dans la fenetre : il est pose dans l'espace
// de travail, sous son propre nom, ou la console et l'explorateur de
// variables le voient comme les autres.
void FenetreSimulink::ouvrirDepuis(const QString& chemin) {
    if (chemin.isEmpty()) return;
    emit commandeDemandee(
        QStringLiteral("matlibre_sl_charger(%1);").arg(chaineMatlab(chemin)));
    poserEtat(QStringLiteral("Modèle relu depuis %1 ; il paraît à droite dès qu'il "
                             "est dans l'espace de travail.").arg(chemin));
}

void FenetreSimulink::attendreNouveauModele() {
    avantNouveau_.clear();
    for (int k = 0; k < modeles_->count(); ++k) avantNouveau_ << modeles_->item(k)->text();
    attenteNouveau_ = 3;
}

void FenetreSimulink::nouveauModele() {
    attendreNouveauModele();
    emit commandeDemandee(QStringLiteral("matlibre_sl_nouveau();"));
    poserEtat(QStringLiteral("Un modèle vide s'ouvre sur la feuille : glissez-y des "
                             "blocs de la bibliothèque."));
}
