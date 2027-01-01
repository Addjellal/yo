% Simulink — simulation de schémas-blocs.
%
% Un modèle est une structure : une liste de blocs, une liste de liens et
% ses réglages de simulation. Avant de simuler, il est compilé comme dans
% Simulink : chaque bloc est vérifié — type, paramètres, ports, dimensions
% de ses signaux, période d'échantillonnage — et chaque erreur le nomme
% par son chemin, « modele/bloc ». L'ordre de calcul suit le câblage ;
% une boucle sans bloc à état est algébrique, et résolue à chaque pas par
% la méthode de Newton.
%
% Les signaux sont des scalaires, des vecteurs ou des matrices : un Mux
% les réunit, un Demux les sépare, un gain matriciel les combine, et un
% bloc peut avoir plusieurs sorties. Les blocs échantillonnés ne calculent
% qu'aux instants de leur période et gardent leur valeur entre deux.
%
% Un modèle est une valeur, non une référence : chaque fonction en rend
% une nouvelle et laisse l'ancienne intacte.
%
% L'espace de travail est partagé, comme dans Simulink : un paramètre
% numérique écrit entre apostrophes est une expression, évaluée à la
% simulation — un gain réglé sur 'K' vaut ce que vaut K. Dans l'autre
% sens, le bloc « toworkspace » y dépose son signal et « fromworkspace »
% y lit le sien. Les fichiers .slx et .mdl de Simulink se lisent par
% load_system et s'écrivent par save_system(m, 'nom.slx') ; par défaut,
% save_system écrit un programme .m qui rebâtit le modèle.
%
% Modèle
%   new_system    - Crée un modèle vide
%   open_system   - Dessine le schéma-bloc, et ouvre le modèle
%   close_system  - Ferme un modèle, et sa figure
%   bdclose       - Ferme un modèle, ou tous
%   bdroot        - Le nom du modèle
%   bdIsLoaded    - Dit si un modèle est ouvert
%   gcb           - Le bloc courant, pendant un rappel ou un masque
%   gcbh          - Sa poignée
%   gcs           - Le nom du dernier modèle ouvert
%   getfullname   - Le chemin « modele/bloc » d'un bloc
%   save_system   - Écrit un .m qui rebâtit le modèle
%   load_system   - Relit ce .m
%   getSimulinkBlockHandle - La poignée d'un bloc, ou -1
%
% Restructurer un modèle
%   Simulink.BlockDiagram.createSubsystem   - Range des blocs dans un sous-système
%   Simulink.BlockDiagram.expandSubsystem   - Remplace un sous-système par son contenu
%   Simulink.BlockDiagram.arrangeSystem     - Range les blocs d'un système
%   Simulink.BlockDiagram.deleteContents    - Vide un modèle
%   Simulink.BlockDiagram.copyContentsToSubsystem  - Copie un modèle dans un sous-système
%   Simulink.SubSystem.deleteContents       - Vide un sous-système
%   Simulink.SubSystem.copyContentsToBlockDiagram  - Copie un sous-système dans un modèle
%
% Jeux de configuration
%   getActiveConfigSet  - Le jeu de configuration actif
%   getConfigSets       - Les noms des jeux d'un modèle
%   getConfigSet        - Un jeu, par son nom
%   attachConfigSet     - Attache un jeu à un modèle
%   attachConfigSetCopy - Attache la copie d'un jeu
%   setActiveConfigSet  - Rend un jeu actif
%   detachConfigSet     - Détache un jeu
%
% Du schéma au programme
%   Deux chemins, qu'il ne faut pas confondre. SAVE_SYSTEM écrit le
%   programme qui rebâtit le modèle, et LOAD_SYSTEM le relit : c'est
%   l'aller-retour du schéma. MATLIBRE_SL_PROGRAMME, lui, écrit le
%   programme qui fait ce que le schéma fait — des variables, une boucle,
%   de l'arithmétique, aucun appel à Simulink — et il n'y a pas de
%   retour : on ne remonte pas d'un calcul quelconque au schéma qui
%   l'aurait produit. MATLIBRE_SL_ECRIRE le dépose dans un fichier.
%
% Un schéma dans un bloc
%   Un bloc de type « subsystem » porte tout un modèle, bâti comme les
%   autres. Ses blocs INPORT sont ses entrées et ses blocs OUTPORT ses
%   sorties, dans l'ordre de leur paramètre Port ; SIM le déplie avant de
%   simuler, si bien qu'il rend exactement ce que rendrait le schéma écrit
%   à plat. Le relevé porte ses blocs sous le nom « sousSysteme/bloc », et
%   le sous-système lui-même porte la valeur de sa première sortie. Ils
%   s'emboîtent.
%
% Les signaux de taille variable
%   Un Switch dont AllowDiffInputSizes vaut 'on', un Selector à indices de
%   début et de fin lus sur un port, un MATLAB Function qui nomme sa sortie
%   dans VariableSizeOutputs rendent un signal dont la taille change d'un
%   pas à l'autre. Les blocs qui savent le lire suivent sa taille du
%   moment ; les autres le refusent. Un retard ne le reçoit que dans un
%   sous-système conditionnel qui n'en relit la taille qu'en reprenant
%   (PropagateVarSize). SIM le relève en structure — values à la taille
%   maximale, complétées par des NaN, et valueDimensions — ou en Dataset,
%   une timetable dont chaque instant est une cellule.
%
% Le solveur et les réglages
%   Les réglages sont ceux de la boîte « Paramètres de configuration » de
%   Simulink : StartTime, StopTime, Solver, FixedStep, et les diagnostics
%   AlgebraicLoopMsg, UnconnectedInputMsg, UnconnectedOutputMsg.
%   SET_PARAM(MODELE,'Solver','ode4') les pose et GET_PARAM les relit,
%   avec leur valeur par défaut. L'intégration se fait à pas fixe : ode1
%   (Euler, celui par défaut), ode2 (Heun), ode3 (Bogacki-Shampine), ode4
%   (Runge-Kutta), ode5 (Dormand-Prince) et ode8 (Prince-Dormand) gagnent
%   en ordre ; ode1be et ode14x, implicites, tiennent les systèmes
%   raides ; FixedStepDiscrete sert aux modèles sans état continu. Ou à
%   pas variable, avec la détection des passages par zéro : ode45, ode23
%   et ode113, et pour les systèmes raides ode15s, ode23s, ode23t et
%   ode23tb. Les états
%   discrets n'avancent qu'aux pas majeurs, si bien que tous les solveurs
%   acceptent tous les blocs.
%
% Blocs et liens
%   add_block     - Ajoute un bloc, avec ses paramètres
%   delete_block  - Retire un bloc, et les liens qui y touchent
%   replace_block - Change le type de tous les blocs d'un type
%   add_line      - Relie une sortie à une entrée
%   delete_line   - Supprime un lien
%   find_system   - Les blocs, éventuellement filtrés
%
% Réglages
%   get_param     - Lit un paramètre de bloc, ou du modèle
%   set_param     - Change les paramètres d'un bloc, ou du modèle
%   add_param     - Pose un réglage sur le modèle
%   delete_param  - Retire un réglage du modèle
%
% Simulation
%   sim           - Simule le modèle ; rend temps, signaux, états, sorties
%   parsim        - Fait une série de simulations décrites par des
%                   Simulink.SimulationInput, l'une après l'autre
%   simset        - Rassemble les options d'une simulation
%   simget        - Lit une option
%   simplot       - Trace les signaux relevés
%
% Objets de Simulink
%   Simulink.Parameter        - Une valeur de paramètre, son type et ses
%                               bornes, lue par les blocs comme une variable
%   Simulink.Signal           - Un signal nommé : il définit la mémoire
%                               partagée globale de son nom
%   Simulink.SimulationInput  - Variables, paramètres de blocs et réglages
%                               le temps d'une simulation ; SIM et PARSIM
%                               le simulent
%   Simulink.Variant          - Une condition nommée, qui active une
%                               variante
%   Simulink.ModelWorkspace   - L'espace de travail d'un modèle, que rend
%                               GET_PARAM(M,'ModelWorkspace') : ses
%                               variables passent avant celles de base
%   Simulink.Bus, Simulink.BusElement - Les types de bus
%   Simulink.SimulationData.Dataset   - Le journal des sorties, en
%                               SaveFormat 'Dataset', et celui des signaux,
%                               logsout
%
% Variantes
%   Un sous-système dont Variant vaut 'on' porte ses variantes — des
%   sous-systèmes, chacun avec sa condition VariantControl — et seule
%   l'active calcule ; Variant Source et Variant Sink font de même pour un
%   signal.
%
% Signaux et journal
%   GET_PARAM(M,BLOC,'PortHandles') rend les poignées des ports d'un bloc ;
%   SET_PARAM(M,H,'Name','vitesse','DataLogging','on') nomme le signal qui
%   part du port H et le journalise : SIM le range dans logsout.
%
% Inspecteur de données
%   Chaque simulation range ses signaux journalisés et ses sorties dans un
%   passage (« run ») du Simulation Data Inspector.
%   Simulink.sdi.view, close       - Ouvre ou ferme la fenêtre du bureau
%   Simulink.sdi.createRun, addToRun, Run.create - Importe des variables ou
%                               un fichier .mat
%   Simulink.sdi.getRunCount, getRunIDByIndex, getAllRunIDs,
%   getCurrentSimulationRun   - Trouve un passage
%   Simulink.sdi.getRun, getSignal - Un passage (Simulink.sdi.Run), un
%                               signal (Simulink.sdi.Signal)
%   Simulink.sdi.copyRun, exportRun, deleteRun, deleteSignal, clear
%   Simulink.sdi.compareRuns, compareSignals, getCurrentComparison -
%                               Compare, sous des tolérances ; le résultat
%                               est un DiffRunResult ou un DiffSignalResult
%   Simulink.sdi.setSubPlotLayout, clearSubPlot, clearAllSubPlots,
%   setNumCursors, setCursorPositions, getCursorPositions - Les tracés et
%                               les curseurs de la fenêtre
%   Simulink.sdi.setRunNamingRule, setAutoArchiveMode, setArchiveRunLimit,
%   clearPreferences          - Les réglages, et leurs fonctions get et reset
%   Simulink.sdi.markSignalForStreaming - Journalise un signal
%
% Linéarisation
%   linmod        - Linéarise autour d'un point de fonctionnement
%   dlinmod       - Linéarise et échantillonne
%   trim          - Cherche un point d'équilibre
%   linio         - Un point d'analyse : entrée, sortie, coupure
%   linearize     - Linéarise entre des points d'analyse, autour d'un point
%   linearizeOptions - Réglages de LINEARIZE
%
% Points de fonctionnement
%   operpoint      - Le point de départ d'un modèle : états et entrées
%   operspec       - Ce qu'on sait d'un point à trouver
%   findop         - Le trouve, ou relève l'état à des instants simulés
%   findopOptions  - Réglages de FINDOP
%   addoutputspec  - Ajoute une sortie de bloc à une spécification
%   initopspec     - Part des valeurs d'un point
%   getxu          - Les vecteurs d'état et d'entrée d'un point
%   setxu          - Pose ces vecteurs
%   getstatestruct - Les états, dans la forme que SIM reprend
%   getinputstruct - Les entrées, dans la forme que SIM reprend
