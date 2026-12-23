function matlibre_sdi_enregistrer(s, T, J, instants, journal, meta)
%MATLIBRE_SDI_ENREGISTRER Range une simulation dans l'inspecteur de données.
%   MATLIBRE_SDI_ENREGISTRER(S,T,J,INSTANTS,JOURNAL,META) crée le passage de
%   la simulation S que SIM vient de faire, et y met :
%     - les signaux journalisés (DataLogging sur leur port), que JOURNAL
%       porte comme SIM les rend dans logsout ;
%     - les sorties du modèle, si SaveOutput vaut 'on' et si leur format
%       est Dataset, ou n'est pas réglé. Un autre format n'y va que si
%       InspectSignalLogs vaut 'on', et depuis l'éditeur ;
%     - les blocs To Workspace, et les Scope qui journalisent.
%   META porte les métadonnées de la simulation. Une simulation qui ne
%   journalise rien ne crée pas de passage. Les signaux de taille variable
%   n'y vont pas. À la pause d'une simulation suspendue, puis à sa fin,
%   c'est le même passage qui se remplit : S.jeton le désigne.
%
%   MATLIBRE_SDI_ENREGISTRER('taire',TF) suspend l'enregistrement, ou le
%   reprend, pour une simulation qui n'est qu'un calcul : celles de FINDOP.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('enr'), 'constant', 'c');
%      m = add_line(add_block(m, 'outport', 's'), 'c/1', 's/1');
%      sim(m);
%      r = Simulink.sdi.getCurrentSimulationRun('enr');
%      r.SignalCount                 % 1
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIM, SIMULINK.SDI.GETCURRENTSIMULATIONRUN.
    persistent muet
    if ischar(s)
        muet = T;
        return
    end
    if ~isempty(muet) && muet
        return
    end
    c = s.c;
    elements = [duJournal(c, journal), sortiesDuModele(s, T, J, instants), ...
                blocsJournaux(c, T, J, instants)];
    if isempty(elements)
        return
    end
    passage = [];
    if s.jeton > 0
        passage = matlibre_sdi_depot('passage', matlibre_sdi_depot('simulation', s.nomModele));
        if ~isempty(passage) && passage.matlibre_jeton ~= s.jeton
            passage = [];
        end
    end
    neuf = isempty(passage);
    if neuf
        passage = nouveauPassage(s);
    end
    arret = meta.ExecutionInfo.StopEvent;
    if isfield(meta, 'enPause')
        arret = 'PauseCommand';
    end
    passage.matlibre_poser('Status', arret, 'UserString', meta.UserString, ...
                           'ModelTotalElapsedTime', meta.TimingInfo.TotalElapsedWallTime);
    if ~neuf && numel(passage.matlibre_signaux) == numel(elements)
        for k = 1:numel(elements)
            remplir(passage.matlibre_signaux{k}, elements{k}.valeurs);
        end
        return
    end
    for k = 1:numel(passage.matlibre_signaux)
        Simulink.sdi.deleteSignal(passage.matlibre_signaux{1}.ID);
    end
    for k = 1:numel(elements)
        matlibre_sdi_creer(passage, elements{k}.nom, elements{k}.valeurs, elements{k}.infos);
    end
    if neuf && matlibre_sdi_depot('lire', 'archiver')
        matlibre_sdi_archiver('remplacer', passage);
    end
end

function passage = nouveauPassage(s)
    solveur = s.solveur;
    switch solveur
        case 'variablestepdiscrete'
            solveur = 'VariableStepDiscrete';
        case 'fixedstepdiscrete'
            solveur = 'FixedStepDiscrete';
    end
    d = struct('ID', matlibre_sdi_depot('numero'), 'Model', s.nomModele, ...
               'SimMode', s.config.SimulationMode, 'SLVersion', version, ...
               'UserID', premier({'USER', 'USERNAME', 'LOGNAME'}), ...
               'MachineName', premier({'HOSTNAME', 'COMPUTERNAME'}), 'Platform', computer, ...
               'SolverName', solveur, 'matlibre_jeton', s.jeton);
    if s.variable
        d.SolverType = 'Variable-Step';
        d.SolverStepSize = enTexte(s.config.MaxStep);
    else
        d.SolverType = 'Fixed-Step';
        d.SolverStepSize = enTexte(s.pas);
    end
    passage = Simulink.sdi.Run(d);
    rang = matlibre_sdi_depot('ajouter', passage);
    nom = matlibre_sdi_depot('lire', 'regle');
    nom = strrep(nom, '<run_index>', sprintf('%d', rang));
    nom = strrep(nom, '<model_name>', s.nomModele);
    nom = strrep(nom, '<sim_mode>', s.config.SimulationMode);
    if contains(nom, '<time_stamp>')
        depart = datetime('now') - seconds(toc(s.horloge));
        nom = strrep(nom, '<time_stamp>', char(depart));
    end
    passage.matlibre_poser('RunIndex', rang, 'Name', nom);
    matlibre_sdi_depot('simulation', s.nomModele, passage.ID);
end

function v = premier(noms)
    v = '';
    for k = 1:numel(noms)
        v = getenv(noms{k});
        if ~isempty(v)
            return
        end
    end
end

function t = enTexte(v)
    if isnumeric(v)
        t = num2str(v);
    else
        t = char(v);
    end
end

