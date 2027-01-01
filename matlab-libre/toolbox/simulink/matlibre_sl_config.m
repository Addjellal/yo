function varargout = matlibre_sl_config(action, varargin)
%MATLIBRE_SL_CONFIG Les réglages d'un modèle : solveur, instants, diagnostics.
%   C = MATLIBRE_SL_CONFIG('lire',MODELE) rend la configuration complète
%   du modèle : chaque réglage qu'il porte, et la valeur par défaut de
%   ceux qu'il ne porte pas. C'est ce que SIM applique, et ce que la boîte
%   « Paramètres de configuration » de l'éditeur montre.
%
%   NOM = MATLIBRE_SL_CONFIG('nom',NOM) rend l'écriture canonique d'un
%   réglage — la casse est indifférente, comme dans Simulink — ou '' s'il
%   n'existe pas.
%
%   V = MATLIBRE_SL_CONFIG('valider',NOM,V) vérifie une valeur avant
%   qu'on la pose, et la rend sous sa forme canonique : un nom de solveur
%   inconnu est refusé en le nommant plutôt que rangé pour rien.
%
%   S = MATLIBRE_SL_CONFIG('solveurs') rend la liste des solveurs
%   disponibles, en deux champs : fixe et variable.
%
%   T = MATLIBRE_SL_CONFIG('type',SOLVEUR) rend le type d'un solveur,
%   'Fixed-step' ou 'Variable-step' ; MATLIBRE_SL_CONFIG('automatique',T)
%   le solveur automatique d'un type.
%
%   Les réglages reconnus, avec leur valeur par défaut :
%     StartTime            0          l'instant initial
%     StopTime             10         l'instant final
%     SolverType           'Variable-step'  ou 'Fixed-step'
%     Solver               'VariableStepAuto'  le solveur, comme dans un
%                                     modèle neuf de Simulink. À pas fixe : ode1 à
%                                     ode5, ode8, ode14x et ode1be
%                                     (raides), odeN (la formule que
%                                     choisit ODENIntegrationMethod),
%                                     FixedStepDiscrete sans état
%                                     continu, FixedStepAuto (ode3, ou
%                                     le discret s'il n'y a pas d'état
%                                     continu). À pas variable : ode45,
%                                     ode23, ode113, ode15s, ode23s,
%                                     ode23t et ode23tb (raides), daessc
%                                     (les BDF, d'ordre 1 à MaxOrder),
%                                     VariableStepDiscrete, et
%                                     VariableStepAuto (ode45, ou le
%                                     discret).
%     FixedStep            0.01       le pas, en pas fixe ; 'auto' : le pas
%                                     fondamental — le plus grand commun
%                                     diviseur des périodes
%                                     d'échantillonnage et de leurs
%                                     décalages —, ou sans période la
%                                     durée en cinquante pas (0,2 s sans
%                                     fin), au plus le tiers de la
%                                     période du sinus le plus rapide
%     MaxStep, MinStep, InitialStep   'auto'  bornes du pas variable
%     RelTol               1e-3       tolérance relative du pas variable
%     AbsTol               'auto'     tolérance absolue du pas variable
%     MaxOrder             5          l'ordre maximal d'ode15s et de
%                                     daessc, de 1 à 5
%     ODENIntegrationMethod 'ode3'    la formule d'odeN : ode1, ode2,
%                                     ode3, ode4, ode5 ou ode8
%     ExtrapolationOrder   4          l'ordre d'extrapolation d'ode14x,
%                                     de 1 à 4
%     NumberNewtonIterations  1       les itérations de Newton d'ode14x
%                                     et d'ode1be à chaque pas
%     ZeroCrossControl     'UseLocalSettings'  détection des passages par zéro
%     ZeroCrossAlgorithm   'Nonadaptive'  'Adaptive' : un bloc qui bascule
%                                     sans cesse n'est plus localisé,
%                                     jusqu'au pas qui ne bascule pas
%     ZcThreshold          'auto'     la bande autour de zéro où
%                                     l'algorithme adaptatif ignore une
%                                     traversée
%     ConsecutiveZCsStepRelTol '10*128*eps'  la tolérance en temps : deux
%                                     passages par zéro plus proches que
%                                     elle fois l'instant se suivent, et
%                                     comptent pour MaxConsecutiveZCs ;
%                                     sous la résolution de localisation
%                                     de MatLibre, 1e-7 fois l'instant,
%                                     elle n'y change rien
%     AutoScaleAbsTol      'on'       avec AbsTol 'auto' : la tolérance
%                                     absolue de chaque état suit le plus
%                                     grand module qu'il a pris, fois
%                                     RelTol ; 'off' : elle reste à RelTol
%                                     fois 1e-3
%     ShapePreserveControl 'DisableAll'  'EnableAll' est accepté et
%                                     rangé ; le pas de MatLibre ne suit
%                                     que l'erreur estimée
%     SolverJacobianMethodControl 'auto'  ou SparsePerturbation,
%                                     FullPerturbation, SparseAnalytical,
%                                     FullAnalytical : les solveurs
%                                     implicites de MatLibre calculent le
%                                     jacobien par perturbation, en
%                                     entier — ce que Simulink fait aussi
%                                     d'un bloc sans jacobien analytique
%     SolverResetMethod    'Fast'     ou 'Robust' : le jacobien se
%                                     recalcule à chaque pas, remises du
%                                     solveur comprises, comme en Robust
%     SampleTimeConstraint 'Unconstrained'  à pas fixe — 'STIndependent' :
%                                     le modèle doit pouvoir hériter ses
%                                     périodes de qui le référence, aucun
%                                     bloc ne fixe la sienne et le pas
%                                     reste 'auto' ; 'Specified' : ses
%                                     périodes sont celles de
%                                     SampleTimeProperty, et le pas
%                                     'auto' leur plus grand commun
%                                     diviseur
%     SampleTimeProperty   []         les périodes imposées : une
%                                     structure par période, champs
%                                     SamplePeriod, Offset et Priority,
%                                     de la plus rapide à la plus lente
%     PositivePriorityOrder 'off', ConcurrentTasks 'off'  réglages de la
%                                     génération de code, acceptés et
%                                     rangés : la simulation n'en dépend
%                                     pas
%     ParameterArgumentNames ''       les arguments du modèle, quand un
%                                     bloc Model le référence : des
%                                     variables de son espace de travail,
%                                     séparées par des virgules, auxquelles
%                                     chaque bloc Model peut donner sa
%                                     valeur (ParameterArgumentValues,
%                                     InstanceParameters)
%     LoggingToFile        'off'      'on' : les données journalisées en
%     LoggingFileName      'out.mat'  Dataset — logsout, yout, xout — vont
%                                     aussi dans ce fichier MAT
%     SignalLoggingSaveFormat 'Dataset'  la forme du journal des signaux
%     InspectSignalLogs    'off'      'on' : l'inspecteur de données reçoit
%                                     aussi, d'une simulation lancée dans
%                                     l'éditeur, les sorties d'un format
%                                     autre que Dataset
%     DataDictionary       ''         le dictionnaire de données du
%                                     modèle, un fichier .sldd : ses
%                                     blocs lisent les variables de sa
%                                     section 'Design Data' après celles
%                                     de l'espace du modèle (voir
%                                     SIMULINK.DATA.DICTIONARY.OPEN)
%     EnableAccessToBaseWorkspace 'on'  'off' : quand le modèle a un
%                                     dictionnaire, ses blocs ne lisent
%                                     plus l'espace de travail de base
%     Description          ''         un texte qui décrit le modèle
%     FastRestart          'off'      'on' est accepté : chaque simulation
%                                     recompile le modèle, et donne ce
%                                     qu'elle donnerait sans
%     EnablePacing 'off', PacingRate 1  le rythme de la simulation dans
%                                     l'éditeur, accepté et rangé
%     ArrayBoundsChecking  'none'     accepté : un indice hors d'un
%                                     tableau, dans une MATLAB Function,
%                                     arrête toujours la simulation
%     StrictBusMsg, DefaultParameterBehavior, InlineParams,
%     SystemTargetFile, TargetLang, GenerateReport, Lock,
%     SampleTimeColors, ShowPortDataTypes, RecordCoverage  réglages de la
%                                     génération de code, de l'affichage
%                                     et de la couverture : acceptés et
%                                     rangés, la simulation n'en dépend
%                                     pas
%     SimulationStatus, SimulationTime, BlockDiagramType  se lisent sans
%                                     se régler : 'stopped' et 0 hors
%                                     simulation ; 'model', 'library' ou
%                                     'subsystem'
%     EnableMultiTasking   'off'      'on', à pas fixe : chaque cadence est
%                                     une tâche, et un bloc discret ne lit
%                                     un bloc d'une autre cadence qu'à
%                                     travers un Rate Transition — ou un
%                                     Zero-Order Hold, du rapide au lent
%     AutoInsertRateTranBlk 'off'     'on' : les Rate Transition qui
%                                     manquent se posent d'eux-mêmes
%     MultiTaskRateTransMsg 'error'   une transition illégale en
%                                     multitâche : warning ou error
%     SingleTaskRateTransMsg 'none'   une transition sans Rate Transition
%                                     en monotâche : none, warning, error
%     ReadBeforeWriteMsg, WriteAfterReadMsg, WriteAfterWriteMsg
%                          'UseLocalSettings'  les accès d'un pas aux
%                                     mémoires partagées : lecture avant
%                                     toute écriture, écriture après une
%                                     lecture, seconde écriture — le
%                                     réglage de chaque Data Store Memory
%                                     ('none', 'none', 'warning' par
%                                     défaut), ou 'DisableAll',
%                                     'EnableAllAsWarning',
%                                     'EnableAllAsError' pour toutes
%     CheckMatrixSingularityMsg 'none'  un Product en multiplication
%                                     matricielle qui inverse une matrice
%                                     singulière : none, warning, error
%     InheritedTsInSrcMsg  'warning'  un bloc source à période -1 — un
%                                     compteur, un Repeating Sequence
%                                     Stair par défaut —, qui l'hérite en
%                                     arrière de ce qu'il alimente : none,
%                                     warning, error
%     SigSpecEnsureSampleTimeMsg 'warning'  un Signal Specification qui
%                                     annonce une autre période que celle
%                                     de son entrée : none, warning, error
%     BusObjectLabelMismatch 'warning'  un signal nommé qui entre dans un
%                                     Bus Creator typé sous un autre nom
%                                     que son élément : none, warning,
%                                     error
%     ParameterDowncastMsg 'error'    un paramètre qui porte un type,
%                                     int32(5), rangé dans un type plus
%                                     étroit
%     ParameterOverflowMsg 'error'    la valeur d'un paramètre hors des
%                                     bornes de son type entier ou à
%                                     virgule fixe, saturée sinon
%     ParameterUnderflowMsg 'none'    une valeur non nulle que son type
%                                     rend nulle
%     ParameterPrecisionLossMsg 'warning'  une valeur que son type
%                                     arrondit ; ces quatre-là valent
%                                     none, warning ou error, et portent
%                                     sur la valeur d'un Constant et le
%                                     gain d'un Gain (ParamDataTypeStr)
%     AlgebraicLoopMsg     'warning'  boucle algébrique : none, warning, error
%     UnconnectedInputMsg  'warning'  entrée non reliée : none, warning, error
%     UnconnectedOutputMsg 'none'     sortie non reliée : none, warning, error
%     MinStepSizeMsg       'warning'  à pas variable, plus de
%     MaxConsecutiveMinStep 1         MaxConsecutiveMinStep pas de suite
%                                     au pas minimal MinStep sans tenir
%                                     la tolérance : warning, ou error
%     MaxConsecutiveZCs    1000       plus de MaxConsecutiveZCs passages
%     MaxConsecutiveZCsMsg 'error'    par zéro de suite, sans que le
%                                     temps avance : none ou warning
%                                     continuent en franchissant le
%                                     seuil suivant sans le localiser
%     SignalInfNanChecking 'none'     une sortie de bloc qui vaut Inf ou
%                                     NaN à un pas majeur
%     SignalRangeChecking  'none'     un signal hors de la plage [OutMin,
%                                     OutMax] de son bloc
%     DataTypeOverride     'UseLocalSettings'  'Double', 'Single' ou
%                                     'ScaledDouble' : les types
%                                     numériques des signaux et des
%                                     paramètres se remplacent par le
%                                     double ou le single — pour voir un
%                                     modèle à virgule fixe sans ses
%                                     débordements —, les booléens et les
%                                     énumérations jamais ; 'Off' comme
%                                     'UseLocalSettings' n'en remplace
%                                     aucun
%     DataTypeOverrideAppliesTo 'AllNumericTypes'  ou 'Floating-point',
%                                     ou 'Fixed-point' (les entiers et
%                                     les virgules fixes)
%     IntegerOverflowMsg   'warning'  un entier ou une virgule fixe qui
%                                     déborde de son type et s'y replie
%     IntegerSaturationMsg 'warning'  ... et s'y sature
%                                     (SaturateOnIntegerOverflow) ; ces
%                                     trois-là valent none, warning ou
%                                     error, l'avertissement une fois par
%                                     bloc et par simulation
%     LoadExternalInput    'off'      'on' : les entrées du modèle lisent
%                                     ExternalInput
%     InitFcn, StartFcn, StopFcn, PreLoadFcn, PostLoadFcn, PreSaveFcn,
%     PostSaveFcn, CloseFcn   ''      les rappels du modèle : du code
%                                     évalué dans l'espace de travail de
%                                     base (voir MATLIBRE_SL_RAPPEL)
%     SaveFormat           'Array'    la forme de yout : Array (une
%                                     matrice), Structure,
%                                     StructureWithTime, ou Dataset (un
%                                     Simulink.SimulationData.Dataset de
%                                     timeseries)
%     SimulationMode       'normal'   accelerator et les autres modes
%                                     sont acceptés, et simulent comme
%                                     normal
%     ReturnWorkspaceOutputs 'on', ReturnWorkspaceOutputsName 'out' : SIM
%                                     appelé sans sortie dépose son
%                                     résultat dans cette variable ; sinon
%                                     dans tout et yout
%     ExternalInput        '[t, u]'   le temps puis une colonne par
%                                     élément des entrées, ou des
%                                     variables séparées par des virgules,
%                                     une par entrée
%     LoadInitialState     'off'      'on' : la simulation part de
%     InitialState         'xInitial' cet état — les états continus,
%                                     dans l'ordre des colonnes de xout,
%                                     ou un état de fonctionnement
%                                     (Simulink.op.ModelOperatingPoint),
%                                     d'où elle reprend, ou une
%                                     structure de GETSTATESTRUCT
%     SaveFinalState       'off'      'on' : le résultat porte l'état
%     FinalStateName       'xFinal'   final dans ce champ
%     SaveOperatingPoint   'off'      'on' : cet état final est l'état de
%                                     fonctionnement complet
%     SignalLogging        'on'       les signaux dont le port a
%     SignalLoggingName    'logsout'  DataLogging à 'on' vont dans ce
%                                     champ du résultat, un Dataset
%     DSMLogging           'on'       les écritures des mémoires
%     DSMLoggingName       'dsmout'   partagées dont DataLogging est à
%                                     'on' vont dans ce champ, un Dataset
%                                     de Simulink.SimulationData.
%                                     DataStoreMemory
%     SaveTime             'on'       les instants relevés, dans le champ
%     TimeSaveName         'tout'     TimeSaveName du résultat
%     SaveState            'off'      'on' : les états continus, une
%     StateSaveName        'xout'     colonne par état, dans StateSaveName
%     SaveOutput           'on'       les sorties OUTPORT, dans
%     OutputSaveName       'yout'     OutputSaveName
%     Decimation           1          n'en garder qu'un instant sur
%                                     Decimation
%     LimitDataPoints      'off'      'on' : n'en garder que les
%     MaxDataPoints        1000       MaxDataPoints derniers
%     OutputOption         'RefineOutputTimes'  à pas variable, les
%                                     instants relevés : les pas du
%                                     solveur, et Refine - 1 points
%                                     entre deux, calculés sur l'état
%                                     interpolé (RefineOutputTimes) ; les
%                                     pas et les instants OutputTimes,
%                                     que le solveur atteint
%                                     (AdditionalOutputTimes) ; le début,
%                                     la fin et les instants OutputTimes
%                                     seuls (SpecifiedOutputTimes). Un
%                                     solveur à pas fixe relève chacun de
%                                     ses pas.
%     Refine               1          le facteur d'affinage
%     OutputTimes          '[]'       les instants demandés : un vecteur,
%                                     ou l'expression qui le donne
%
%   Le solveur et son type vont ensemble, comme dans Simulink : poser
%   Solver sur ode45 fait le type Variable-step ; poser SolverType sur
%   Variable-step quand le solveur est à pas fixe le remplace par
%   VariableStepAuto, et inversement par FixedStepAuto.
%
%   Un modèle part, comme dans Simulink, du pas variable automatique ;
%   un programme qui veut le pas fixe d'Euler le demande
%   (set_param(m, 'Solver', 'ode1')).
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      c = matlibre_sl_config('lire', new_system('m'));
%      c.Solver                                   % 'VariableStepAuto'
%      matlibre_sl_config('nom', 'reltol')        % 'RelTol'
%
%   Voir aussi SET_PARAM, GET_PARAM, SIM, SIMSET.
    switch lower(char(action))
        case 'lire'
            varargout{1} = lire(varargin{1});
        case 'nom'
            varargout{1} = nomCanonique(varargin{1});
        case 'valider'
            varargout{1} = valider(varargin{1}, varargin{2});
        case 'solveurs'
            varargout{1} = solveurs();
        case 'defauts'
            varargout{1} = defauts();
        case 'type'
            varargout{1} = typeDe(varargin{1}, 'Fixed-step');
        case 'automatique'
            varargout{1} = automatique(varargin{1});
        otherwise
            error('Simulink:Config:Action', 'Action inconnue : %s.', char(action));
    end
