function groupe = matlibre_sdi_canaux(action, signal, dims, nom)
%MATLIBRE_SDI_CANAUX Éclate ou recompose un signal à plusieurs canaux.
%   MATLIBRE_SDI_CANAUX('eclater',S) remplace, dans son passage, le signal
%   S par un groupe dont les enfants sont ses canaux, « S(1) », « S(2) »... :
%   S lui-même devient le premier canal, comme l'écrit la page expand de
%   MathWorks. MATLIBRE_SDI_CANAUX('recomposer',S), S un canal ou le
%   groupe, fait l'inverse : le premier canal reprend les données de tous,
%   et les identifiants des autres ne valent plus rien.
%   G = MATLIBRE_SDI_CANAUX('grouper',S) éclate un signal qui n'est encore
%   dans aucun passage, et rend le groupe.
%   C = MATLIBRE_SDI_CANAUX('series',S) rend les canaux de S sans rien
%   changer : une structure à champs Name, Channel et Serie ;
%   C = MATLIBRE_SDI_CANAUX('decouper',TS,DIMS,NOM) fait de même de la
%   timeseries TS, dont un échantillon a les dimensions DIMS ;
%   D = MATLIBRE_SDI_CANAUX('dimensions',TS) rend ces dimensions : 1, [1 w]
%   ou [m n].
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      ts = timeseries(ones(3, 5), 0:2, 'Name', 'v');
%      r = Simulink.sdi.Run.create('Essai', 'vars', ts);
%      c = matlibre_sdi_canaux('series', getSignalByIndex(r, 1));
%      c(5).Name                     % 'v(5)'
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.SIGNAL.
    switch action
        case 'series'
            groupe = decouper(signal.matlibre_serie, signal.Dimensions, signal.Name);
        case 'decouper'
            groupe = decouper(signal, dims, nom);
        case 'dimensions'
            groupe = dimensionsDe(signal);
        case 'grouper'
            groupe = grouper(signal);
        case 'eclater'
            remplacer(signal.RunID, signal, []);
        case 'recomposer'
            recomposer(signal);
    end
end

function canaux = decouper(serie, dims, nom)
    n = prod(dims);
    N = numel(serie.Time);
    donnees = serie.Data;
    if ~serie.IsTimeFirst
        donnees = reshape(donnees, n, N).';
    else
        donnees = reshape(donnees, N, n);
    end
    canaux = struct('Name', cell(1, n), 'Channel', [], 'Serie', []);
    for k = 1:n
        if sum(dims > 1) > 1
            rang = cell(1, numel(dims));
            [rang{:}] = ind2sub(dims, k);
            rang = [rang{:}];
        else
            rang = k;
        end
        ts = timeseries(donnees(:, k), serie.Time);
        ts.DataInfo = serie.DataInfo;
        canaux(k).Name = sprintf('%s(%s)', nom, ...
                                 strjoin(arrayfun(@num2str, rang, 'UniformOutput', false), ','));
        canaux(k).Channel = rang;
        canaux(k).Serie = ts;
    end
end

% Les dimensions d'un échantillon : 1, [1 w] ou [m n].
function d = dimensionsDe(serie)
    taille = size(serie.Data);
    if serie.IsTimeFirst
        d = taille(2:end);
        if numel(d) == 1 && d > 1
            d = [1 d];
        end
    elseif numel(serie.Time) == 1 && numel(taille) == 2
        d = taille;
    else
        d = taille(1:end - 1);
    end
    if prod(d) == 1
        d = 1;
    end
end