function elements = duJournal(c, journal)
    elements = {};
    if isempty(journal)
        return
    end
    for k = 1:journal.numElements
        e = journal.getElement(k);
        if ~isa(e.Values, 'timeseries')
            continue   % de taille variable
        end
        chemin = char(e.BlockPath);
        bloc = find(strcmp(c.chemins, chemin), 1);
        elements{end + 1} = element(c, char(e.Name), e.Values, 'Signals', bloc, ...
                                    e.PortIndex); %#ok<AGROW>
    end
end

% Les sorties du modèle, dans l'ordre de leur numéro.
function elements = sortiesDuModele(s, T, J, instants)
    c = s.c;
    config = s.config;
    elements = {};
    if ~strcmpi(config.SaveOutput, 'on')
        return
    end
    montrees = strcmp(config.SaveFormat, 'Dataset') || ~c.formatDonne || ...
               (s.jeton > 0 && strcmpi(config.InspectSignalLogs, 'on'));
    if ~montrees
        return
    end
    N = numel(instants);
    garde = 1:double(config.Decimation):N;
    if strcmpi(config.LimitDataPoints, 'on') && numel(garde) > double(config.MaxDataPoints)
        garde = garde(end - double(config.MaxDataPoints) + 1:end);
    end
    sorties = find(strcmp(c.types, 'outport'));
    rangs = arrayfun(@(k) double(c.p{k}.Port), sorties);
    [~, ordre] = sort(rangs);
    for k = reshape(sorties(ordre), 1, [])
        serie = entreeDuBloc(c, T, J, instants, k, 1, garde);
        if ~isempty(serie)
            elements{end + 1} = element(c, nomDuFil(c, k, 1), serie, 'Outports', k, ...
                                        1); %#ok<AGROW>
        end
    end
end

% Les blocs To Workspace, et les Scope qui journalisent leurs entrées.
function elements = blocsJournaux(c, T, J, instants)
    elements = {};
    for k = find(strcmp(c.types, 'toworkspace'))
        serie = entreeDuBloc(c, T, J, instants, k, 1, 1:numel(instants));
        if ~isempty(serie)
            nom = nomDuFil(c, k, 1);
            if isempty(nom)
                nom = char(c.p{k}.VariableName);
            end
            elements{end + 1} = element(c, nom, serie, '', k, 1); %#ok<AGROW>
        end
    end
    for k = find(strcmp(c.types, 'scope'))
        if ~strcmp(c.p{k}.DataLogging, 'on')
            continue
        end
        for port = 1:numel(c.entrees{k})
            serie = entreeDuBloc(c, T, J, instants, k, port, 1:numel(instants));
            if ~isempty(serie)
                elements{end + 1} = element(c, nomDuFil(c, k, port), serie, '', k, ...
                                            port); %#ok<AGROW>
            end
        end
    end
end

% Ce que le bloc K reçoit sur son entrée PORT, [] s'il n'est pas relevé ou
% s'il est de taille variable.
function serie = entreeDuBloc(c, T, J, instants, k, port, garde)
    serie = [];
    q = find([T.releves.bloc] == k & [T.releves.port] == port, 1);
    if isempty(q) || ~isempty(T.releves(q).tailles)
        return
    end
    type = 2;
    if port <= numel(c.entrees{k}) && c.entrees{k}(port) > 0
        type = c.typePort(c.entrees{k}(port));
    end
    serie = matlibre_sl_signaux('serie', J, T.releves(q), instants, garde, type, '');
end

% Le nom du signal qui arrive au bloc K, '' s'il n'en a pas.
function nom = nomDuFil(c, k, port)
    nom = '';
    if port > numel(c.entrees{k}) || c.entrees{k}(port) <= 0
        return
    end
    source = c.entrees{k}(port);
    bloc = c.proprio(source);
    for r = reshape(c.signaux{bloc}, 1, [])
        if r.Port == source - c.portDebut(bloc) + 1
            nom = char(r.Name);
        end
    end
end

function e = element(c, nom, serie, domaine, bloc, port)
    infos = struct('Domain', domaine, 'Model', c.nom, 'PortIndex', port);
    if ~isempty(bloc)
        infos.BlockPath = c.chemins{bloc};
        cadence = c.cadence(bloc);
        infos.InterpMethod = 'linear';
        infos.SampleTime = 'Continuous';
        if cadence > 0
            infos.InterpMethod = 'zoh';
            infos.SampleTime = num2str(cadence);
        end
        if isempty(nom)
            nom = infos.BlockPath;
        end
    end
    e = struct('nom', nom, 'valeurs', serie, 'infos', infos);
end

% Les valeurs d'une simulation qui avance, à la place des précédentes. Un
% signal éclaté se remplit canal par canal.
function remplir(signal, serie)
    enfants = signal.matlibre_enfants;
    switch signal.matlibre_genre
        case 'canaux'
            morceaux = matlibre_sdi_canaux('decouper', serie, signal.Dimensions, signal.Name);
            for k = 1:numel(enfants)
                enfants{k}.matlibre_poser('matlibre_serie', morceaux(k).Serie);
            end
        case 'complexe'
            signal.matlibre_poser('matlibre_serie', serie);
            enfants{1}.matlibre_poser('matlibre_serie', timeseries(real(serie.Data), serie.Time));
            enfants{2}.matlibre_poser('matlibre_serie', timeseries(imag(serie.Data), serie.Time));
        otherwise
            signal.matlibre_poser('matlibre_serie', serie);
    end
end