end

function d = defauts()
    % Le solveur d'un modèle neuf de Simulink : l'automatique à pas
    % variable (ode45, ou le discret sans état continu). Tous les chemins
    % — un modèle créé par nom ou par valeur, un fichier qui n'en dit
    % rien — en partent.
    d = struct('StartTime', 0, 'StopTime', 10, 'SolverType', 'Variable-step', ...
               'Solver', 'VariableStepAuto', 'FixedStep', 0.01, 'MaxStep', 'auto', ...
               'MinStep', 'auto', 'InitialStep', 'auto', 'RelTol', 1e-3, ...
               'AbsTol', 'auto', 'MaxOrder', 5, 'ExtrapolationOrder', 4, ...
               'NumberNewtonIterations', 1, 'ODENIntegrationMethod', 'ode3', ...
               'ZeroCrossControl', 'UseLocalSettings', ...
               'AlgebraicLoopMsg', 'warning', 'UnconnectedInputMsg', 'warning', ...
               'UnconnectedOutputMsg', 'none', 'LoadExternalInput', 'off', ...
               'ExternalInput', '[t, u]', 'PreLoadFcn', '', 'PostLoadFcn', '', ...
               'InitFcn', '', 'StartFcn', '', 'StopFcn', '', 'PreSaveFcn', '', ...
               'PostSaveFcn', '', 'CloseFcn', '', 'SimulationMode', 'normal', ...
               'ReturnWorkspaceOutputs', 'on', 'ReturnWorkspaceOutputsName', 'out', ...
               'SaveFormat', 'Array', 'LoadInitialState', 'off', ...
               'InitialState', 'xInitial', 'SaveFinalState', 'off', ...
               'SaveOperatingPoint', 'off', ...
               'FinalStateName', 'xFinal', 'SignalLogging', 'on', ...
               'SignalLoggingName', 'logsout', 'DSMLogging', 'on', 'DSMLoggingName', 'dsmout', ...
               'SaveTime', 'on', 'TimeSaveName', 'tout', ...
               'SaveState', 'off', 'StateSaveName', 'xout', 'SaveOutput', 'on', ...
               'OutputSaveName', 'yout', 'Decimation', 1, 'LimitDataPoints', 'off', ...
               'MaxDataPoints', 1000, 'OutputOption', 'RefineOutputTimes', 'Refine', 1, ...
               'OutputTimes', '[]', 'MinStepSizeMsg', 'warning', ...
               'MaxConsecutiveMinStep', 1, 'MaxConsecutiveZCs', 1000, ...
               'MaxConsecutiveZCsMsg', 'error', 'SignalInfNanChecking', 'none', ...
               'IntegerOverflowMsg', 'warning', 'IntegerSaturationMsg', 'warning', ...
               'SignalRangeChecking', 'none', 'DataTypeOverride', 'UseLocalSettings', ...
               'DataTypeOverrideAppliesTo', 'AllNumericTypes', ...
               'ZeroCrossAlgorithm', 'Nonadaptive', 'ZcThreshold', 'auto', ...
               'EnableMultiTasking', 'off', 'AutoInsertRateTranBlk', 'off', ...
               'MultiTaskRateTransMsg', 'error', 'SingleTaskRateTransMsg', 'none', ...
               'InheritedTsInSrcMsg', 'warning', 'CheckMatrixSingularityMsg', 'none', ...
               'SigSpecEnsureSampleTimeMsg', 'warning', ...
               'ReadBeforeWriteMsg', 'UseLocalSettings', ...
               'WriteAfterReadMsg', 'UseLocalSettings', 'WriteAfterWriteMsg', 'UseLocalSettings', ...
               'BusObjectLabelMismatch', 'warning', 'ParameterDowncastMsg', 'error', ...
               'ParameterOverflowMsg', 'error', 'ParameterUnderflowMsg', 'none', ...
               'ParameterPrecisionLossMsg', 'warning', ...
               'ConsecutiveZCsStepRelTol', '10*128*eps', 'AutoScaleAbsTol', 'on', ...
               'ShapePreserveControl', 'DisableAll', 'SolverJacobianMethodControl', 'auto', ...
               'SolverResetMethod', 'Fast', 'SampleTimeConstraint', 'Unconstrained', ...
               'SampleTimeProperty', [], 'PositivePriorityOrder', 'off', ...
               'ConcurrentTasks', 'off', 'ParameterArgumentNames', '', ...
               'LoggingToFile', 'off', 'LoggingFileName', 'out.mat', ...
               'SignalLoggingSaveFormat', 'Dataset', 'Description', '', 'FastRestart', 'off', ...
               'EnablePacing', 'off', 'PacingRate', 1, 'ArrayBoundsChecking', 'none', ...
               'StrictBusMsg', 'ErrorLevel1', 'DefaultParameterBehavior', 'Tunable', ...
               'InlineParams', 'off', 'SystemTargetFile', 'grt.tlc', 'TargetLang', 'C', ...
               'GenerateReport', 'off', 'Lock', 'off', 'SampleTimeColors', 'off', ...
               'ShowPortDataTypes', 'off', 'RecordCoverage', 'off', 'InspectSignalLogs', ...
               'off', 'DataDictionary', '', 'EnableAccessToBaseWorkspace', 'on');
