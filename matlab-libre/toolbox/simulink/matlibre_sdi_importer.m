function ids = matlibre_sdi_importer(passage, forme, varargin)
%MATLIBRE_SDI_IMPORTER Range des variables dans un passage de l'inspecteur.
%   IDS = MATLIBRE_SDI_IMPORTER(PASSAGE,'vars',V1,V2,...) ajoute au
%   SIMULINK.SDI.RUN PASSAGE les signaux des variables V1, V2... ;
%   IDS = MATLIBRE_SDI_IMPORTER(PASSAGE,'namevalue',NOMS,VALEURS) ceux des
%   variables de la cellule VALEURS, dont NOMS donne la source ;
%   IDS = MATLIBRE_SDI_IMPORTER(PASSAGE,'file',FICHIER) ceux des variables
%   d'un fichier .mat ; IDS = MATLIBRE_SDI_IMPORTER(PASSAGE,V) ceux de V.
%   IDS porte les identifiants des signaux ajoutés.
%   C = MATLIBRE_SDI_IMPORTER('lire',FICHIER) rend les variables du fichier,
%   dans une structure, sans rien ranger.
%
%   Une variable est une timeseries, une structure de timeseries (un bus),
%   un Simulink.SimulationData.Dataset ou Signal, une structure à champs
%   time et signals, ou un Simulink.SimulationOutput.
%   MATLIBRE_SDI_IMPORTER(PASSAGE,'-noms',NOMS,...) prend les formes
%   précédentes à la suite de NOMS, le nom de la variable de chacun de ces
%   arguments, '' pour une expression.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      r = Simulink.sdi.Run.create('Essai');
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      ids = matlibre_sdi_importer(r, 'vars', ts);
%      numel(ids)                    % 1
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.CREATERUN, SIMULINK.SDI.ADDTORUN.
    if ischar(passage)
        ids = lire(forme);
        return
    end
    avant = numel(passage.matlibre_signaux);
    noms = cell(1, numel(varargin) + 1);
    noms(:) = {''};
    if ischar(forme) && strcmp(forme, '-noms')
        noms = varargin{1};
        forme = varargin{2};
        varargin = varargin(3:end);
    end
    if ~(ischar(forme) || isstring(forme))
        importer(passage, forme, noms{1});
    else
        switch lower(char(forme))
            case 'vars'
                for k = 1:numel(varargin)
                    importer(passage, varargin{k}, noms{k + 1});
                end
            case 'namevalue'
                [sources, valeurs] = verifierPaires(varargin);
                for k = 1:numel(valeurs)
                    importer(passage, valeurs{k}, sources{k});
                end
            case 'file'
                importerFichier(passage, varargin{:});
            otherwise
                error('MatLibre:sdi:Forme', ...
                      'Unknown import option ''%s'': use "vars", "namevalue", or "file".', ...
                      char(forme));
        end
    end
    nouveaux = matlibre_sdi_arbre(passage.matlibre_signaux(avant + 1:end), true);
    ids = zeros(0, 1, 'int32');
    for k = 1:numel(nouveaux)
        ids(k, 1) = nouveaux{k}.ID;
    end
end

function [noms, valeurs] = verifierPaires(arguments_)
    if numel(arguments_) ~= 2 || ~iscell(arguments_{2}) || ...
       numel(cellstr(arguments_{1})) ~= numel(arguments_{2})
        error('MatLibre:sdi:Forme', ...
              ['The "namevalue" option takes a cell array of source names and a cell array ' ...
               'of as many values.']);
    end
    noms = cellstr(arguments_{1});
    valeurs = arguments_{2};
end

function contenu = lire(fichier)
    fichier = char(fichier);
    [~, ~, extension] = fileparts(fichier);
    if ~any(strcmpi(extension, {'.mat', ''}))
        error('MatLibre:sdi:Fichier', ...
              'MatLibre imports MAT files only into the Simulation Data Inspector, not ''%s''.', ...
              fichier);
    end
    contenu = load(fichier);
end

