function varargout = sim(modele, varargin)
%SIM Simule un modèle.
%   RESULTAT = SIM(MODELE) simule le modèle avec ses propres réglages :
%   instants de début et de fin, solveur, pas. RESULTAT, un
%   SIMULINK.SIMULATIONOUTPUT, porte le vecteur des instants et, pour
%   chaque bloc, le signal relevé à sa sortie — ou, pour un bloc qui n'en
%   a pas, ce qui arrive à son entrée —, ses métadonnées
%   (SimulationMetadata) et ErrorMessage ; RESULTAT.get('yout') et
%   RESULTAT.who s'y emploient comme dans Simulink.
%
%   SIM(MODELE,TFINAL) fixe l'instant final ; SIM(MODELE,[TDEBUT TFINAL])
%   les deux ; SIM(MODELE,INSTANTS) donne aussi le pas par l'écart de
%   deux instants réguliers. SIM(MODELE,TFINAL,PAS) fixe le pas — un
%   modèle resté sur le solveur automatique à pas variable passe alors à
%   son pendant à pas fixe, FixedStepAuto —, et
%   SIM(MODELE,TFINAL,SIMSET(...)) accepte un jeu d'options à la place.
%   SIM(MODELE,INTERVALLE,OPTIONS,[T, U]) alimente les entrées du modèle :
%   le temps, puis une colonne par élément des entrées, rangées par leur
%   paramètre Port ; une structure à temps y sert aussi. Les réglages
%   LoadExternalInput ('on') et ExternalInput ('[t, u]', ou des variables
%   séparées par des virgules, une par entrée) le disent sur le modèle.
%   SIM(MODELE,'StopTime','5','Solver','ode4',...) passe les réglages par
%   nom, comme dans Simulink : ils valent pour cette simulation seulement,
%   et le modèle n'en est pas changé.
%
%   Les réglages sont ceux de la boîte « Paramètres de configuration » de
%   Simulink, que SET_PARAM(MODELE,'Solver','ode4') pose sur le modèle et
%   que GET_PARAM relit : StartTime, StopTime, Solver, FixedStep, RelTol,
%   AbsTol, MaxStep, MinStep, InitialStep, MaxOrder, ExtrapolationOrder,
%   NumberNewtonIterations, ZeroCrossControl, ZeroCrossAlgorithm
%   ('Nonadaptive' ; 'Adaptive' cesse de localiser les passages par zéro
%   d'un bloc qui bascule sans cesse, et ignore ceux de la bande
%   ZcThreshold), MaxConsecutiveZCs,
%   MaxConsecutiveMinStep, et les diagnostics AlgebraicLoopMsg,
%   UnconnectedInputMsg, UnconnectedOutputMsg, MaxConsecutiveZCsMsg,
%   SignalInfNanChecking — une sortie de bloc Inf ou NaN —,
%   SignalRangeChecking — un signal hors de la plage [OutMin, OutMax] de
%   son bloc —,
%   IntegerOverflowMsg et IntegerSaturationMsg — un entier ou une virgule
%   fixe qui déborde de son type, replié ou saturé — (none, warning ou
%   error), et MinStepSizeMsg (warning ou error). Un avertissement ne
%   vient qu'une fois par bloc et par simulation. Un argument explicite
%   l'emporte toujours sur le réglage enregistré.
%
%   Les solveurs à pas fixe : ode1 (Euler), ode2
%   (Heun), ode3 (Bogacki-Shampine), ode4 (Runge-Kutta), ode5
%   (Dormand-Prince) et ode8 (Prince-Dormand) ; l'erreur d'un solveur
%   d'ordre p décroît comme le pas à la puissance p. Pour les systèmes
%   raides, ode1be (Euler implicite) et ode14x (Euler implicite
%   extrapolé, d'ordre ExtrapolationOrder), qui font NumberNewtonIterations
%   itérations de Newton par pas. FixedStepDiscrete sert aux modèles sans
%   état continu, et FixedStepAuto choisit ode3 ou le discret.
%
%   Les solveurs à pas variable : ode45 (Dormand-Prince 5(4)), ode23
%   (Bogacki-Shampine 3(2)), ode113 (Adams, d'ordre variable, pour les
%   tolérances fines), et pour les systèmes raides ode15s (NDF, d'ordre 1
%   à MaxOrder), ode23s (Rosenbrock), ode23t (trapèzes) et ode23tb
%   (TR-BDF2) ; VariableStepDiscrete, et VariableStepAuto, le solveur
%   d'un modèle neuf comme dans Simulink, qui choisit ode45 ou le
%   discret. Le pas suit l'erreur estimée — RelTol, AbsTol —, borné
%   par MaxStep (le cinquantième de la durée par défaut) et MinStep. Il
%   s'arrête exactement sur les instants d'échantillonnage et les
%   cassures des sources (échelon, fronts d'impulsion) ; un seuil franchi
%   dans un pas — l'entrée d'un relais, d'une saturation, d'un
%   aiguillage, d'un Hit Crossing — est localisé par la détection des
%   passages par zéro, que règlent ZeroCrossControl et le paramètre
%   ZeroCross de chaque bloc. Le relevé porte alors un instant par pas
%   majeur ; SIM(MODELE,[T0 T1 ... TN]) ne relève que les instants donnés,
%   que le solveur atteint exactement.
%
%   Les signaux sont des scalaires, des vecteurs ou des matrices : un Mux
%   réunit ses entrées en un vecteur, un Demux les sépare, un gain
%   matriciel les combine. Un bloc peut avoir plusieurs sorties. Avant de
%   simuler, le modèle est compilé : chaque bloc est vérifié — ses
%   paramètres, ses ports, les dimensions de ses signaux, sa période
%   d'échantillonnage —, et chaque erreur le nomme par son chemin,
%   « modele/bloc ». L'ordre de calcul suit le câblage. Une boucle qui
%   ne passe par aucun bloc à état est algébrique : elle est résolue à
%   chaque pas par la méthode de Newton, et signalée selon le réglage
%   AlgebraicLoopMsg.
%
%   Les blocs échantillonnés ne calculent qu'aux instants de leur
%   période — qui, à pas fixe, doit être un multiple du pas — et gardent
%   leur valeur entre deux. Un solveur d'ordre supérieur évalue le modèle
%   en des points intermédiaires du pas ; les états discrets n'y bougent
%   pas.
%
%   Tous les paramètres sont résolus avant la boucle : à l'intérieur, il
%   ne reste que de l'arithmétique. Un paramètre numérique donné entre
%   apostrophes est une expression, évaluée à ce moment-là dans l'espace
%   de travail de base : changer la variable et relancer SIM change le
%   résultat sans que le modèle ait bougé. Les blocs « toworkspace » et
%   « fromworkspace » font l'échange dans les deux sens.
%
%   Un bloc « subsystem » porte tout un modèle : SIM le déplie avant de
%   simuler, et rend exactement ce que rendrait le schéma écrit à plat.
%   Le relevé porte alors les blocs intérieurs sous le nom
%   « sousSysteme/bloc », et le sous-système lui-même la valeur de sa
%   première sortie.
%
%   SIM('NOM') accepte aussi le nom d'un modèle : une variable de
%   l'espace de travail qui porte ce nom, ou un fichier NOM.m qui
%   construit le modèle et le rend.
%
%   OUT = SIM(IN), IN un SIMULINK.SIMULATIONINPUT, simule son modèle avec
%   les variables, les paramètres de blocs et les réglages qu'il pose, le
%   temps de cette simulation ; un tableau IN se simule l'une après
%   l'autre, comme par PARSIM. OUT porte en plus ErrorMessage et
%   SimulationMetadata. L'erreur d'un seul SimulationInput part comme
%   celle de SIM(NOM), sauf avec SIM(IN,'CaptureErrors','on'), qui la
%   range dans ErrorMessage ; celle d'un tableau y est toujours rangée.
%
%   Un signal dont le port de sortie a DataLogging à 'on' — SET_PARAM
%   sur la poignée que rend GET_PARAM(M,BLOC,'PortHandles') — est
%   journalisé : RESULTAT.logsout est un Simulink.SimulationData.Dataset,
%   un élément par signal, avec son nom, le chemin de son bloc, son port
%   et ses valeurs en timeseries. SignalLogging ('off') l'éteint, et
%   SignalLoggingName renomme le champ.
%
%   Une mémoire partagée dont le Data Store Memory a DataLogging à 'on' —
%   ou dont le Simulink.Signal, pour une mémoire globale, a
%   LoggingInfo.DataLogging à true — journalise ses écritures :
%   RESULTAT.dsmout est un Dataset de Simulink.SimulationData.
%   DataStoreMemory, un élément par mémoire, avec chaque écriture — son
%   instant, sa valeur dans le type de la mémoire, son écrivain
%   (DSMWriters, DSMWriterBlockPaths). DSMLogging ('off') l'éteint, et
%   DSMLoggingName renomme le champ.
%
%   LoadInitialState ('on') et InitialState (un vecteur, ou l'expression
%   qui le donne) posent l'état continu de départ, dans l'ordre des
%   colonnes de xout ; une structure de GETSTATESTRUCT pose aussi les états
%   discrets, bloc par bloc ; SaveFinalState ('on') range l'état final dans le
%   champ FinalStateName ('xFinal') du résultat. Ensemble, ils reprennent
%   une simulation là où la précédente s'est arrêtée — ses états
%   continus. Avec SaveOperatingPoint ('on'), l'état final est l'état de
%   fonctionnement complet, un Simulink.op.ModelOperatingPoint : états
%   continus et discrets, sorties tenues, tampons des retards, diagrammes
%   Stateflow, mémoire persistante des blocs MATLAB Function. Donné à
%   InitialState, il fait reprendre la simulation à son
%   instant, snapshotTime, jusqu'à StopTime : à pas fixe, exactement comme
%   la simulation d'une traite ; à pas variable, le solveur repart de son
%   premier pas. Il ne se charge que dans le modèle d'où il vient, tel
%   qu'il était.
%
%   Ce qui est relevé se règle comme dans le volet « Data Import/Export »
%   de Simulink. SaveTime, SaveState et SaveOutput disent si le résultat
%   porte les instants, les états continus et les sorties OUTPORT, et
%   TimeSaveName ('tout'), StateSaveName ('xout') et OutputSaveName
%   ('yout') sous quel nom ; les états n'y sont que si SaveState vaut
%   'on'. Decimation n'en garde qu'un instant sur n, et LimitDataPoints
%   ('on') les MaxDataPoints derniers. À pas variable, OutputOption
%   choisit les instants : RefineOutputTimes relève chaque pas du
%   solveur, et Refine - 1 points entre deux, où le modèle est calculé
%   sur l'état interpolé ; AdditionalOutputTimes y ajoute les instants
%   OutputTimes, que le solveur atteint exactement ;
%   SpecifiedOutputTimes ne relève que le début, la fin et les instants
%   OutputTimes. SIMSET porte les mêmes réglages sous leurs noms anciens :
%   Refine, OutputPoints ('all' : les instants donnés et chaque pas),
%   Decimation, MaxDataPoints.
%
%   Le résultat porte plusieurs formes. RESULTAT.temps et
%   RESULTAT.signaux.<nom> pour l'accès direct — un signal vecteur y est
%   une matrice à une ligne par instant, un signal matrice un tableau
%   m x n x N, et la deuxième sortie d'un bloc s'appelle <nom>_port2.
%   RESULTAT.time et RESULTAT.signals(k).values pour la « structure with
%   time » de Simulink ; RESULTAT.tout et RESULTAT.yout pour les
%   instants et les sorties OUTPORT, et RESULTAT.xout pour les états
%   continus si SaveState vaut 'on'. [T,X,Y] = SIM(...) rend ces trois
%   derniers, états compris, comme la forme ancienne de Simulink.
%
%   Exemple :
%      m = new_system('rampe');
%      m = add_block(m, 'constant', 'un', 'Value', 2);
%      m = add_block(m, 'integrator', 'integ', 'InitialCondition', 0);
%      m = add_line(m, 'un', 'integ');
%      r = sim(m, 5, 0.001);
%      abs(r.signaux.integ(end) - 10) < 0.01     % l'integrale de 2 sur 5 s
%      m = set_param(m, 'Solver', 'ode4', 'StopTime', 1);
%      r = sim(m);
%      r.temps(end)                               % 1
%      r = sim(m, 'Solver', 'ode45', 'RelTol', 1e-6);
%      abs(r.signaux.integ(end) - 2) < 1e-9       % exact : l'état est une droite
%
%   Voir aussi NEW_SYSTEM, ADD_BLOCK, ADD_LINE, SET_PARAM, SIMSET, LINMOD.
    if isstruct(modele) && isfield(modele, 'suspendue')
        % la simulation suspendue de l'éditeur, que mène MATLIBRE_SL_PAS
        varargout{1} = suspendre(modele, varargin{:});
        return
    end
    if isa(modele, 'Simulink.SimulationInput')
        % Chaque SimulationInput nomme son modèle : une variable de
        % l'appelant qui en porte le nom d'abord, comme pour SIM(NOM).
        modeles = cell(1, numel(modele));
        for k = 1:numel(modele)
            nom = modele(k).ModelName;
            if isvarname(nom) && evalin('caller', sprintf('exist(''%s'', ''var'')', nom)) == 1
                candidat = evalin('caller', nom);
                if isstruct(candidat) && isfield(candidat, 'blocs')
                    modeles{k} = candidat;
                end
            end
        end
        varargout{1} = matlibre_sl_lot('sim', modele, modeles, varargin{:});
        return
    end
    if ischar(modele) || isstring(modele)
        % L'espace de travail à consulter est celui de l'appelant de SIM :
        % « evalin('caller') » depuis une sous-fonction ne verrait que
        % l'espace de SIM lui-même.
        nom = char(modele);
        if isvarname(nom) && evalin('caller', sprintf('exist(''%s'', ''var'')', nom)) == 1
            modele = evalin('caller', nom);
            if ~(isstruct(modele) && isfield(modele, 'blocs')) && matlibre_sl_ouverts('connu', nom)
                modele = chargerModele(nom);   % la variable n'est pas un modèle
            end
        else
            modele = chargerModele(nom);
        end
    end
    if ~isstruct(modele) || ~isfield(modele, 'blocs')
        error('Simulink:Commands:InvalidModel', ...
              ['SIM expects a model built with NEW_SYSTEM, ADD_BLOCK and ' ...
               'ADD_LINE, or the name of one.']);
    end

    if isfield(modele, 'parametres') && isfield(modele.parametres, 'BlockDiagramType') && ...
       strcmpi(modele.parametres.BlockDiagramType, 'library')
        error('Simulink:Engine:CannotSimulateLibrary', ...
              ['''%s'' is a library: its blocks are added to a model with ' ...
               'ADD_BLOCK(M, ''%s/block'', NAME), and the model is what gets simulated.'], ...
              char(modele.nom), char(modele.nom));
    end
    if isfield(modele, 'parametres') && isfield(modele.parametres, 'BlockDiagramType') && ...
       strcmpi(modele.parametres.BlockDiagramType, 'subsystem')
        error('Simulink:SubsystemReference:CannotSimulateSubsystemFile', ...
              ['''%s'' is a subsystem file: it cannot be simulated on its own. Add it ' ...
               'to a model with a Subsystem Reference block (ReferencedSubsystem ''%s''), ' ...
               'and simulate the model.'], char(modele.nom), char(modele.nom));
    end
    s = ouvrirSimulation(modele, varargin);
    try
        [T, J, instants] = derouler(s.deroulement{:}, false);
        J = terminerSimulation(T, J, instants);
        [resultat, journalSignaux] = relever(s.c, s.config, T, J, instants(:));
    catch err
        interrompre(s, err);
    end
    [resultat, journalSignaux, xFinal] = achever(s, T, J, instants, resultat, journalSignaux);
    if nargout > 1
        % « [t, x, y] = sim(...) » rend des matrices : les sorties ne vont
        % pas dans l'inspecteur, les signaux journalisés si
        s.config.SaveOutput = 'off';
        enregistrer(s, T, J, instants(:), journalSignaux, resultat);
        varargout = {resultat.tout, resultat.xout, resultat.yout};
        return
    end
    enregistrer(s, T, J, instants(:), journalSignaux, resultat);
    [sortie, resultat, exportes] = emballer(s, resultat);
    config = s.config;
    if strcmpi(config.LoggingToFile, 'on')
        journalEnFichier(resultat, char(config.LoggingFileName), s.nomModele);
    end
    if nargout == 0
        % Sans sortie, comme dans Simulink : le résultat va dans OUT — ou
        % dans tout et yout si ReturnWorkspaceOutputs vaut 'off'.
        if strcmpi(config.ReturnWorkspaceOutputs, 'on')
            assignin('base', char(config.ReturnWorkspaceOutputsName), sortie);
        else
            for k = 1:numel(exportes)
                assignin('base', exportes{k}, resultat.(exportes{k}));
            end
            if strcmpi(config.SaveFinalState, 'on')
                assignin('base', char(config.FinalStateName), xFinal);
            end
            if ~isempty(journalSignaux)
                assignin('base', char(config.SignalLoggingName), journalSignaux);
            end
            if isfield(resultat, char(config.DSMLoggingName))
                assignin('base', char(config.DSMLoggingName), ...
                         resultat.(char(config.DSMLoggingName)));
            end
        end
    else
        varargout{1} = sortie;
    end
end

% === une simulation, de bout en bout ou suspendue ==============================

% Ce qui précède le premier pas : InitFcn, les réglages, la compilation,
% StartFcn. S porte de quoi dérouler la simulation (DEROULEMENT).
function s = ouvrirSimulation(modele, arguments)
    % InitFcn d'abord : les variables qu'il pose servent aux réglages et
    % aux blocs, comme dans Simulink.
    modele = matlibre_sl_rappel('tous', modele, 'InitFcn');
    [config, imposes, externe, tousLesPas] = lireArguments(matlibre_sl_config('lire', modele), ...
                                                           arguments);
    formatDonne = isfield(config, 'formatDonne') || ...
                  (isfield(modele, 'parametres') && isfield(modele.parametres, 'SaveFormat'));
    if isfield(config, 'formatDonne')
        config = rmfield(config, 'formatDonne');
    end
    nomModele = char(modele.nom);
    debutSimulation = tic;
    tDebut = nombre(config.StartTime, nomModele, 'StartTime');
    tFinal = nombre(config.StopTime, nomModele, 'StopTime');
    % L'état de fonctionnement complet d'une simulation précédente : la
    % simulation reprend à son instant ; le compte des pas part du début
    % de celle d'où il vient.
    depart = [];
    if strcmpi(config.LoadInitialState, 'on')
        depart = etatDeFonctionnement(config.InitialState, nomModele, tDebut, tFinal);
        if ~isempty(depart)
            tDebut = depart.startTime;
        end
    end
    if ~isscalar(tDebut) || ~isreal(tDebut) || ~isfinite(tDebut)
        error('Simulink:SolverConfig:InvalidStartTime', ...
              ['The start time (StartTime) of model ''%s'' must be a finite real number; ' ...
               'it is %s.'], nomModele, mat2str(tDebut));
    end
    verifierFin(tFinal, tDebut, nomModele);
    variable = strcmpi(matlibre_sl_config('type', config.Solver), 'Variable-step');
    sortie = instantsDeSortie(config, variable, imposes, tousLesPas, tDebut, tFinal, nomModele);
    solveur = lower(char(config.Solver));
    if strcmp(solveur, 'oden')
        % odeN : la formule que choisit ODENIntegrationMethod, à pas fixe,
        % sans rien adapter
        solveur = lower(char(config.ODENIntegrationMethod));
    end
    pas = config.FixedStep;
    pasAuto = ischar(pas) && strcmpi(pas, 'auto');
    if pasAuto
        % à pas fixe, la compilation en tire le pas fondamental ; le
        % cinquantième de la durée sert en attendant, et à pas variable
        pas = (tFinal - tDebut) / 50;
        if ~(pas > 0) || isinf(pas)
            pas = 0.2;
        end
    else
        pas = nombre(pas, nomModele, 'FixedStep');
    end
    if ~isscalar(pas) || ~isreal(pas) || ~(pas > 0) || isinf(pas)
        error('Simulink:SolverConfig:InvalidFixedStep', ...
              ['The fixed step size (FixedStep) of model ''%s'' must be a strictly positive, ' ...
               'finite number, or ''auto''; it is %s.'], nomModele, mat2str(pas));
    end

    options = struct('pas', pas, 'tDebut', tDebut, 'tFinal', tFinal, 'config', config, ...
                     'variable', variable, 'pasAuto', pasAuto && ~variable);
    % Les entrées externes : le quatrième argument, ou ExternalInput quand
    % LoadExternalInput vaut 'on'. Chaque entrée du modèle y prend sa part.
    if ~isempty(externe)
        options.entrees = entreesExternes(modele, externe, nomModele);
    elseif strcmpi(config.LoadExternalInput, 'on')
        options.entrees = entreesExternes(modele, config.ExternalInput, nomModele);
    end
    c = matlibre_sl_compiler(modele, options);
    c.formatDonne = formatDonne;
    pas = c.pas;
    if strcmpi(config.LoadInitialState, 'on') && isempty(depart)
        [xDepart, c] = etatInitial(config.InitialState, c, nomModele);
        c.xDepart = xDepart;
    end
    if ~isempty(depart)
        sortie.depart = preparerReprise(depart, c, variable, tDebut, pas);
    end
    % Les solveurs automatiques choisissent selon qu'il y a des états
    % continus ou non, comme dans Simulink.
    continus = ~isempty(c.x0);
    switch solveur
        case 'variablestepauto'
            solveur = 'ode45';
            if ~continus
                solveur = 'variablestepdiscrete';
            end
        case 'fixedstepauto'
            solveur = 'ode3';
            if ~continus
                solveur = 'fixedstepdiscrete';
            end
    end
    if any(strcmp(solveur, {'fixedstepdiscrete', 'variablestepdiscrete'})) && continus
        k = find(c.xA > 0, 1);
        if variable
            autres = 'ode45, ode23, ode113, ode15s, ode23s, ode23t, or ode23tb';
        else
            autres = 'ode1 to ode5, ode8, ode14x, or ode1be';
        end
        error('Simulink:Engine:DiscreteSolverContinuousStates', ...
              ['Model ''%s'' has continuous states (block ''%s'' has some) that ' ...
               'the discrete solver %s does not integrate. Choose a %s solver.'], ...
              c.nom, c.chemins{k}, char(config.Solver), autres);
    end
    % StartFcn quand la simulation commence, StopFcn quand elle s'achève —
    % sur une erreur aussi.
    matlibre_sl_rappel('tous', modele, 'StartFcn');
    s = struct('modele', modele, 'c', c, 'config', config, 'variable', variable, ...
               'solveur', solveur, 'tDebut', tDebut, 'tFinal', tFinal, 'pas', pas, ...
               'sortie', sortie, 'nomModele', nomModele, 'horloge', debutSimulation, 'jeton', 0);
    % ce que l'appel demandait de relever, si StopTime change en route
    s.imposes = imposes;
    s.tousLesPas = tousLesPas;
    s.deroulement = {c, config, variable, solveur, tDebut, tFinal, pas, sortie, nomModele};
end

function verifierFin(tFinal, tDebut, nomModele)
    if ~isscalar(tFinal) || ~isreal(tFinal) || ~(tFinal >= tDebut)
        error('Simulink:SolverConfig:StopTimeBeforeStartTime', ...
              ['The simulation duration of model ''%s'' must be positive: the stop ' ...
               'time (StopTime) %s is before the start time (StartTime) %s.'], nomModele, ...
              mat2str(tFinal), mat2str(tDebut));
    end
end

% StopTime changé en route : évalué comme au départ. Les instants à relever
% en dépendent — la fin en est un, et OutputTimes au-delà de l'ancienne
% n'en étaient pas.
function s = changerFin(s, stopTime)
    tFinal = nombre(stopTime, s.nomModele, 'StopTime');
    verifierFin(tFinal, s.tDebut, s.nomModele);
    sortie = instantsDeSortie(s.config, s.variable, s.imposes, s.tousLesPas, s.tDebut, ...
                              tFinal, s.nomModele);
    if isfield(s.sortie, 'depart')
        sortie.depart = s.sortie.depart;
    end
    s.sortie = sortie;
    if s.variable && ~isempty(s.etat)
        s.etat.iImpose = [];   % le prochain instant à relever est à retrouver
    end
    s.tFinal = tFinal;
    s.deroulement{6} = tFinal;
    s.deroulement{8} = sortie;
    s.finie = s.arret || s.t >= tFinal;
end

% Une simulation qui échoue : StopFcn, puis l'erreur, qui nomme le bloc.
function interrompre(s, err)
    matlibre_sl_rappel('tous', s.modele, 'StopFcn');
    if strncmp(err.identifier, 'Simulink:', 9) || strncmp(err.identifier, 'Stateflow:', 10) || ...
       strncmp(err.identifier, 'Simscape:', 9)
        rethrow(err);
    end
    throw(localiser(err, s.deroulement));
end

% Les fonctions Terminate du modèle, une fois le dernier pas fait.
function J = terminerSimulation(T, J, instants)
    fin = instants(end);
    if isfield(J, 't')
        fin = J.t;   % à pas variable, le dernier instant n'est pas toujours relevé
    end
    J = matlibre_sl_executer('terminer', T, J, fin);
end

% Ce que la simulation a relevé, sous toutes ses formes : le résultat, les
% blocs To Workspace et To File, les Scopes, le journal des signaux.
function [resultat, journalSignaux] = relever(c, config, T, J, instants)
    resultat = assembler(c, T, J, instants);
    resultat = deposer(c, T, J, instants, resultat);
    resultat = oscilloscopes(c, T, J, instants, resultat);
    % Le journal des signaux : ceux dont le port a DataLogging à 'on'.
    journalSignaux = [];
    if strcmpi(config.SignalLogging, 'on')
        journalSignaux = matlibre_sl_signaux('journal', c, T, J, instants);
        if journalSignaux.numElements > 0
            journalSignaux.Name = char(config.SignalLoggingName);
            resultat.(char(config.SignalLoggingName)) = journalSignaux;
        else
            journalSignaux = [];
        end
    end
    % Le journal des mémoires partagées : celles dont DataLogging est à
    % 'on', chaque écriture avec son instant et son écrivain.
    if strcmpi(config.DSMLogging, 'on') && ~isempty(T.memoiresJournal)
        resultat.(char(config.DSMLoggingName)) = ...
            memoiresJournalisees(c, T, J, char(config.DSMLoggingName));
    end
end

% La fin de la simulation : StopFcn, l'état final, et ce que Decimation et
% LimitDataPoints gardent du relevé.
function [resultat, journalSignaux, xFinal] = achever(s, T, J, instants, resultat, ...
                                                      journalSignaux)
    config = s.config;
    matlibre_sl_rappel('tous', s.modele, 'StopFcn');
    % L'état final, pour reprendre plus tard là où l'on s'arrête : les
    % états continus au dernier instant, dans l'ordre des colonnes de xout
    % — ou, avec SaveOperatingPoint, l'état de fonctionnement complet.
    xFinal = [];
    if strcmpi(config.SaveFinalState, 'on')
        if strcmpi(config.SaveOperatingPoint, 'on')
            xFinal = prendreEtat(s.c, T, J, instants, s.tDebut, s.pas, s.variable);
        else
            xFinal = zeros(1, size(resultat.xout, 2));
            if ~isempty(resultat.xout)
                xFinal = resultat.xout(end, :);
            end
        end
        resultat.(char(config.FinalStateName)) = xFinal;
    end
    % Un instant sur Decimation, les MaxDataPoints derniers : ce que
    % l'export garde des instants, des états et des sorties.
    resultat = decimer(resultat, config);
end

% Le Simulation Data Inspector reçoit ce que la simulation a journalisé.
function enregistrer(s, T, J, instants, journalSignaux, resultat, enPause)
    meta = metadonneesSimulation(s.nomModele, s.config, s.tDebut, s.tFinal, resultat, ...
                                 toc(s.horloge));
    if nargin > 6 && enPause
        meta.enPause = true;
    end
    matlibre_sdi_enregistrer(s, T, J, instants, journalSignaux, meta);
end

% Le résultat, un Simulink.SimulationOutput : les variables, les
% métadonnées de la simulation, et son message d'erreur, vide.
function [sortie, resultat, exportes] = emballer(s, resultat)
    [resultat, exportes] = nommer(resultat, s.config);
    complet = resultat;
    complet.SimulationMetadata = metadonneesSimulation(s.nomModele, s.config, s.tDebut, ...
                                                       s.tFinal, resultat, toc(s.horloge));
    complet.ErrorMessage = '';
    sortie = Simulink.SimulationOutput(complet);
end

% La simulation de l'éditeur du bureau : une seule, que l'on suspend entre
% deux pas et que l'on reprend. Les pas sont ceux de SIM(MODELE), calculés
% une fois chacun ; rien n'est recousu, rien n'est repris d'un état relu.
%   S = SIM(struct('suspendue',[]),'ouvrir',MODELE,{NOM,VALEUR,...})
%       InitFcn, compilation, StartFcn, puis le premier instant ; les
%       réglages NOM l'emportent sur ceux du modèle.
%   S = SIM(S,'avancer',CIBLE,NPAS)  jusqu'au premier pas qui atteint CIBLE,
%       en NPAS pas au plus.
%   S = SIM(S,'fin',STOPTIME)  change StopTime, un nombre ou une expression.
%   R = SIM(S,'relever')     le résultat jusqu'ici, écrit comme à une pause :
%       variables et fichiers compris.
%   R = SIM(S,'achever')     le même, après StopFcn : la simulation est finie.
% S.t est l'instant du dernier pas calculé, S.V les sorties des blocs,
% S.finie dit que StopTime est atteint, ou qu'un bloc Stop Simulation a
% arrêté la simulation.
function r = suspendre(s, action, varargin)
    switch action
        case 'ouvrir'
            r = ouvrirSimulation(varargin{:});
            r.suspendue = true;
            r.jeton = matlibre_sdi_depot('numero');
            try
                r = amorcerSuspendue(r);
            catch err
                interrompre(r, err);
            end
        case 'avancer'
            r = s;
            try
                r = avancerSuspendue(r, varargin{1}, varargin{2});
            catch err
                interrompre(r, err);
            end
        case 'fin'
            r = changerFin(s, varargin{1});
        case {'relever', 'achever'}
            [J, instants] = toutLeReleve(s);
            journalSignaux = [];
            try
                if strcmp(action, 'achever')
                    J = terminerSimulation(s.T, J, instants);
                end
                [resultat, journalSignaux] = relever(s.c, s.config, s.T, J, instants);
            catch err
                if strcmp(action, 'relever')
                    rethrow(err);
                end
                interrompre(s, err);
            end
            if strcmp(action, 'achever')
                resultat = achever(s, s.T, J, instants, resultat, journalSignaux);
            else
                resultat = decimer(resultat, s.config);
            end
            enregistrer(s, s.T, J, instants, journalSignaux, resultat, strcmp(action, 'relever'));
            [r, resultat] = emballer(s, resultat);
            if strcmp(action, 'achever') && strcmpi(s.config.LoggingToFile, 'on')
                journalEnFichier(resultat, char(s.config.LoggingFileName), s.nomModele);
            end
    end
end

function s = amorcerSuspendue(s)
    [s.T, s.depart] = amorcer(s.c, s.config, s.sortie, false);
    s.persistantes = persistantesDuModele(s.T);
    s.temps = {};
    s.releves = {};
    s.etats = {};
    s.memoires = {};
    s.Vinit = [];
    s.J = [];
    s.arret = false;
    s.finie = false;
    s.t = s.tDebut;
    if s.variable
        s.reglages = reglagesVariables(s.config, s.nomModele);
        s.etat = [];
    else
        % le rang du dernier instant calculé, compté depuis StartTime
        s.rang = -1;
        s.reprise = struct('V', s.T.V0, 'Z', s.T.Z0, 'x', s.T.xDepart, 'i0', 0, ...
                           'avancer', false, 'premier', true);
        if ~isempty(s.depart)
            s.rang = s.depart.i0 - 1;
            s.reprise = s.depart.reprise;
        end
    end
    s = avancerSuspendue(s, -Inf, 0);
end

% Avancer jusqu'à CIBLE, en NPAS pas majeurs au plus ; au premier appel, le
% seul instant initial.
function s = avancerSuspendue(s, cible, nPas)
    if s.finie
        return
    end
    % la mémoire des blocs MATLAB Function, qu'une autre simulation du même
    % modèle a pu employer entre-temps
    for q = 1:size(s.persistantes, 2)
        matlibre_persistantes(s.persistantes{1, q}, s.persistantes{2, q});
    end
    if s.variable
        debut = s.tDebut;
        if ~isempty(s.depart)
            debut = s.depart.t;
        end
        sortie = s.sortie;
        sortie.suspension = struct('cible', cible, 'pas', nPas, 'etat', s.etat);
        J = matlibre_sl_executer('simulerVariable', s.T, debut, s.tFinal, s.solveur, ...
                                 s.reglages, sortie);
        s.etat = J.suspendu;
        s.temps{end + 1} = J.temps;
        s.t = J.t;
        s.finie = J.acheve;
    else
        tol = 1e-9 * max(1, abs(cible));
        dernier = s.rang + nPas;
        if isempty(s.J)
            dernier = s.rang + 1;
        elseif isfinite(cible)
            dernier = min(dernier, max(s.rang + 1, ceil((cible - tol - s.tDebut) / s.pas)));
        end
        if isinf(s.tFinal)
            instants = @(rangs) s.tDebut + rangs * s.pas;
        else
            tous = s.tDebut:s.pas:s.tFinal;
            dernier = min(dernier, numel(tous) - 1);
            instants = @(rangs) tous(rangs + 1);
        end
        reprise = s.reprise;
        % l'instant où l'on s'est suspendu est calculé : on repart de lui
        % sans le refaire
        reprise.calcule = ~isempty(s.J);
        premier = s.rang + 1 - reprise.calcule;
        if dernier < s.rang + 1
            s.finie = true;
            return
        end
        reprise.i0 = premier;
        temps = instants(premier:dernier);
        J = matlibre_sl_executer('simuler', s.T, temps, s.solveur, reprise);
        temps = temps(reprise.calcule + (1:J.dernier));
        s.rang = s.rang + J.dernier;
        s.temps{end + 1} = temps;
        s.t = temps(end);
        s.reprise = struct('V', J.V, 'Z', J.Z, 'x', J.x, 'i0', s.rang, 'avancer', false, ...
                           'premier', false);
        s.reprise.tampons = J.tampons;
        if isfinite(s.tFinal) && s.rang >= numel(tous) - 1
            s.finie = true;
        end
    end
    s.releves{end + 1} = J.releve;
    s.etats{end + 1} = J.etats;
    s.memoires{end + 1} = J.memoires;
    if ~isempty(J.Vinit)
        s.Vinit = J.Vinit;
    end
    s.arret = J.arret;
    s.finie = s.finie || J.arret;
    J.releve = [];
    J.etats = [];
    s.J = J;
    s.V = J.V;
    s.persistantes = persistantesDuModele(s.T);
end

% Les tranches d'une simulation suspendue, bout à bout.
function [J, instants] = toutLeReleve(s)
    J = s.J;
    J.releve = [s.releves{:}];
    J.etats = [s.etats{:}];
    J.memoires = [s.memoires{:}];
    J.Vinit = s.Vinit;
    instants = [s.temps{:}].';
    J.temps = instants;
    J.dernier = numel(instants);
end

% Le journal des mémoires partagées, comme Simulink le range : un Dataset
% dont chaque élément est un Simulink.SimulationData.DataStoreMemory — le
% nom de la mémoire (ou DataLoggingName), le chemin de son bloc (vide pour
% une mémoire globale), sa portée, ses écrivains, et dans Values chaque
% écriture : son instant, la valeur dans le type de la mémoire, et le rang
% de son écrivain dans DSMWriters. Un pas où la mémoire est écrite deux
% fois n'en garde que la dernière écriture.
function ds = memoiresJournalisees(c, T, J, nomJournal)
    ds = Simulink.SimulationData.Dataset(nomJournal);
    releve = J.memoires;
    for M = T.memoiresJournal
        m = M.bloc;
        p = c.p{m};
        D = releve(1 + M.lignes, :);
        comptes = D(end, :);
        garde = false(1, size(D, 2));
        avant = NaN;
        for j = 1:size(D, 2)
            if ~isnan(releve(1, j)) && comptes(j) ~= avant
                garde(j) = true;
            end
            avant = comptes(j);
        end
        rangs = find(garde);
        if strcmp(p.DataLoggingDecimateData, 'on')
            rangs = rangs(1:double(p.DataLoggingDecimation):end);
        end
        if strcmp(p.DataLoggingLimitDataPoints, 'on')
            rangs = rangs(max(1, end - double(p.DataLoggingMaxPoints) + 1):end);
        end
        valeurs = forme(D(1:M.largeur, rangs), size(p.InitialValue), numel(rangs));
        type = typeMemoire(c, m);
        if type ~= 2
            valeurs = matlibre_sl_types('convertir', type, valeurs);
        end
        nom = char(p.DataStoreName);
        if strcmp(p.DataLoggingNameMode, 'Custom') && ~isempty(strtrim(char(p.DataLoggingName)))
            nom = strtrim(char(p.DataLoggingName));
        end
        element = Simulink.SimulationData.DataStoreMemory;
        element.Name = nom;
        if c.globale(m)
            element.Scope = 'global';
        else
            element.BlockPath = c.chemins{m};
        end
        ecrivains = find(strcmp(c.types, 'datastorewrite') & c.memoire == m);
        element.DSMWriterBlockPaths = reshape(c.chemins(ecrivains), 1, []);
        element.DSMWriters = uint32(D(M.largeur + 1, rangs).');
        element.Values = timeseries(valeurs, releve(1, rangs), 'Name', char(p.DataStoreName));
        ds = ds.addElement(element);
    end
end

% Le type d'une mémoire : celui de sa valeur initiale, ou, double, celui de
% ce qu'écrit son premier écrivain — la mémoire en hérite, comme dans
% Simulink.
function type = typeMemoire(c, m)
    classe = class(c.p{m}.InitialValue);
    if strcmp(classe, 'logical')
        type = matlibre_sl_types('code', 'boolean');
        return
    end
    if ~strcmp(classe, 'double')
        type = matlibre_sl_types('code', classe);
        if type > 0
            return
        end
    end
    type = 2;
    ecrivain = find(strcmp(c.types, 'datastorewrite') & c.memoire == m, 1);
    if ~isempty(ecrivain) && ~isempty(c.entrees{ecrivain}) && c.entrees{ecrivain}(1) > 0
        type = c.typePort(c.entrees{ecrivain}(1));
    end
end

% LoggingToFile : les données journalisées en Dataset — le journal des
% signaux, les sorties, les états — vont aussi dans le fichier MAT
% LoggingFileName, sous leur nom.
function journalEnFichier(resultat, fichier, nomModele)
    donnees = struct();
    for nom = fieldnames(resultat).'
        if isa(resultat.(nom{1}), 'Simulink.SimulationData.Dataset')
            donnees.(nom{1}) = resultat.(nom{1});
        end
    end
    if isempty(fieldnames(donnees))
        return
    end
    try
        save(fichier, '-struct', 'donnees');
    catch err
        error('Simulink:Logging:CannotWriteFile', ...
              ['Model ''%s'' logs to ''%s'' (LoggingToFile), which cannot be ' ...
               'written: %s'], nomModele, fichier, err.message);
    end
end

% Les métadonnées d'une simulation, comme Simulink les range : le modèle,
% ses instants et son solveur, la façon dont elle s'est arrêtée, sa durée.
function m = metadonneesSimulation(nomModele, config, tDebut, tFinal, resultat, duree)
    info = struct('ModelName', nomModele, 'StartTime', tDebut, 'StopTime', tFinal, ...
                  'SolverInfo', struct('Type', config.SolverType, 'Solver', config.Solver));
    evenement = 'ReachedStopTime';
    if isfield(resultat, 'tout') && ~isempty(resultat.tout) && isfinite(tFinal) && ...
       resultat.tout(end) < tFinal - 1e-9 * max(1, abs(tFinal))
        evenement = 'StopCommand';   % un bloc Stop Simulation l'a arrêtée
    end
    m = struct('ModelInfo', info, ...
               'ExecutionInfo', struct('StopEvent', evenement, 'ErrorDiagnostic', []), ...
               'TimingInfo', struct('TotalElapsedWallTime', duree), ...
               'UserString', '', 'UserData', []);
end

% Les instants relevés à pas variable : ceux que SIM(MODELE,[T0 ... TN])
% impose — seuls, ou avec chaque pas si OutputPoints vaut 'all' —, sinon
% ceux que règlent OutputOption, Refine et OutputTimes. Un solveur à pas
% fixe relève chacun de ses pas, comme dans Simulink où OutputOption ne
% vaut que pour le pas variable.
function s = instantsDeSortie(config, variable, imposes, tousLesPas, tDebut, tFinal, nomModele)
    s = struct('imposes', imposes, 'tous', tousLesPas || isempty(imposes), 'affiner', 1);
    if ~variable
        return
    end
    if ~isempty(imposes)
        if tousLesPas
            s.affiner = double(config.Refine);
        end
        return
    end
    switch char(config.OutputOption)
        case 'RefineOutputTimes'
            s.affiner = double(config.Refine);
        case 'AdditionalOutputTimes'
            s.imposes = instantsDemandes(config.OutputTimes, tDebut, tFinal, nomModele);
        case 'SpecifiedOutputTimes'
            bornes = tDebut;
            if isfinite(tFinal)
                bornes = [tDebut, tFinal];
            end
            s.imposes = unique([bornes, instantsDemandes(config.OutputTimes, tDebut, tFinal, ...
                                                         nomModele)]);
            s.tous = false;
    end
end

% OutputTimes, évalué : les instants de l'intervalle simulé, triés.
function t = instantsDemandes(v, tDebut, tFinal, nomModele)
    if ischar(v) || isstring(v)
        v = matlibre_sl_expression(char(v), nomModele, 'OutputTimes');
    end
    if ~((isnumeric(v) || islogical(v)) && isreal(v) && (isvector(v) || isempty(v))) || ...
       any(isnan(double(v(:))))
        error('Simulink:Config:InvalidValue', ...
              ['OutputTimes of model ''%s'' must be a vector of times, or ' ...
               'the expression that gives it.'], nomModele);
    end
    t = unique(double(v(:)).');
    t = t(t >= tDebut & t <= tFinal);
end

% Decimation et MaxDataPoints : les instants gardés de tout, xout et
% yout, sous chacune de ses formes. Le journal des signaux et les blocs To
% Workspace ont leurs propres réglages ; RESULTAT.temps et
% RESULTAT.signaux gardent tout.
function resultat = decimer(resultat, config)
    N = numel(resultat.tout);
    garde = 1:double(config.Decimation):N;
    if strcmpi(config.LimitDataPoints, 'on') && numel(garde) > double(config.MaxDataPoints)
        garde = garde(end - double(config.MaxDataPoints) + 1:end);
    end
    if numel(garde) == N
        return
    end
    resultat.tout = resultat.tout(garde);
    resultat.xout = resultat.xout(garde, :);
    y = resultat.yout;
    if isnumeric(y) || islogical(y)
        resultat.yout = y(garde, :);
    elseif isstruct(y)
        if ~isempty(y.time)
            y.time = y.time(garde);
        end
        for k = 1:numel(y.signals)
            y.signals(k).values = instantsGardes(y.signals(k).values, garde, N);
            if isfield(y.signals, 'valueDimensions') && ...
               ~isempty(y.signals(k).valueDimensions)
                y.signals(k).valueDimensions = y.signals(k).valueDimensions(garde, :);
            end
        end
        resultat.yout = y;
    else
        decime = Simulink.SimulationData.Dataset(y.Name);
        for k = 1:y.numElements
            s = y.getElement(k);
            v = s.Values;
            if isa(v, 'timetable')
                s.Values = v(garde, :);
            else
                s.Values = timeseries(instantsGardes(v.Data, garde, N), v.Time(garde), ...
                                      'Name', v.Name);
            end
            decime = addElement(decime, s);
        end
        resultat.yout = decime;
    end
end

% Les instants gardés d'un relevé : ses lignes, ou ses pages s'il est m x
% n x N.
function v = instantsGardes(v, garde, N)
    if ndims(v) == 3 || (size(v, 1) ~= N && size(v, ndims(v)) == N)
        v = v(:, :, garde);
    else
        v = v(garde, :);
    end
end

% SaveTime, SaveState et SaveOutput : les champs que porte le résultat, et
% leurs noms. EXPORTES les nomme, pour l'espace de travail.
function [resultat, exportes] = nommer(resultat, config)
    releves = {resultat.tout, resultat.xout, resultat.yout};
    resultat = rmfield(resultat, {'tout', 'xout', 'yout'});
    reglages = {'SaveTime', 'TimeSaveName'; 'SaveState', 'StateSaveName'; ...
                'SaveOutput', 'OutputSaveName'};
    exportes = {};
    for k = 1:3
        if strcmpi(config.(reglages{k, 1}), 'on')
            nom = char(config.(reglages{k, 2}));
            resultat.(nom) = releves{k};
            exportes{end + 1} = nom; %#ok<AGROW>
        end
    end
end

% La simulation proprement dite : préparer le simulateur, puis avancer à
% pas fixe, à pas variable, ou sans fin. En mode diagnostic, le
% simulateur note chaque bloc qu'il calcule.
function [T, J, instants] = derouler(c, config, variable, solveur, tDebut, tFinal, pas, ...
                                     sortie, nomModele, diagnostic)
    [T, depart] = amorcer(c, config, sortie, diagnostic);
    if variable
        reglages = reglagesVariables(config, nomModele);
        debut = tDebut;
        if ~isempty(depart)
            debut = depart.t;
        end
        J = matlibre_sl_executer('simulerVariable', T, debut, tFinal, solveur, ...
                                 reglages, sortie);
        instants = J.temps;
    elseif isinf(tFinal)
        [instants, J] = sansFin(T, tDebut, pas, solveur, depart);
    else
        instants = tDebut:pas:tFinal;
        if isempty(depart)
            J = matlibre_sl_executer('simuler', T, instants, solveur);
        else
            instants = instants(depart.i0 + 1:end);
            J = matlibre_sl_executer('simuler', T, instants, solveur, depart.reprise);
        end
        instants = instants(1:J.dernier);
    end
end

% Le simulateur prêt à partir : les diagnostics que règle CONFIG, et l'état
% de fonctionnement d'où l'on reprend, s'il y en a un.
function [T, depart] = amorcer(c, config, sortie, diagnostic)
    T = matlibre_sl_executer('preparer', c);
    T.diagnostic = diagnostic;
    T.reglagesSolveur = struct('ExtrapolationOrder', config.ExtrapolationOrder, ...
                               'NumberNewtonIterations', config.NumberNewtonIterations, ...
                               'MaxOrder', config.MaxOrder);
    % Les diagnostics des données : 0 rien, 1 un avertissement par bloc et
    % par simulation, 2 une erreur.
    niveaux = {'none', 'warning', 'error'};
    T.niveaux = struct('repli', find(strcmp(niveaux, config.IntegerOverflowMsg)) - 1, ...
                       'saturation', find(strcmp(niveaux, config.IntegerSaturationMsg)) - 1, ...
                       'infini', find(strcmp(niveaux, config.SignalInfNanChecking)) - 1, ...
                       'plage', find(strcmp(niveaux, config.SignalRangeChecking)) - 1, ...
                       'singuliere', find(strcmp(niveaux, config.CheckMatrixSingularityMsg)) - 1);
    T.alertes = containers.Map('KeyType', 'char', 'ValueType', 'logical');
    % la reprise d'un état de fonctionnement : les diagrammes et les
    % sous-systèmes itérés retrouvent le leur
    depart = [];
    if isfield(sortie, 'depart')
        depart = sortie.depart;
        versCarte(depart.graphes, T.graphes);
        versCarte(depart.iterateurs, T.iterateurs);
        % la mémoire persistante des blocs MATLAB Function, que la
        % compilation vient de remettre à zéro ; à l'instant de la reprise,
        % ils ne calculent pas une seconde fois
        for q = 1:size(depart.persistantes, 2)
            matlibre_persistantes(depart.persistantes{1, q}, depart.persistantes{2, q});
        end
        T.tReprise = depart.t;
    end
end

% L'état de fonctionnement que donne InitialState, s'il en est un — [] pour
% un vecteur d'états continus. Il doit venir de ce modèle, porter un état,
% et laisser du temps à simuler après son instant.
function op = etatDeFonctionnement(v, nomModele, tDebut, tFinal)
    op = [];
    if ischar(v) || isstring(v)
        nom = strtrim(char(v));
        % un nom de variable de l'espace de travail qui porte l'état
        if ~isvarname(nom) || evalin('base', sprintf('exist(''%s'', ''var'')', nom)) ~= 1
            return   % une expression numérique : ETATINITIAL la lit
        end
        v = evalin('base', nom);
    end
    if ~isa(v, 'Simulink.op.ModelOperatingPoint')
        return
    end
    op = v;
    if ~isstruct(op.Etat) || ~isfield(op.Etat, 'V')
        error('Simulink:SimInput:InvalidOperatingPoint', ...
              ['The operating point given to ''%s'' is empty: it comes from SIM, ' ...
               'with SaveFinalState and SaveOperatingPoint set to ''on''.'], nomModele);
    end
    if ~strcmp(op.modelName, nomModele)
        error('Simulink:SimInput:OperatingPointModelMismatch', ...
              ['The operating point was saved from model ''%s'': it cannot be ' ...
               'loaded into ''%s''.'], op.modelName, nomModele);
    end
    if tDebut ~= 0 && abs(tDebut - op.snapshotTime) > 1e-9 * max(1, abs(op.snapshotTime))
        error('Simulink:SimInput:OperatingPointStartTime', ...
              ['The simulation of ''%s'' restarts at the time of its operating ' ...
               'point, t = %g: StartTime (%g) cannot set another one.'], ...
              nomModele, op.snapshotTime, tDebut);
    end
    if ~(tFinal > op.snapshotTime + 1e-9 * max(1, abs(op.snapshotTime)))
        error('Simulink:SimInput:OperatingPointStopTime', ...
              ['The simulation of ''%s'' restarts at t = %g, the time of its operating ' ...
               'point: StopTime (%g) must come after it.'], nomModele, ...
              op.snapshotTime, tFinal);
    end
end

% Ce que la reprise lit, vérifié contre le modèle compilé : les mêmes
% blocs, dans le même ordre, avec autant d'états ; à pas fixe, l'instant
% de l'état doit tomber sur un pas, compté depuis le début d'origine.
function d = preparerReprise(op, c, variable, tDebut, pas)
    E = op.Etat;
    signature = signatureDe(c);
    if ~isequal(signature.chemins, E.signature.chemins) || ...
       ~isequal(signature.types, E.signature.types)
        n = min(numel(signature.chemins), numel(E.signature.chemins));
        k = find(~strcmp(signature.chemins(1:n), E.signature.chemins(1:n)) | ...
                 ~strcmp(signature.types(1:n), E.signature.types(1:n)), 1);
        if isempty(k)
            k = n + 1;
        end
        if k <= numel(signature.chemins)
            qui = signature.chemins{k};
        else
            qui = E.signature.chemins{k};
        end
        error('Simulink:SimInput:OperatingPointModelMismatch', ...
              ['The operating point no longer matches model ''%s'': its blocks have ' ...
               'changed since it was saved, starting with ''%s''.'], c.nom, qui);
    end
    genres = {'fixe', 'variable'};
    if E.variable ~= variable
        error('Simulink:SimInput:OperatingPointSolver', ...
              ['The operating point of ''%s'' was saved with a %s-step solver: it must be ' ...
               'restored ' ...
               'with a %s-step solver.'], c.nom, genres{E.variable + 1}, ...
              genres{E.variable + 1});
    end
    if ~variable && abs(E.pas - pas) > 1e-12 * max(1, abs(pas))
        error('Simulink:SimInput:OperatingPointStep', ...
              ['The operating point of ''%s'' was saved at fixed step size %g: it must be ' ...
               'restored at that step size, not %g.'], c.nom, E.pas, pas);
    end
    if ~isequal(signature.tailles, E.signature.tailles)
        error('Simulink:SimInput:OperatingPointModelMismatch', ...
              ['The operating point no longer matches model ''%s'': its blocks no ' ...
               'longer have as many states or signals as then.'], c.nom);
    end
    d = struct('t', op.snapshotTime, 'i0', 0, 'graphes', {E.graphes}, ...
               'iterateurs', {E.iterateurs}, 'persistantes', {cell(2, 0)});
    if isfield(E, 'persistantes')
        d.persistantes = E.persistantes;
    end
    if ~variable
        i0 = round((op.snapshotTime - tDebut) / pas);
        if abs(tDebut + i0 * pas - op.snapshotTime) > 1e-9 * max(1, abs(op.snapshotTime))
            error('Simulink:SimInput:OperatingPointStep', ...
                  ['The operating point of ''%s'' was saved at t = %g, which is ' ...
                   'not a step of the fixed-step solver (%g from t = %g).'], c.nom, ...
                  op.snapshotTime, pas, tDebut);
        end
        d.i0 = i0;
    end
    d.reprise = struct('V', E.V, 'Z', E.Z, 'x', E.x, 'i0', d.i0, 'avancer', false, ...
                       'premier', false);
    d.reprise.tampons = containers.Map('KeyType', 'double', 'ValueType', 'any');
    versCarte(E.tampons, d.reprise.tampons);
end

% L'état de fonctionnement au dernier instant : ce que les blocs tiennent
% — états continus et discrets, sorties —, les tampons des retards,
% l'état des diagrammes et des sous-systèmes itérés, copiés pour qu'une
% reprise ne touche pas à ceux d'une autre.
function op = prendreEtat(c, T, J, instants, tDebut, pas, variable)
    tampons = {{}, {}};
    if isfield(J, 'tampons') && isa(J.tampons, 'containers.Map')
        tampons = versCellules(J.tampons);
    end
    etat = struct('V', J.V, 'Z', J.Z, 'x', J.x, 'tampons', {tampons}, ...
                  'graphes', {versCellules(T.graphes)}, ...
                  'iterateurs', {versCellules(T.iterateurs)}, ...
                  'persistantes', {persistantesDuModele(T)}, ...
                  'signature', signatureDe(c), 'variable', variable, 'pas', pas);
    fin = instants(end);
    if isfield(J, 't')
        fin = J.t;   % à pas variable, le dernier instant n'est pas toujours relevé
    end
    op = Simulink.op.ModelOperatingPoint(c.nom, fin, tDebut, etat);
end

% La mémoire persistante des blocs MATLAB Function du modèle — ceux des
% sous-systèmes itérés compris —, fonction par fonction : une cellule 2 x n,
% le nom de la fonction, puis ses variables (MATLIBRE_PERSISTANTES).
function L = persistantesDuModele(T)
    L = cell(2, 0);
    noms = fonctionsDuModele(T);
    for q = 1:numel(noms)
        L(:, end + 1) = {noms{q}; matlibre_persistantes(noms{q})}; %#ok<AGROW>
    end
end

function noms = fonctionsDuModele(T)
    noms = {};
    for k = 1:numel(T.types)
        switch T.types{k}
            case 'matlabfunction'
                if isa(T.objets{k}, 'function_handle')
                    noms{end + 1} = regexprep(func2str(T.objets{k}), '^@', ''); %#ok<AGROW>
                end
            case 'iterateur'
                if isstruct(T.objets{k}) && isfield(T.objets{k}, 'T')
                    noms = [noms, fonctionsDuModele(T.objets{k}.T)]; %#ok<AGROW>
                end
        end
    end
    noms = unique(noms);
end

function s = signatureDe(c)
    s = struct('chemins', {c.chemins}, 'types', {c.types}, ...
               'tailles', [c.nV, 1 + sum(cellfun(@numel, c.z0)), numel(c.x0)]);
end

% Une carte, en deux listes : ses clés et ses valeurs.
function L = versCellules(carte)
    L = {keys(carte), values(carte)};
end

function versCarte(L, carte)
    for q = 1:numel(L{1})
        carte(L{1}{q}) = L{2}{q};
    end
end

% Une erreur imprévue pendant la simulation — presque toujours la valeur
% d'un paramètre que le bloc ne sait pas employer. Elle ne dit pas quel
% bloc calculait : on rejoue la simulation en mode diagnostic, qui le
% note, pour rendre l'erreur de Simulink qui le nomme. Si le rejeu passe,
% l'erreur n'était pas celle d'un bloc : elle reste telle quelle.
function err = localiser(err, deroulement)
    matlibre_sl_executer('encours', 0);
    echoue = false;
    try
        derouler(deroulement{:}, true);
    catch
        echoue = true;
    end
    k = matlibre_sl_executer('encours');
    c = deroulement{1};
    if echoue && k >= 1 && k <= c.n
        err = matlibre_sl_fautif(err, c.types{k}, c.p{k}, c.chemins{k});
    end
end

% Les arguments après le modèle : la forme ancienne (instant final, pas
% ou options), ou les réglages par nom. Ils l'emportent sur ceux du
% modèle, qu'ils ne changent pas. IMPOSES porte les instants donnés un à
% un, au-delà de deux : à pas variable, ce sont les seuls relevés — sauf
% si l'option OutputPoints de SIMSET vaut 'all' (TOUSLESPAS).
function [config, imposes, externe, tousLesPas] = lireArguments(config, args)
    imposes = [];
    externe = [];
    tousLesPas = false;
    if isempty(args)
        return
    end
    if ischar(args{1}) || isstring(args{1})
        if mod(numel(args), 2) ~= 0
            error('Simulink:Commands:SimArguments', ...
                  'Parameters must be name-value pairs.');
        end
        for k = 1:2:numel(args)
            config = poser(config, args{k}, args{k + 1});
        end
        return
    end
    if isstruct(args{1}) && ~isfield(args{1}, 'FixedStep')
        champs = fieldnames(args{1});
        for k = 1:numel(champs)
            config = poser(config, champs{k}, args{1}.(champs{k}));
        end
        return
    end
    intervalle = args{1};
    if ~isempty(intervalle)
        intervalle = double(intervalle(:)).';
        if isscalar(intervalle)
            config.StopTime = intervalle;
        else
            ecarts = diff(intervalle);
            if any(ecarts <= 0)
                error('Simulink:SolverConfig:TimeSpanNotIncreasing', ...
                      'Times must be strictly increasing.');
            end
            config.StartTime = intervalle(1);
            config.StopTime = intervalle(end);
            % Deux bornes ne disent rien du pas ; au-delà, c'est l'écart qui
            % le donne — sauf si un troisième argument le dit.
            if numel(intervalle) > 2 && numel(args) < 2
                config.FixedStep = ecarts(1);
            end
            if numel(intervalle) > 2
                imposes = intervalle;
            end
        end
    end
    if numel(args) >= 2 && ~isempty(args{2})
        troisieme = args{2};
        if isstruct(troisieme)
            demande = simget(troisieme, 'Solver');
            if ~isempty(demande)
                config = poser(config, 'Solver', demande);
            end
            for nom = {'FixedStep', 'RelTol', 'AbsTol', 'MaxStep', 'MinStep', 'InitialStep', ...
                       'MaxOrder'}
                choisi = simget(troisieme, nom{1});
                if ~isempty(choisi)
                    config = poser(config, nom{1}, choisi);
                end
            end
            % Un pas donné par SIMSET vaut demande de pas fixe, comme le
            % troisième argument numérique.
            if isempty(demande) && ~isempty(simget(troisieme, 'FixedStep')) ...
               && strcmpi(config.Solver, 'VariableStepAuto')
                config = poser(config, 'Solver', 'FixedStepAuto');
            end
            for nom = {'Refine', 'Decimation', 'SaveFormat', 'ExtrapolationOrder', ...
                       'NumberNewtonIterations'}
                choisi = simget(troisieme, nom{1});
                if ~isempty(choisi)
                    config = poser(config, nom{1}, choisi);
                end
            end
            limite = simget(troisieme, 'MaxDataPoints');
            if ~isempty(limite)
                config.LimitDataPoints = 'off';   % zéro : tous les instants
                if limite > 0
                    config = poser(config, 'MaxDataPoints', limite);
                    config.LimitDataPoints = 'on';
                end
            end
            points = simget(troisieme, 'OutputPoints');
            if ~isempty(points)
                tousLesPas = strcmpi(char(points), 'all');
            end
            etat = simget(troisieme, 'InitialState');
            if ~isempty(etat)
                config = poser(config, 'InitialState', etat);
                config.LoadInitialState = 'on';
            end
            nomFinal = simget(troisieme, 'FinalStateName');
            if ~isempty(nomFinal)
                config = poser(config, 'FinalStateName', nomFinal);
                config.SaveFinalState = 'on';
            end
            detection = simget(troisieme, 'ZeroCross');
            if ~isempty(detection)
                if strcmpi(char(detection), 'off')
                    config.ZeroCrossControl = 'DisableAll';
                else
                    config.ZeroCrossControl = 'UseLocalSettings';
                end
            end
        else
            if ~(isnumeric(troisieme) && isscalar(troisieme) && troisieme > 0)
                error('Simulink:SolverConfig:InvalidFixedStep', ['The step size must be a ' ...
                                                                 'strictly positive number.']);
            end
            config.FixedStep = double(troisieme);
            % Un pas imposé demande le pas fixe : le modèle resté sur le
            % solveur automatique à pas variable prend son pendant à pas
            % fixe (FixedStepAuto : ode3, ou le discret sans état continu).
            % Un solveur choisi n'est pas changé.
            if strcmpi(config.Solver, 'VariableStepAuto')
                config = poser(config, 'Solver', 'FixedStepAuto');
            end
        end
    end
    if numel(args) >= 3
        externe = args{3};
    end
    if numel(args) >= 4
        error('Simulink:Commands:SimArguments', ...
              'SIM(MODEL,TIMESPAN,OPTIONS,INPUTS) takes at most four arguments.');
    end
end

function config = poser(config, nom, valeur)
    canon = matlibre_sl_config('nom', nom);
    if isempty(canon)
        error('Simulink:Commands:ParamUnknown', ...
              ['''%s'' is not a simulation parameter MatLibre supports; ' ...
               'the parameters are: %s.'], char(nom), ...
              strjoin(fieldnames(matlibre_sl_config('defauts')).', ', '));
    end
    config.(canon) = matlibre_sl_config('valider', canon, valeur);
    if strcmp(canon, 'SaveFormat')
        config.formatDonne = true;   % demandé, et non le réglage par défaut
    end
    % Le solveur et son type vont ensemble, comme sur le modèle.
    if strcmp(canon, 'Solver')
        config.SolverType = matlibre_sl_config('type', config.Solver);
    elseif strcmp(canon, 'SolverType') && ...
           ~strcmp(matlibre_sl_config('type', config.Solver), config.SolverType)
        config.Solver = matlibre_sl_config('automatique', config.SolverType);
    end
end

% Les réglages du pas variable, évalués et vérifiés : un nombre, ou
% 'auto' là où Simulink l'admet.
function r = reglagesVariables(config, nomModele)
    r = struct();
    for nom = {'RelTol', 'AbsTol', 'MaxStep', 'MinStep', 'InitialStep'}
        v = config.(nom{1});
        if ~(ischar(v) && strcmpi(v, 'auto'))
            v = nombre(v, nomModele, nom{1});
            if ~isscalar(v) || ~isreal(v) || isnan(v) || v < 0 || ...
               (v == 0 && ~strcmp(nom{1}, 'MinStep')) || ...
               (isinf(v) && ~strcmp(nom{1}, 'MaxStep'))
                error('Simulink:Config:InvalidValue', ...
                      ['Parameter %s of model ''%s'' is %s: it must be a strictly ' ...
                       'positive number, or ''auto''.'], nom{1}, nomModele, mat2str(v));
            end
        elseif strcmp(nom{1}, 'RelTol')
            v = 1e-3;
        end
        r.(nom{1}) = v;
    end
    if r.RelTol < 100 * eps
        error('Simulink:Config:InvalidValue', ...
              ['The relative tolerance %g of model ''%s'' is too small for the ' ...
               'floating-point precision: use a value above %g.'], r.RelTol, ...
              nomModele, 100 * eps);
    end
    r.MaxOrder = config.MaxOrder;
    r.MinStepSizeMsg = char(config.MinStepSizeMsg);
    r.MaxConsecutiveMinStep = double(config.MaxConsecutiveMinStep);
    r.MaxConsecutiveZCs = double(config.MaxConsecutiveZCs);
    r.MaxConsecutiveZCsMsg = char(config.MaxConsecutiveZCsMsg);
    r.ZeroCrossAlgorithm = char(config.ZeroCrossAlgorithm);
    r.ZcThreshold = config.ZcThreshold;
    if ~(ischar(r.ZcThreshold) && strcmpi(r.ZcThreshold, 'auto'))
        r.ZcThreshold = nombre(r.ZcThreshold, nomModele, 'ZcThreshold');
        if ~(isscalar(r.ZcThreshold) && isreal(r.ZcThreshold) && r.ZcThreshold >= 0 && ...
             isfinite(r.ZcThreshold))
            error('Simulink:Config:InvalidValue', ...
                  ['ZcThreshold of model ''%s'' must be a positive number, or ' ...
                   '''auto''.'], nomModele);
        end
    end
    r.AutoScaleAbsTol = char(config.AutoScaleAbsTol);
    r.ConsecutiveZCsStepRelTol = nombre(config.ConsecutiveZCsStepRelTol, nomModele, ...
                                        'ConsecutiveZCsStepRelTol');
    if ~(isscalar(r.ConsecutiveZCsStepRelTol) && isreal(r.ConsecutiveZCsStepRelTol) && ...
         r.ConsecutiveZCsStepRelTol >= 0 && isfinite(r.ConsecutiveZCsStepRelTol))
        error('Simulink:Config:InvalidValue', ...
              ['ConsecutiveZCsStepRelTol of model ''%s'' must be a positive number: ' ...
               'the time tolerance of consecutive zero crossings.'], nomModele);
    end
    if ~ischar(r.MinStep) && ~ischar(r.MaxStep) && r.MinStep > r.MaxStep
        error('Simulink:Config:InvalidValue', ...
              ['The minimum step size %g of model ''%s'' exceeds its maximum step size %g.'], ...
              r.MinStep, nomModele, r.MaxStep);
    end
end

% L'état de départ que donne InitialState : les états continus, dans
% l'ordre des colonnes de xout — l'état final d'une simulation précédente
% s'y reprend tel quel.
% Une structure de GETSTATESTRUCT les donne bloc par bloc, états discrets
% compris ; un état qu'elle ne nomme pas garde sa valeur.
function [x, c] = etatInitial(v, c, nomModele)
    if ischar(v) || isstring(v)
        v = matlibre_sl_expression(char(v), nomModele, 'InitialState', 'libre');
    end
    if isstruct(v) && isfield(v, 'signals')
        [x, c] = etatStructure(v.signals, c, nomModele);
        return
    end
    if ~(isnumeric(v) || islogical(v)) || ~(isvector(v) || isempty(v))
        error('Simulink:SimInput:InvalidInitialState', ...
              ['The initial state of model ''%s'' must be a vector: its continuous states, ' ...
               'in the order of the columns of xout.'], nomModele);
    end
    x = double(v(:));
    if numel(x) ~= numel(c.x0)
        error('Simulink:SimInput:InitialStateDimensions', ...
              ['The initial state of model ''%s'' has %d value(s), and the model has %d ' ...
               'continuous state(s), in the order of the columns of xout.'], nomModele, ...
              numel(x), numel(c.x0));
    end
end

function [x, c] = etatStructure(signaux, c, nomModele)
    x = double(c.x0(:));
    T = matlibre_sl_executer('preparer', c);
    T.blocsSortie = [];
    D = matlibre_sl_fonctionnement('decrireCompile', T, c);
    for s = reshape(signaux, 1, [])
        memes = strcmp({D.etats.Block}, s.blockName);
        if isfield(s, 'stateName')
            memes = memes & strcmp({D.etats.StateName}, s.stateName);
        end
        e = D.etats(memes);
        if numel(e) ~= 1 || size(s.values, 2) ~= numel(e.rangs)
            error('Simulink:SimInput:InvalidInitialState', ...
                  ['The initial state structure of model ''%s'' does not match its blocks: ' ...
                   'see block ''%s''.'], nomModele, s.blockName);
        end
        v = double(s.values(end, :));
        if strcmp(e.SampleType, 'CSTATE')
            x(e.rangs) = v;
        else
            place = D.rangsZ(e.rangs - D.nc);
            k = find(strcmp(T.chemins, e.Block), 1);
            c.z0{k}(place - T.zA(k) + 1) = v;
        end
    end
end

% Un réglage numérique peut être une expression de l'espace de travail,
% comme un paramètre de bloc.
function v = nombre(v, modele, nom)
    if ischar(v) || isstring(v)
        v = matlibre_sl_expression(char(v), modele, nom);
    end
    v = double(v);
end

% Une simulation sans instant final : elle avance par tranches jusqu'à ce
% qu'un bloc Stop Simulation l'arrête.
function [instants, J] = sansFin(T, tDebut, pas, solveur, depart)
    tranche = 4096;
    releve = zeros(numel(T.journal), 0);
    etats = zeros(numel(T.x0), 0);
    memoires = zeros(1 + numel(T.journalZ), 0);
    vinit = [];
    reprise = [];
    fait = 0;
    if nargin >= 5 && ~isempty(depart)
        % la reprise d'un état de fonctionnement, à son pas
        fait = depart.i0;
        reprise = depart.reprise;
        reprise.avancer = true;
    end
    debut = fait;
    while true
        morceau = tDebut + (fait + (0:tranche - 1)) * pas;
        if isempty(reprise)
            reprise = struct('V', T.V0, 'Z', T.Z0, 'x', T.xDepart, 'i0', 0, 'avancer', true);
            reprise.premier = true;
        end
        J = matlibre_sl_executer('simuler', T, morceau, solveur, reprise);
        if ~isempty(J.Vinit)
            vinit = J.Vinit;
        end
        releve = [releve, J.releve]; %#ok<AGROW>
        etats = [etats, J.etats]; %#ok<AGROW>
        memoires = [memoires, J.memoires]; %#ok<AGROW>
        if J.arret
            instants = tDebut + (debut:fait + J.dernier - 1) * pas;
            break
        end
        fait = fait + tranche;
        reprise = struct('V', J.V, 'Z', J.Z, 'x', J.x, 'i0', fait, 'avancer', true);
        reprise.tampons = J.tampons;
    end
    J.releve = releve;
    J.etats = etats;
    J.memoires = memoires;
    J.Vinit = vinit;
    J.dernier = size(releve, 2);
end

% Le résultat, sous les formes que Simulink journalise.
function resultat = assembler(c, T, J, instants)
    N = numel(instants);
    resultat = struct();
    resultat.temps = instants;
    resultat.signaux = struct();
    parBloc = cell(1, c.n);
    dimsBloc = cell(1, c.n);
    variables = cell(1, c.n);   % les signaux de taille variable
    for q = 1:numel(T.releves)
        R = T.releves(q);
        tailles = [];
        if isempty(R.tailles)
            donnees = forme(J.releve(R.lignes, :), R.dims, N);
        else
            [donnees, tailles] = matlibre_sl_taille('journal', J.releve, R, 1:N, ...
                                                    horsDataset(typeReleve(c, R)));
        end
        nom = nomValide(c.noms{R.bloc});
        if R.port > 1
            nom = sprintf('%s_port%d', nom, R.port);
        end
        resultat.signaux.(nom) = donnees;
        if R.port == 1
            parBloc{R.bloc} = donnees;
            dimsBloc{R.bloc} = R.dims;
            if ~isempty(R.tailles)
                variables{R.bloc} = struct('releve', R, 'tailles', tailles);
            end
        end
    end
    % La forme « structure with time » de Simulink : c'est celle que lisent
    % les scripts écrits pour lui, avec res.time et res.signals(k).values.
    resultat.time = instants;
    signals = struct('values', {}, 'dimensions', {}, 'label', {}, 'blockName', {});
    for k = 1:c.n
        valeurs = parBloc{k};
        d = dimsBloc{k};
        if isempty(valeurs)
            valeurs = zeros(N, 1);
            d = [1 1];
        end
        signals(k).values = valeurs;
        signals(k).dimensions = dimensionsSimulink(d);
        signals(k).label = c.noms{k};
        signals(k).blockName = c.noms{k};
        if ~isempty(variables{k}) && ~isempty(variables{k}.tailles)
            signals(k).valueDimensions = variables{k}.tailles;
        end
    end
    resultat.signals = signals;
    resultat.blockName = c.nom;
    resultat.tout = instants;
    resultat.xout = J.etats.';
    yout = zeros(N, 0);
    sorties = find(strcmp(c.types, 'outport'));
    rangs = zeros(size(sorties));
    for i = 1:numel(sorties)
        rangs(i) = double(c.p{sorties(i)}.Port);
    end
    [~, ordre] = sort(rangs);
    typesSorties = zeros(1, numel(sorties));
    for k = sorties(ordre)
        valeurs = parBloc{k};
        d = dimsBloc{k};
        if numel(d) >= 2 && d(1) > 1 && d(2) > 1
            % une matrice est relevée m x n x N : une ligne par instant,
            % ses éléments colonne après colonne
            valeurs = reshape(valeurs, d(1) * d(2), N).';
        end
        yout = [yout, reshape(valeurs, N, [])]; %#ok<AGROW>
    end
    for i = 1:numel(sorties)
        source = c.entrees{sorties(i)}(1);
        typesSorties(i) = 2;
        if source > 0
            typesSorties(i) = c.typePort(source);
        end
    end
    % des sorties toutes d'un même type rendent yout de ce type
    if ~isempty(typesSorties) && all(typesSorties == typesSorties(1)) && ...
       horsDataset(typesSorties(1)) > 2
        yout = matlibre_sl_types('convertir', typesSorties(1), yout);
    end
    resultat.yout = yout;
    % La forme de yout que demande SaveFormat : la matrice, une structure
    % par sortie, ou un Dataset de timeseries.
    format = 'Array';
    if isstruct(c.config) && isfield(c.config, 'SaveFormat')
        format = char(c.config.SaveFormat);
    end
    if ~strcmp(format, 'Array')
        resultat.yout = youtForme(c, parBloc, dimsBloc, sorties(ordre), ...
                                  typesSorties(ordre), instants, format, variables, J);
    elseif isfield(c, 'formatDonne') && c.formatDonne && ...
           ~all(cellfun(@isempty, variables(sorties)))
        fautif = sorties(find(~cellfun(@isempty, variables(sorties)), 1));
        refuserTableau(c, fautif, 'SaveFormat of the model');
    end
end

% « Array format logging does not support variable-size signals. »
function refuserTableau(c, k, reglage)
    error('Simulink:Logging:VariableSizeArray', ...
          ['The signal of ''%s'' has a variable size, which the Array format cannot log: set ' ...
           '%s to ''Dataset'', ''Structure'' or ''StructureWithTime''.'], c.chemins{k}, reglage);
end

function type = typeReleve(c, R)
    if R.entree
        type = c.typePort(c.entrees{R.bloc}(R.port));
    else
        type = c.typePort(c.portDebut(R.bloc) + R.port - 1);
    end
end

% Hors du format Dataset, une virgule fixe se relève en double : « If you set
% the Save format parameter to a value other than Dataset, fixed-point data
% is logged as double. »
function type = horsDataset(type)
    if type > 100 && type <= 200
        type = 2;
    end
end

function y = youtForme(c, parBloc, dimsBloc, sorties, typesSorties, instants, format, ...
                       variables, J)
    N = numel(instants);
    if strcmp(format, 'Dataset')
        y = Simulink.SimulationData.Dataset;
        for i = 1:numel(sorties)
            k = sorties(i);
            valeurs = parBloc{k};
            if isempty(valeurs)
                valeurs = zeros(N, 1);
            end
            if typesSorties(i) > 2 && isempty(variables{k})
                valeurs = matlibre_sl_types('convertir', typesSorties(i), valeurs);
            end
            s = Simulink.SimulationData.Signal;
            s.Name = c.noms{k};
            s.BlockPath = c.chemins{k};
            s.PortType = 'inport';
            s.PortIndex = 1;
            if isempty(variables{k})
                s.Values = timeseries(valeurs, instants, 'Name', c.noms{k});
            else
                R = variables{k}.releve;
                s.Values = matlibre_sl_taille('serie', J.releve, R, 1:N, instants, ...
                                              typeReleve(c, R), c.noms{k});
            end
            y = addElement(y, s);
        end
        return
    end
    signaux = struct('values', {}, 'dimensions', {}, 'label', {}, 'blockName', {});
    for i = 1:numel(sorties)
        k = sorties(i);
        valeurs = parBloc{k};
        d = dimsBloc{k};
        if isempty(valeurs)
            valeurs = zeros(N, 1);
            d = [1 1];
        end
        % chaque signal garde son type : un booléen, un entier
        if horsDataset(typesSorties(i)) > 2
            valeurs = matlibre_sl_types('convertir', typesSorties(i), valeurs);
        end
        signaux(i).values = valeurs;
        signaux(i).dimensions = dimensionsSimulink(d);
        signaux(i).label = '';
        signaux(i).blockName = c.chemins{k};
        if ~isempty(variables{k}) && ~isempty(variables{k}.tailles)
            signaux(i).valueDimensions = variables{k}.tailles;
        end
    end
    temps = [];
    if strcmp(format, 'StructureWithTime')
        temps = instants;
    end
    y = struct('time', temps, 'signals', signaux);
end

% Un relevé mis à la forme de Simulink : N x 1 pour un scalaire, N x w
% pour un vecteur, m x n x N pour une matrice.
function donnees = forme(brut, dims, N)
    if numel(dims) >= 2 && dims(1) > 1 && dims(2) > 1
        donnees = reshape(brut, dims(1), dims(2), N);
    else
        donnees = brut.';
    end
end

function d = dimensionsSimulink(dims)
    if prod(dims) == 1
        d = 1;
    elseif dims(1) > 1 && dims(2) > 1
        d = dims(1:2);
    else
        d = prod(dims);
    end
end

% Les blocs « vers l'espace de travail » y déposent leur signal, comme
% dans Simulink : la variable est écrite dans l'espace de base, d'où le
% reste du programme la lira. C'est fait en dernier, pour qu'une
% simulation interrompue par une erreur ne laisse pas une variable à
% moitié remplie.
function resultat = deposer(c, T, J, instantsTout, resultat)
    for q = 1:numel(T.releves)
        R = T.releves(q);
        if strcmp(c.types{R.bloc}, 'tofile') && R.port == 1
            ecrireFichier(c.p{R.bloc}, c.chemins{R.bloc}, instantsTout, J.releve(R.lignes, :));
            continue
        end
        if ~strcmp(c.types{R.bloc}, 'toworkspace') || R.port ~= 1
            continue
        end
        p = c.p{R.bloc};
        tailles = [];
        brut = J.releve(R.lignes, :);
        instants = instantsTout;
        if isfield(c, 'evenement') && ~isempty(c.evenement{R.bloc})
            % un To Workspace d'une fonction d'événement : la valeur de sa
            % passe, à son instant — le premier ou le dernier
            V = [];
            if strcmp(c.evenement{R.bloc}, 'Initialize') && isfield(J, 'Vinit')
                V = J.Vinit;
                instants = instantsTout(1);
            elseif strcmp(c.evenement{R.bloc}, 'Terminate') && isfield(J, 'Vterm')
                V = J.Vterm;
                instants = instantsTout(end);
            end
            if isempty(V)
                brut = zeros(numel(R.lignes), 0);
                instants = instantsTout(1:0);
            else
                brut = V(T.journal(R.lignes));
            end
        end
        if isempty(R.tailles)
            donnees = forme(brut, R.dims, numel(instants));
        elseif strcmp(p.SaveFormat, 'Array')
            refuserTableau(c, R.bloc, 'its SaveFormat');
        else
            [donnees, tailles] = matlibre_sl_taille('journal', J.releve, R, ...
                                                    1:numel(instantsTout), typeReleve(c, R));
        end
        % la variable a la classe du signal : int8, single, logical...
        source = c.entrees{R.bloc}(1);
        if source > 0 && c.typePort(source) > 2
            donnees = matlibre_sl_types('convertir', c.typePort(source), donnees);
        end
        switch p.SaveFormat
            case 'Array'
                valeur = donnees;
            case 'Timeseries'
                valeur = timeseries(donnees, instants, 'Name', char(p.VariableName));
            otherwise
                temps = instants;
                if strcmp(p.SaveFormat, 'Structure')
                    temps = [];
                end
                valeur = struct('time', temps, ...
                                'signals', struct('values', donnees, ...
                                                  'dimensions', dimensionsSimulink(R.dims), ...
                                                  'label', '', ...
                                                  'blockName', c.chemins{R.bloc}), ...
                                'blockName', c.chemins{R.bloc});
                if ~isempty(tailles)
                    valeur.signals.valueDimensions = tailles;
                end
        end
        assignin('base', char(p.VariableName), valeur);
        % et dans le résultat, sous le même nom, comme Simulink le range
        % dans sa sortie de simulation
        if isvarname(char(p.VariableName)) && ~isfield(resultat, char(p.VariableName))
            resultat.(char(p.VariableName)) = valeur;
        end
    end
end

% Les Scope dont DataLogging vaut 'on' journalisent leurs entrées, comme
% dans Simulink : dans la variable DataLoggingVariableName ('ScopeData') de
% l'espace de travail de base, et dans le résultat sous ce nom ; un
% Dataset — un élément par entrée —, une structure avec ou sans le temps,
% ou une matrice [t, u1, u2...]. Aux seuls instants de sa période s'il en
% a une, un sur DataLoggingDecimation si DataLoggingDecimateData le
% demande, les DataLoggingMaxPoints derniers si DataLoggingLimitDataPoints.
function resultat = oscilloscopes(c, T, J, instants, resultat)
    for k = find(strcmp(c.types, 'scope'))
        p = c.p{k};
        if ~strcmp(p.DataLogging, 'on')
            continue
        end
        N = numel(instants);
        garde = 1:N;
        if c.cadence(k) > 0 && isfinite(c.cadence(k))
            phase = (instants - c.decalage(k)) / c.cadence(k);
            garde = find(abs(phase - round(phase)) < 1e-9 * max(1, abs(phase)) & ...
                         instants >= c.decalage(k) - 1e-12).';
        end
        if strcmp(p.DataLoggingDecimateData, 'on')
            garde = garde(1:max(1, round(double(p.DataLoggingDecimation))):end);
        end
        if strcmp(p.DataLoggingLimitDataPoints, 'on') && ...
           numel(garde) > double(p.DataLoggingMaxPoints)
            garde = garde(end - double(p.DataLoggingMaxPoints) + 1:end);
        end
        temps = instants(garde);
        entrees = {};
        dims = {};
        tailles = {};
        lus = {};
        for q = 1:numel(T.releves)
            R = T.releves(q);
            if R.bloc ~= k
                continue
            end
            tailles{R.port} = []; %#ok<AGROW>
            lus{R.port} = R; %#ok<AGROW>
            if isempty(R.tailles)
                v = forme(J.releve(R.lignes, garde), R.dims, numel(garde));
            else
                [v, tailles{R.port}] = matlibre_sl_taille('journal', J.releve, R, garde, ...
                                                          typeReleve(c, R)); %#ok<AGROW>
            end
            source = 0;
            if R.port <= numel(c.entrees{k})
                source = c.entrees{k}(R.port);
            end
            if source > 0 && c.typePort(source) > 2
                v = matlibre_sl_types('convertir', c.typePort(source), v);
            end
            entrees{R.port} = v; %#ok<AGROW>
            dims{R.port} = R.dims; %#ok<AGROW>
        end
        switch p.DataLoggingSaveFormat
            case 'Dataset'
                valeur = Simulink.SimulationData.Dataset(char(p.DataLoggingVariableName));
                for j = 1:numel(entrees)
                    s = Simulink.SimulationData.Signal;
                    s.Name = '';
                    s.BlockPath = c.chemins{k};
                    s.PortType = 'inport';
                    s.PortIndex = j;
                    if isempty(lus{j}.tailles)
                        s.Values = timeseries(entrees{j}, temps);
                    else
                        s.Values = matlibre_sl_taille('serie', J.releve, lus{j}, garde, temps, ...
                                                      typeReleve(c, lus{j}), '');
                    end
                    valeur = addElement(valeur, s);
                end
            case 'Array'
                valeur = temps;
                for j = 1:numel(entrees)
                    d = dims{j};
                    if ~isempty(lus{j}.tailles)
                        refuserTableau(c, k, 'its DataLoggingSaveFormat');
                    end
                    if numel(d) >= 2 && d(1) > 1 && d(2) > 1
                        error('Simulink:blocks:ScopeArrayMatrix', ...
                              ['Scope ''%s'' logs a matrix as Array on its ' ...
                               'input %d: use Dataset or StructureWithTime.'], ...
                              c.chemins{k}, j);
                    end
                    valeur = [valeur, double(entrees{j})]; %#ok<AGROW>
                end
            otherwise
                signaux = struct('values', {}, 'dimensions', {}, 'label', {}, 'title', {}, ...
                                 'plotStyle', {});
                for j = 1:numel(entrees)
                    signaux(j).values = entrees{j};
                    signaux(j).dimensions = dimensionsSimulink(dims{j});
                    signaux(j).label = '';
                    signaux(j).title = '';
                    signaux(j).plotStyle = zeros(1, prod(dims{j}));
                    if ~isempty(tailles{j})
                        signaux(j).valueDimensions = tailles{j};
                    end
                end
                t = temps;
                if strcmp(p.DataLoggingSaveFormat, 'Structure')
                    t = [];
                end
                valeur = struct('time', t, 'signals', signaux, 'blockName', c.chemins{k});
        end
        nom = char(p.DataLoggingVariableName);
        if ~isvarname(nom)
            error('Simulink:blocks:ScopeLoggingName', ...
                  ['Scope ''%s'' logs to ''%s'', which is not a valid variable ' ...
                   'name.'], c.chemins{k}, nom);
        end
        assignin('base', nom, valeur);
        if ~isfield(resultat, nom)
            resultat.(nom) = valeur;
        end
    end
end

% Les entrées externes, découpées entre les entrées du modèle rangées par
% leur paramètre Port. Une matrice [t, u] donne à chacune autant de
% colonnes que sa largeur ; une structure à temps, un signal par entrée ;
% un texte s'évalue dans l'espace de travail de base, et plusieurs
% variables séparées par des virgules en donnent une par entrée.
function entrees = entreesExternes(modele, donnees, nomModele)
    ports = [];
    largeurs = [];
    for k = 1:numel(modele.blocs)
        b = modele.blocs{k};
        entree = matlibre_sl_catalogue('type', b.type);
        if ~strcmp(entree.type, 'inport')
            continue
        end
        rang = numel(ports) + 1;
        largeur = 1;
        for champ = fieldnames(b.parametres).'
            if strcmpi(champ{1}, 'Port')
                rang = double(b.parametres.(champ{1}));
            elseif strcmpi(champ{1}, 'PortDimensions') && isnumeric(b.parametres.(champ{1})) ...
                   && all(b.parametres.(champ{1}) > 0)
                largeur = prod(double(b.parametres.(champ{1})));
            end
        end
        % une entrée typée par un Simulink.Bus : autant de colonnes que le bus
        % a d'éléments, chacun à sa largeur
        for champ = fieldnames(b.parametres).'
            if strcmpi(champ{1}, 'OutDataTypeStr')
                nomType = matlibre_sl_bus('type', b.parametres.(champ{1}));
                if ~isempty(nomType)
                    chemin = [nomModele '/' char(b.nom)];
                    f = matlibre_sl_bus('forme', matlibre_sl_bus('objet', nomType, chemin), ...
                                        chemin);
                    largeur = sum([f.largeur]);
                end
            end
        end
        ports(end + 1) = rang; %#ok<AGROW>
        largeurs(end + 1) = largeur; %#ok<AGROW>
    end
    [ports, ordre] = sort(ports);
    largeurs = largeurs(ordre);
    n = numel(ports);
    if ischar(donnees) || isstring(donnees)
        noms = decouperNoms(char(donnees));
        valeurs = cell(1, numel(noms));
        for j = 1:numel(noms)
            try
                valeurs{j} = evalin('base', noms{j});
            catch err
                error('Simulink:SimInput:InvalidExpression', ...
                      ['External input ''%s'' of model ''%s'' cannot be evaluated: %s'], ...
                      noms{j}, nomModele, err.message);
            end
        end
        if numel(valeurs) == 1
            donnees = valeurs{1};
        else
            donnees = valeurs;
        end
    end
    entrees = cell(1, n);
    if iscell(donnees)
        % une variable par entrée
        if numel(donnees) ~= n
            error('Simulink:SimInput:NumPortsMismatch', ...
                  'Model ''%s'' has %d input(s), and %d are given.', ...
                  nomModele, n, numel(donnees));
        end
        for j = 1:n
            d = donnees{j};
            if isa(d, 'timeseries')
                [temps, v] = matlibre_sl_serie(d);
            elseif isstruct(d) && isfield(d, 'time') && isfield(d, 'signals')
                temps = double(d.time(:));
                v = double(d.signals(1).values);
                if size(v, 1) ~= numel(temps)
                    v = reshape(v, numel(temps), []);
                end
            elseif isnumeric(d) && ismatrix(d) && size(d, 2) >= 2
                temps = double(d(:, 1));
                v = double(d(:, 2:end));
            else
                error('Simulink:SimInput:InvalidFormat', ...
                      ['External input %d of model ''%s'' must be a matrix [t, u], a ' ...
                       'structure with time, or a timeseries.'], j, nomModele);
            end
            entrees{j} = struct('temps', temps, 'valeurs', v);
            if isstruct(d)
                entrees{j} = enTailleVariable(entrees{j}, d.signals(1), j, nomModele);
            end
        end
        return
    end
    if isa(donnees, 'timeseries')
        % une timeseries : l'unique entrée du modèle
        if n ~= 1
            error('Simulink:SimInput:NumPortsMismatch', ...
                  'Model ''%s'' has %d input(s), and only one timeseries is given.', ...
                  nomModele, n);
        end
        [temps, v] = matlibre_sl_serie(donnees);
        entrees{1} = struct('temps', temps, 'valeurs', v);
        return
    end
    if isstruct(donnees) && isfield(donnees, 'time') && isfield(donnees, 'signals')
        if numel(donnees.signals) ~= n
            error('Simulink:SimInput:NumPortsMismatch', ...
                  'Model ''%s'' has %d input(s), and the structure has %d.', ...
                  nomModele, n, numel(donnees.signals));
        end
        temps = double(donnees.time(:));
        for j = 1:n
            v = double(donnees.signals(j).values);
            if size(v, 1) ~= numel(temps)
                v = reshape(v, numel(temps), []);
            end
            entrees{j} = enTailleVariable(struct('temps', temps, 'valeurs', v), ...
                                          donnees.signals(j), j, nomModele);
        end
        return
    end
    if ~(isnumeric(donnees) && ismatrix(donnees) && size(donnees, 2) >= 2)
        error('Simulink:SimInput:InvalidFormat', ...
              ['The external input of model ''%s'' must be a matrix [t, u] (time ' ...
               'then one column per input element), a structure with time, or ' ...
               'variables separated by commas.'], nomModele);
    end
    temps = double(donnees(:, 1));
    if any(diff(temps) < 0)
        error('Simulink:SimInput:TimeNotMonotonic', ...
              'The times of the external input of model ''%s'' must increase.', nomModele);
    end
    colonnes = size(donnees, 2) - 1;
    if colonnes ~= sum(largeurs)
        error('Simulink:SimInput:NumPortsMismatch', ...
              ['The external input of model ''%s'' has %d signal column(s), for %d ' ...
               'input(s) of total width %d.'], nomModele, colonnes, n, sum(largeurs));
    end
    debut = 2;
    for j = 1:n
        entrees{j} = struct('temps', temps, ...
                            'valeurs', double(donnees(:, debut:debut + largeurs(j) - 1)));
        debut = debut + largeurs(j);
    end
end

% Une entrée externe dont la taille varie : une structure à la forme que
% journalise Simulink, avec valueDimensions.
function entree = enTailleVariable(entree, s, j, nomModele)
    [valeurs, tailles, maximum] = matlibre_sl_taille('lire', s, numel(entree.temps), ...
        sprintf('External input %d of model %s', j, nomModele));
    if ~isempty(maximum)
        entree.valeurs = valeurs;
        entree.tailles = tailles;
        entree.maximum = maximum;
    end
end

% « u1, u2 » : les noms, séparés par les virgules qui ne sont dans aucun
% crochet ni aucune parenthèse.
function noms = decouperNoms(texte)
    noms = {};
    profondeur = 0;
    debut = 1;
    for i = 1:numel(texte)
        switch texte(i)
            case {'[', '('}
                profondeur = profondeur + 1;
            case {']', ')'}
                profondeur = profondeur - 1;
            case ','
                if profondeur == 0
                    noms{end + 1} = strtrim(texte(debut:i - 1)); %#ok<AGROW>
                    debut = i + 1;
                end
        end
    end
    noms{end + 1} = strtrim(texte(debut:end));
end

% Le bloc To File : une matrice dont la première ligne est le temps, et les
% suivantes le signal, un instant par colonne — une colonne sur Decimation.
function ecrireFichier(p, chemin, instants, valeurs)
    decimation = max(1, round(double(p.Decimation)));
    garder = 1:decimation:numel(instants);
    contenu = struct();
    nom = char(p.MatrixName);
    if ~isvarname(nom)
        error('Simulink:blocks:ToFileInvalidName', ...
              'Variable name ''%s'' of To File block ''%s'' is not a valid name.', ...
              nom, chemin);
    end
    contenu.(nom) = [instants(garder).'; valeurs(:, garder)];
    try
        save(char(p.Filename), '-struct', 'contenu');
    catch err
        error('Simulink:blocks:ToFileWriteError', ...
              'To File block ''%s'' cannot write ''%s'': %s', chemin, ...
              char(p.Filename), err.message);
    end
end

% Un modèle désigné par son nom : une variable de l'espace de travail de
% l'appelant, un fichier .m qui le construit, ou un fichier .slx ou .mdl
% de Simulink, que MATLIBRE_SL_SLX lit.
function modele = chargerModele(nom)
    % un modèle de la session, celui que NEW_SYSTEM('nom') y a mis
    if matlibre_sl_ouverts('connu', nom)
        modele = matlibre_sl_ouverts('lire', nom);
        return
    end
    [~, ~, extension] = fileparts(nom);
    if any(strcmpi(extension, {'.slx', '.mdl'}))
        modele = matlibre_sl_slx('lire', nom);
        return
    end
    if exist(nom, 'file') == 2 || exist(nom, 'file') == 6
        modele = feval(nom);
        return
    end
    for autre = {'.slx', '.mdl'}
        if exist([nom autre{1}], 'file') == 2
            modele = matlibre_sl_slx('lire', [nom autre{1}]);
            return
        end
    end
    error('Simulink:Commands:OpenSystemUnknownSystem', ...
          'Invalid Simulink object name: ''%s''.', nom);
end

function nom = nomValide(brut)
    nom = regexprep(char(brut), '[^A-Za-z0-9_]', '_');
    if isempty(nom) || ~isletter(nom(1))
        nom = ['b_' nom];
    end
end