end

% Les solveurs de Simulink, tous. odeN, à pas fixe, applique sans
% l'adapter la formule que choisit ODENIntegrationMethod ; daessc, à pas
% variable, intègre par les BDF — ce que deviennent les NDF d'ode15s sans
% leur correction — un système dont les équations sont toutes
% différentielles, ce qu'est tout modèle de blocs.
function s = solveurs()
    s = struct('fixe', {{'ode1', 'ode2', 'ode3', 'ode4', 'ode5', 'ode8', 'ode14x', ...
                         'ode1be', 'odeN', 'FixedStepDiscrete', 'FixedStepAuto'}}, ...
               'variable', {{'ode45', 'ode23', 'ode113', 'ode15s', 'ode23s', 'ode23t', ...
                             'ode23tb', 'daessc', 'VariableStepDiscrete', ...
                             'VariableStepAuto'}});
end

function c = lire(modele)
    c = defauts();
    if ~isfield(modele, 'parametres') || isempty(modele.parametres)
        return
    end
    champs = fieldnames(modele.parametres);
    for k = 1:numel(champs)
        nom = nomCanonique(champs{k});
        if isempty(nom)
            continue   % un réglage propre au modèle, posé par ADD_PARAM
        end
        c.(nom) = modele.parametres.(champs{k});
    end
    % Le type suit le solveur quand on a donné le solveur : « ode45 » est à
    % pas variable sans qu'on ait à le redire. Un type donné seul choisit
    % le solveur automatique de ce type.
    if isfield(modele.parametres, 'Solver')
        c.SolverType = typeDe(c.Solver, c.SolverType);
    elseif ~strcmp(typeDe(c.Solver, c.SolverType), c.SolverType)
        c.Solver = automatique(c.SolverType);
    end