% Un groupe neuf, dont SIGNAL est le premier canal.
function groupe = grouper(signal)
    canaux = decouper(signal.matlibre_serie, signal.Dimensions, signal.Name);
    communs = {'RunID', 'Domain', 'Model', 'BlockPath', 'FullBlockPath', 'BlockName', ...
               'PortIndex', 'Description', 'DataType', 'Complexity', 'StoredUnits', ...
               'DisplayUnits', 'SampleTime', 'RootSource', 'TimeSource', 'DataSource', ...
               'LineDashed', 'LineWidth', 'InterpMethod', 'AbsTol', 'RelTol', 'TimeTol', ...
               'OverrideGlobalTol', 'SyncMethod', 'DisplayScaling', 'DisplayOffset', ...
               'ComplexFormat'};
    d = struct();
    for nom = communs
        d.(nom{1}) = signal.(nom{1});
    end
    debut = 0;
    for k = 0:6
        if max(abs(matlibre_sdi_couleur(k) - signal.LineColor)) < 1e-6
            debut = k;
        end
    end
    enfants = {signal};
    for k = 2:numel(canaux)
        e = d;
        e.ID = matlibre_sdi_depot('numero');
        e.Name = canaux(k).Name;
        e.Channel = canaux(k).Channel;
        e.serie = canaux(k).Serie;
        e.LineColor = matlibre_sdi_couleur(debut + k - 1);
        e.traces = signal.matlibre_traces;
        enfants{k} = Simulink.sdi.Signal(e);
        matlibre_sdi_depot('inscrire', enfants{k});
    end
    d.ID = matlibre_sdi_depot('numero');
    d.Name = signal.Name;
    d.nomPropre = signal.matlibre_nomPropre;
    d.matlibre_cle = signal.matlibre_cle;
    d.Dimensions = signal.Dimensions;
    d.genre = 'canaux';
    d.enfants = enfants;
    groupe = Simulink.sdi.Signal(d);
    matlibre_sdi_depot('inscrire', groupe);
    signal.matlibre_poser('Name', canaux(1).Name, 'Channel', canaux(1).Channel, ...
                          'Dimensions', 1, 'matlibre_serie', canaux(1).Serie);
end

function recomposer(signal)
    groupe = signal;
    if ~strcmp(signal.matlibre_genre, 'canaux')
        groupe = parentDe(signal);
        if isempty(groupe) || ~strcmp(groupe.matlibre_genre, 'canaux')
            return   % ce n'est pas un canal : il n'y a rien à recomposer
        end
    end
    remplacer(groupe.RunID, groupe, groupe.matlibre_enfants{1});
end

function groupe = parentDe(signal)
    groupe = [];
    passage = matlibre_sdi_depot('passage', signal.RunID);
    for s = matlibre_sdi_arbre(passage.matlibre_signaux)
        if any(cellfun(@(e) e == signal, s{1}.matlibre_enfants))
            groupe = s{1};
        end
    end
end

% Met à la place de SIGNAL, là où son passage ou son bus le porte, le
% groupe de ses canaux ; ou, donné un groupe et son PREMIER canal, ce canal
% qui reprend les données de tous.
function remplacer(idPassage, signal, premier)
    porteur = parentDe(signal);
    champ = 'matlibre_enfants';
    if isempty(porteur)
        porteur = matlibre_sdi_depot('passage', idPassage);
        champ = 'matlibre_signaux';
    end
    liste = porteur.(champ);
    k = find(cellfun(@(e) e == signal, liste), 1);
    if isempty(premier)
        liste{k} = grouper(signal);
    else
        % des canaux ont pu être supprimés : les dimensions sont celles de ce
        % qui reste
        serie = signal.Values;
        premier.matlibre_poser('matlibre_serie', serie, 'Name', signal.Name, ...
                               'Dimensions', dimensionsDe(serie), 'Channel', [], ...
                               'matlibre_nomPropre', signal.matlibre_nomPropre, ...
                               'matlibre_cle', signal.matlibre_cle);
        for e = signal.matlibre_enfants(2:end)
            matlibre_sdi_depot('rayer', e{1}.ID);
            delete(e{1});
        end
        matlibre_sdi_depot('rayer', signal.ID);
        liste{k} = premier;
        delete(signal);
    end
    porteur.matlibre_poser(champ, liste);
end