function importerFichier(passage, fichier, varargin)
    contenu = lire(fichier);
    trouve = false;
    for nom = fieldnames(contenu).'
        if lisible(contenu.(nom{1}))
            importer(passage, contenu.(nom{1}), nom{1});
            trouve = true;
        end
    end
    if ~trouve
        error('MatLibre:sdi:Donnee', '''%s'' holds no signal to import.', char(fichier));
    end
end

function oui = lisible(v)
    oui = isa(v, 'timeseries') || isa(v, 'Simulink.SimulationData.Dataset') || ...
          isa(v, 'Simulink.SimulationData.Signal') || isa(v, 'Simulink.SimulationOutput') || ...
          estTemps(v) || estBus(v);
end

% La structure à champs time et signals d'un To Workspace ou de yout.
function oui = estTemps(v)
    oui = isstruct(v) && isscalar(v) && isfield(v, 'time') && isfield(v, 'signals') && ...
          isnumeric(v.time) && ~isempty(v.time);
end

function oui = estBus(v)
    oui = isstruct(v) && isscalar(v) && ~isempty(fieldnames(v)) && ...
          all(structfun(@(e) isa(e, 'timeseries') || estBus(e), v));
end

% NOM est celui de la variable, '' quand on ne le sait pas : il fait la
% source des données, et nomme un signal qui n'a pas de nom.
function importer(passage, v, nom)
    if isa(v, 'timeseries') || estBus(v)
        ranger(passage, nomDe(v, nom), v, origine(nom, nom), nom);
    elseif isa(v, 'Simulink.SimulationData.Signal')
        importerElement(passage, v, nom, nom);
    elseif isa(v, 'Simulink.SimulationData.Dataset')
        for k = 1:v.numElements
            importerElement(passage, v.getElement(k), nom, sprintf('%s{%d}', nom, k));
        end
    elseif isa(v, 'Simulink.SimulationOutput')
        for j = 1:numel(v)
            un = v(j);
            for champ = un.who.'
                contenu = un.get(champ{1});
                if lisible(contenu)
                    importer(passage, contenu, sprintf('%s.get(''%s'')', nom, champ{1}));
                end
            end
        end
    elseif estTemps(v)
        for k = 1:numel(v.signals)
            s = v.signals(k);
            racine = sprintf('%s.signals(%d)', nom, k);
            infos = struct('RootSource', nom, 'TimeSource', [nom '.time'], ...
                           'DataSource', [racine '.values']);
            if isfield(s, 'blockName') && ~isempty(s.blockName)
                infos.BlockPath = char(s.blockName);
            end
            titre = racine;
            if isfield(s, 'label') && ~isempty(s.label)
                titre = char(s.label);
            elseif isfield(infos, 'BlockPath')
                titre = infos.BlockPath;
            end
            matlibre_sdi_creer(passage, titre, timeseries(s.values, v.time), ...
                               viderSources(infos, nom));
        end
    else
        error('MatLibre:sdi:Donnee', ...
              ['A variable of class ''%s'' cannot be imported into the Simulation Data ' ...
               'Inspector: use timeseries or Simulink.SimulationData.Dataset data.'], class(v));
    end
end

function importerElement(passage, element, nom, chemin)
    if isa(element, 'Simulink.SimulationData.Dataset')
        importer(passage, element, chemin);   % un passage parmi plusieurs
        return
    end
    infos = origine(nom, [chemin '.Values']);
    if isempty(nom)
        infos = origine('', '');
    end
    titre = '';
    valeurs = element;
    if isa(element, 'Simulink.SimulationData.Signal')
        titre = char(element.Name);
        valeurs = element.Values;
        infos.BlockPath = char(element.BlockPath);
        infos.PortIndex = element.PortIndex;
        if isempty(titre)
            titre = infos.BlockPath;
        end
    end
    if isa(valeurs, 'timetable')
        error('MatLibre:sdi:TailleVariable', ...
              ['Signal ''%s'' has a variable size: the Simulation Data Inspector of MatLibre ' ...
               'does not hold such signals.'], titre);
    end
    if isempty(titre)
        titre = nomDe(valeurs, chemin);
    end
    ranger(passage, titre, valeurs, infos, chemin);
end

function ranger(passage, titre, valeurs, infos, defaut)
    if isempty(titre)
        titre = defaut;
    end
    if isa(valeurs, 'timeseries') && ~isempty(infos.DataSource)
        infos.TimeSource = [infos.DataSource '.Time'];
        infos.DataSource = [infos.DataSource '.Data'];
    end
    matlibre_sdi_creer(passage, titre, valeurs, infos);
end

function infos = origine(racine, chemin)
    infos = struct('RootSource', racine, 'TimeSource', chemin, 'DataSource', chemin);
end

function infos = viderSources(infos, nom)
    if isempty(nom)
        infos.TimeSource = '';
        infos.DataSource = '';
    end
end

function titre = nomDe(v, defaut)
    titre = defaut;
    if isa(v, 'timeseries') && ~isempty(v.Name) && ~strcmp(v.Name, 'unnamed')
        titre = char(v.Name);
    end
end