end

% Le solveur que Simulink choisit quand on ne donne que le type.
function s = automatique(type)
    if strcmpi(type, 'Variable-step')
        s = 'VariableStepAuto';
    else
        s = 'FixedStepAuto';
    end
end

function nom = nomCanonique(demande)
    nom = '';
    noms = fieldnames(defauts());
    for k = 1:numel(noms)
        if strcmpi(noms{k}, char(demande))
            nom = noms{k};
            return
        end
    end
end

function t = typeDe(solveur, parDefaut)
    t = parDefaut;
    liste = solveurs();
    if any(strcmpi(solveur, liste.variable))
        t = 'Variable-step';
    elseif any(strcmpi(solveur, liste.fixe))
        t = 'Fixed-step';
    end
end

function v = valider(nom, v)
    nom = nomCanonique(nom);
    switch nom
        case 'Solver'
            liste = solveurs();
            connus = [liste.fixe, liste.variable];
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            trouve = [];
            if ischar(v) && size(v, 1) <= 1
                trouve = find(strcmpi(v, connus), 1);
            end
            if isempty(trouve)
                error('Simulink:Commands:SolveurInconnu', ...
                      ['Unknown solver (Solver) %s. Available solvers are: ' ...
                       '%s.'], decrire(v), strjoin(connus, ', '));
            end
            v = connus{trouve};
        case 'SolverType'
            v = choix(nom, v, {'Fixed-step', 'Variable-step'});
        case {'LoadExternalInput', 'ReturnWorkspaceOutputs', 'LoadInitialState', ...
              'SaveFinalState', 'SignalLogging', 'SaveTime', 'SaveState', 'SaveOutput', ...
              'LimitDataPoints', 'SaveOperatingPoint', 'DSMLogging'}
            v = choix(nom, v, {'off', 'on'});
        case 'SimulationMode'
            v = choix(nom, v, {'normal', 'accelerator', 'rapid-accelerator', ...
                               'software-in-the-loop (sil)', ...
                               'processor-in-the-loop (pil)', 'external'});
        case {'ReturnWorkspaceOutputsName', 'FinalStateName', 'SignalLoggingName', ...
              'TimeSaveName', 'StateSaveName', 'OutputSaveName', 'DSMLoggingName'}
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            if ~ischar(v) || ~isvarname(v)
                error('Simulink:Config:InvalidValue', ...
                      '%s must be a variable name, not %s.', nom, decrire(v));
            end
        case 'InitialState'
            if isstring(v)
                v = char(v);
            end
            if ~(ischar(v) || ((isnumeric(v) || islogical(v)) && (isvector(v) || isempty(v))) || ...
                 isa(v, 'Simulink.op.ModelOperatingPoint') || ...
                 (isstruct(v) && isfield(v, 'signals')))
                error('Simulink:Config:InvalidValue', ...
                      ['InitialState must be a vector (the continuous states, in ' ...
                       'the order of xout), an operating point ' ...
                       '(Simulink.op.ModelOperatingPoint), a structure from GETSTATESTRUCT, ' ...
                       'or the expression that gives it.']);
            end
        case {'PreLoadFcn', 'PostLoadFcn', 'InitFcn', 'StartFcn', 'StopFcn', ...
              'PreSaveFcn', 'PostSaveFcn', 'CloseFcn'}
            if iscellstr(v)
                v = strjoin(v, char(10));
            end
            if isstring(v)
                v = char(v);
            end
            if ~ischar(v)
                error('Simulink:Config:InvalidValue', ...
                      'Callback %s must be MATLAB code, as text.', nom);
            end
        case 'ExternalInput'
            if ~(ischar(v) || isstring(v) || isnumeric(v) || isstruct(v))
                error('Simulink:Config:InvalidValue', ...
                      ['ExternalInput must be an expression: ''[t, u]'', or ' ...
                       'variable names separated by commas.']);
            end
            if isstring(v)
                v = char(v);
            end
        case {'AlgebraicLoopMsg', 'UnconnectedInputMsg', 'UnconnectedOutputMsg', ...
              'MaxConsecutiveZCsMsg', 'SignalInfNanChecking', 'IntegerOverflowMsg', ...
              'IntegerSaturationMsg', 'SignalRangeChecking', 'BusObjectLabelMismatch', ...
              'ParameterDowncastMsg', 'ParameterOverflowMsg', 'ParameterUnderflowMsg', ...
              'ParameterPrecisionLossMsg', 'InheritedTsInSrcMsg', ...
              'CheckMatrixSingularityMsg', 'SigSpecEnsureSampleTimeMsg'}
            v = choix(nom, v, {'none', 'warning', 'error'});
        case 'MinStepSizeMsg'
            v = choix(nom, v, {'warning', 'error'});
        case {'ReadBeforeWriteMsg', 'WriteAfterReadMsg', 'WriteAfterWriteMsg'}
            v = choix(nom, v, {'UseLocalSettings', 'DisableAll', 'EnableAllAsWarning', ...
                               'EnableAllAsError'});
        case 'DataTypeOverride'
            v = choix(nom, v, {'UseLocalSettings', 'ScaledDouble', 'Double', 'Single', 'Off'});
        case 'DataTypeOverrideAppliesTo'
            v = choix(nom, v, {'AllNumericTypes', 'Floating-point', 'Fixed-point'});
        case 'ZeroCrossControl'
            v = choix(nom, v, {'UseLocalSettings', 'EnableAll', 'DisableAll'});
        case 'ZeroCrossAlgorithm'
            v = choix(nom, v, {'Nonadaptive', 'Adaptive'});
        case {'EnableMultiTasking', 'AutoInsertRateTranBlk'}
            v = choix(nom, v, {'off', 'on'});
        case 'MultiTaskRateTransMsg'
            v = choix(nom, v, {'warning', 'error'});
        case 'SingleTaskRateTransMsg'
            v = choix(nom, v, {'none', 'warning', 'error'});
        case 'ZcThreshold'
            v = nombre(nom, v, true);
        case {'StartTime', 'StopTime', 'FixedStep', 'RelTol'}
            v = nombre(nom, v, false);
        case {'MaxStep', 'MinStep', 'InitialStep', 'AbsTol'}
            v = nombre(nom, v, true);
        case 'MaxOrder'
            v = entier(nom, v, 1, 5);
        case 'ExtrapolationOrder'
            v = entier(nom, v, 1, 4);
        case 'ODENIntegrationMethod'
            v = choix(nom, v, {'ode1', 'ode2', 'ode3', 'ode4', 'ode5', 'ode8'});
        case 'SaveFormat'
            v = choix(nom, v, {'Array', 'Structure', 'StructureWithTime', 'Dataset'});
        case {'NumberNewtonIterations', 'Decimation', 'Refine', 'MaxDataPoints', ...
              'MaxConsecutiveMinStep', 'MaxConsecutiveZCs'}
            v = entier(nom, v, 1, Inf);
        case 'OutputOption'
            v = choix(nom, v, {'RefineOutputTimes', 'AdditionalOutputTimes', ...
                               'SpecifiedOutputTimes'});
        case 'OutputTimes'
            if isstring(v)
                v = char(v);
            end
            if ~(ischar(v) || ((isnumeric(v) || islogical(v)) && (isvector(v) || isempty(v))))
                error('Simulink:Config:InvalidValue', ...
                      ['OutputTimes must be a vector of times, or the expression ' ...
                       'that gives it.']);
            end
        case {'AutoScaleAbsTol', 'PositivePriorityOrder', 'ConcurrentTasks'}
            v = choix(nom, v, {'off', 'on'});
        case 'ShapePreserveControl'
            v = choix(nom, v, {'DisableAll', 'EnableAll'});
        case 'SolverJacobianMethodControl'
            v = choix(nom, v, {'auto', 'SparsePerturbation', 'FullPerturbation', ...
                               'SparseAnalytical', 'FullAnalytical'});
        case 'SolverResetMethod'
            v = choix(nom, v, {'Fast', 'Robust'});
        case 'ConsecutiveZCsStepRelTol'
            v = nombre(nom, v, false);
        case 'SampleTimeConstraint'
            v = choix(nom, v, {'Unconstrained', 'Specified', 'STIndependent'});
        case 'SampleTimeProperty'
            v = proprietesPeriodes(v);
        case {'LoggingToFile', 'FastRestart', 'EnablePacing', 'InlineParams', ...
              'GenerateReport', 'Lock', 'SampleTimeColors', 'ShowPortDataTypes', ...
              'RecordCoverage', 'InspectSignalLogs', 'EnableAccessToBaseWorkspace'}
            v = choix(nom, v, {'off', 'on'});
        case 'DataDictionary'
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            ext = '';
            if ischar(v) && size(v, 1) <= 1
                [~, ~, ext] = fileparts(strtrim(v));
            end
            if ~ischar(v) || size(v, 1) > 1 || (~isempty(strtrim(v)) && ~strcmpi(ext, '.sldd'))
                error('Simulink:Config:InvalidValue', ...
                      ['Le reglage DataDictionary nomme un dictionnaire de donnees, un fichier ' ...
                       '.sldd (''donnees.sldd''), ou vaut '''' ; pas %s.'], decrire(v));
            end
            v = strtrim(v);
        case 'SignalLoggingSaveFormat'
            v = choix(nom, v, {'Dataset'});
        case 'ArrayBoundsChecking'
            v = choix(nom, v, {'none', 'warning', 'error'});
        case 'StrictBusMsg'
            v = choix(nom, v, {'None', 'Warning', 'ErrorLevel1', 'WarnOnBusTreatedAsVector', ...
                               'ErrorOnBusTreatedAsVector'});
        case 'DefaultParameterBehavior'
            v = choix(nom, v, {'Tunable', 'Inlined'});
        case 'TargetLang'
            v = choix(nom, v, {'C', 'C++'});
        case {'Description', 'SystemTargetFile', 'LoggingFileName'}
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            if ~ischar(v) || size(v, 1) > 1 || (isempty(strtrim(v)) && ~strcmp(nom, 'Description'))
                error('Simulink:Config:InvalidValue', ...
                      '%s must be text, not %s.', nom, decrire(v));
            end
        case 'PacingRate'
            v = nombre(nom, v, false);
            if isnumeric(v) && ~(isscalar(v) && v > 0 && isfinite(v))
                error('Simulink:Config:InvalidValue', ...
                      'PacingRate must be a strictly positive number.');
            end
        case 'ParameterArgumentNames'
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            noms = {};
            if ischar(v) && size(v, 1) <= 1
                noms = strtrim(strsplit(v, ','));
                noms = noms(~cellfun(@isempty, noms));
            end
            if ~ischar(v) || size(v, 1) > 1 || ~all(cellfun(@isvarname, noms))
                error('Simulink:Config:InvalidValue', ...
                      ['ParameterArgumentNames names the arguments of the model, as ' ...
                       'variables separated by commas (''K, offset''), not %s.'], ...
                      decrire(v));
            end
        case ''
            error('Simulink:Commands:ParamUnknown', ...
                  'The model does not have a parameter named ''%s''.', char(nom));
    end
end

% Les périodes qu'impose SampleTimeConstraint 'Specified' : une structure
% par période — SamplePeriod, et Offset, Priority s'il y a lieu —, ou
% l'expression qui les donne, évaluée au moment de simuler.
function v = proprietesPeriodes(v)
    if isstring(v)
        v = char(v);
    end
    if ischar(v) || (isnumeric(v) && isempty(v))
        return
    end
    if ~(isstruct(v) && isfield(v, 'SamplePeriod'))
        error('Simulink:Config:InvalidValue', ...
              ['SampleTimeProperty must be one structure per sample time, with fields ' ...
               'SamplePeriod, Offset, and Priority, or the expression that gives them.']);
    end
end

function v = choix(nom, v, admis)
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    trouve = [];
    if ischar(v) && size(v, 1) <= 1
        trouve = find(strcmpi(v, admis), 1);
    end
    if isempty(trouve)
        error('Simulink:Config:InvalidValue', ...
              '%s must be one of these values: %s; not %s.', ...
              nom, strjoin(admis, ', '), decrire(v));
    end
    v = admis{trouve};
end

% Une valeur refusée, telle qu'un message la montre : un texte entre
% apostrophes, un nombre ou une matrice écrits, une autre valeur par sa
% classe.
function t = decrire(v)
    if ischar(v) && size(v, 1) <= 1
        t = ['''' v ''''];
    elseif (isnumeric(v) || islogical(v)) && ndims(v) <= 2 && numel(v) <= 16
        t = mat2str(v);
    else
        t = sprintf('a value of class %s', class(v));
    end
end

% Un entier compris entre deux bornes, donné en nombre ou en texte.
function v = entier(nom, v, bas, haut)
    if ischar(v) || isstring(v)
        v = str2double(char(v));
    end
    if ~(isnumeric(v) && isscalar(v) && isreal(v)) || ~isfinite(v) || v ~= round(v) || ...
       v < bas || v > haut
        if isinf(haut)
            error('Simulink:Config:InvalidValue', ...
                  '%s must be an integer greater than or equal to %d.', nom, bas);
        end
        error('Simulink:Config:InvalidValue', ...
              '%s must be an integer from %d to %d.', nom, bas, haut);
    end
    v = double(v);
end

% Un nombre, ou l'expression qui le donne ; « auto » là où Simulink
% l'admet. Une expression reste texte : elle s'évalue au moment de simuler,
% comme un paramètre de bloc.
function v = nombre(nom, v, autoPermis)
    if ischar(v) || isstring(v)
        texte = char(v);
        if autoPermis && strcmpi(texte, 'auto')
            v = 'auto';
            return
        end
        valeur = str2double(texte);
        if ~isnan(valeur)
            v = valeur;
        end
        return
    end
    if ~(isnumeric(v) && isscalar(v) && isreal(v)) || isnan(v)
        error('Simulink:Config:InvalidValue', ...
              '%s must be a real number.', nom);
    end
    v = double(v);
end
