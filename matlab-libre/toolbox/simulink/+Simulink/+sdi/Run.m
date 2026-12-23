classdef Run < handle
%SIMULINK.SDI.RUN Un passage du Simulation Data Inspector.
%   Un passage rassemble les signaux d'une simulation, ou des données
%   importées, et ce qu'on sait d'elles. SIM en crée un chaque fois que le
%   modèle journalise des signaux ou des sorties ; SIMULINK.SDI.CREATERUN
%   en crée un des variables qu'on lui donne.
%
%   R = SIMULINK.SDI.GETRUN(ID) rend celui de cet identifiant,
%   R = SIMULINK.SDI.RUN.GETLATEST le dernier créé, et
%   R = SIMULINK.SDI.RUN.CREATE(...) en crée un, avec les mêmes arguments
%   que SIMULINK.SDI.CREATERUN.
%
%   Propriétés : ID, RunIndex (son numéro : combien de passages
%   ont été créés avec lui, effacés compris), Name, Description, Tag,
%   DateCreated, SignalCount, NumBytes ; StartTime et StopTime, le
%   premier et le dernier instant communs à tous ses signaux ; pour une
%   simulation, Model, SimMode, SLVersion, ModelVersion, UserID,
%   MachineName, Platform, SolverType, SolverName, SolverStepSize,
%   UserString, ModelTotalElapsedTime, Status, ExecutionErrors et
%   ExecutionWarnings. Name, Description et Tag se règlent.
%
%   Méthodes
%      add                - Ajoute des données au passage
%      export             - Rend ses signaux dans un Dataset
%      getSignalByIndex   - Le signal d'un rang donné
%      getSignalIDByIndex - Son identifiant
%      getSignalsByName   - Les signaux d'un nom donné ; « bloc.signal » ou
%                           « bus.element » lève un doute
%      getSignalIDsByName - Leurs identifiants
%      getAllSignals      - Tous les signaux
%      getAllSignalIDs    - Leurs identifiants
%      isValidSignalID    - Vrai si le signal est de ce passage
%
%   Exemple :
%      r = Simulink.sdi.Run.create('Essai');
%      add(r, 'vars', timeseries([1; 2], [0 1], 'Name', 'a'));
%      r.SignalCount                 % 1
%      s = getSignalByIndex(r, 1);
%      s.Name                        % 'a'
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.SIGNAL, SIMULINK.SDI.CREATERUN,
%   SIMULINK.SDI.GETRUN, SIMULINK.SDI.COMPARERUNS, SIM.
    properties (SetAccess = private)
        ID = int32(0)
    end
    properties
        Name = ''
        Description = ''
        Tag = ''
    end
    properties (SetAccess = private)
        DateCreated = []
        RunIndex = int32(0)
    end
    properties (Dependent)
        SignalCount
        NumBytes
        StartTime
        StopTime
    end
    properties (SetAccess = private)
        Model = ''
        SimMode = ''
        SLVersion = ''
        ModelVersion = ''
        UserID = ''
        MachineName = ''
        Platform = ''
        TaskName = ''
        SolverType = ''
        SolverName = ''
        SolverStepSize = ''
        UserString = ''
        ModelInitializationTime = []
        ModelExecutionTime = []
        ModelTerminationTime = []
        ModelTotalElapsedTime = []
        Status = ''
        StopEventSource = []
        StopEventDescription = ''
        ExecutionErrors = ''
        ExecutionWarnings = ''
    end
    properties (Hidden, SetAccess = private)
        matlibre_signaux = {}
        matlibre_archive = false
        matlibre_jeton = 0       % la simulation suspendue d'où il vient
        matlibre_cles = {}       % ce qu'elle y a déjà rangé
    end

    methods
        function obj = Run(d)
            obj.DateCreated = datetime('now');
            if nargin == 0
                return
            end
            for nom = fieldnames(d).'
                obj.(nom{1}) = d.(nom{1});
            end
        end

        function n = get.SignalCount(obj)
            n = int32(numel(feuilles(obj)));
        end
        function n = get.NumBytes(obj)
            n = sum(cellfun(@(s) s.NumBytes, feuilles(obj)));
        end
        function t = get.StartTime(obj)
            t = bornes(obj, 1);
        end
        function t = get.StopTime(obj)
            t = bornes(obj, 2);
        end
        function set.Name(obj, v)
            obj.Name = texte(v, 'Name');
            matlibre_sdi_depot('toucher');
        end
        function set.Description(obj, v)
            obj.Description = texte(v, 'Description');
        end
        function set.Tag(obj, v)
            obj.Tag = texte(v, 'Tag');
        end

        function add(obj, varargin)
            %ADD(R,'vars',V1,V2,...) ajoute des variables au passage ; les
            %autres formes sont celles de SIMULINK.SDI.ADDTORUN.
            noms = cell(1, numel(varargin));
            for k = 1:numel(varargin)
                noms{k} = inputname(k + 1);
            end
            matlibre_sdi_importer(obj, '-noms', noms, varargin{:});
        end
        function varargout = export(obj, varargin)
            %EXPORT(R) rend les signaux du passage dans un Dataset ;
            %EXPORT(R,To="file",Filename=F) les écrit dans un .mat.
            liste = {};
            for k = 1:numel(obj)
                liste = [liste, obj(k).matlibre_signaux]; %#ok<AGROW>
            end
            varargout = matlibre_sdi_exporter(liste, false, varargin{:});
        end

        function s = getSignalByIndex(obj, rang)
            tous = feuilles(obj);
            if ~(isnumeric(rang) && isscalar(rang) && rang == round(rang) && rang >= 1 && ...
                 rang <= numel(tous))
                error('MatLibre:sdi:RangSignal', ...
                      'The signal index must be an integer between 1 and %d.', numel(tous));
            end
            s = tous{rang};
        end
        function id = getSignalIDByIndex(obj, rang)
            id = getSignalByIndex(obj, rang).ID;
        end
        function s = getAllSignals(obj)
            s = enTableau(feuilles(obj));
        end
        function ids = getAllSignalIDs(obj)
            ids = identifiants(feuilles(obj));
        end
        function s = getSignalsByName(obj, nom)
            s = enTableau(nommes(obj, nom));
        end
        function ids = getSignalIDsByName(obj, nom)
            ids = identifiants(nommes(obj, nom));
        end
        function oui = isValidSignalID(obj, id)
            oui = any(double(identifiants(matlibre_sdi_arbre(obj.matlibre_signaux))) == ...
                      double(id));
        end
    end

    methods (Hidden)
        function matlibre_poser(obj, varargin)
            % matlibre_poser(R,CHAMP,VALEUR,...) : une propriété que la
            % classe garde pour elle, changée par les fonctions du dépôt
            for k = 1:2:numel(varargin)
                obj.(varargin{k}) = varargin{k + 1};
            end
            matlibre_sdi_depot('toucher');
        end
        function r = matlibre_copier(obj, id)
            % une copie d'identifiant ID, signaux compris
            d = struct('ID', id);
            for nom = properties(obj).'
                if ~any(strcmp(nom{1}, {'ID', 'RunIndex', 'SignalCount', 'NumBytes', ...
                                        'StartTime', 'StopTime'}))
                    d.(nom{1}) = obj.(nom{1});
                end
            end
            signaux = cell(1, numel(obj.matlibre_signaux));
            for k = 1:numel(signaux)
                signaux{k} = obj.matlibre_signaux{k}.matlibre_copier(id);
            end
            r = Simulink.sdi.Run(d);
            r.matlibre_signaux = signaux;
        end
    end

    methods (Static)
        function r = create(varargin)
            %SIMULINK.SDI.RUN.CREATE(...) crée un passage et rend son objet.
            noms = cell(1, nargin);
            for k = 1:nargin
                noms{k} = inputname(k);
            end
            id = matlibre_sdi_nouveau(noms, varargin{:});
            r = Simulink.sdi.Run.empty;
            for k = 1:numel(id)      % un fichier peut en porter plusieurs
                r(1, k) = matlibre_sdi_depot('passage', id(k));
            end
        end
        function r = getLatest()
            %SIMULINK.SDI.RUN.GETLATEST rend le dernier passage créé.
            passages = matlibre_sdi_depot('passages');
            r = Simulink.sdi.Run.empty;
            if ~isempty(passages)
                r = passages{end};
            end
        end
    end
end

function f = feuilles(obj)
    f = matlibre_sdi_arbre(obj.matlibre_signaux, true);
end

% Le premier instant commun à tous les signaux (COTE 1), ou le dernier.
function t = bornes(obj, cote)
    t = [];
    for s = feuilles(obj)
        temps = s{1}.matlibre_serie.Time;
        if isempty(temps)
            continue
        end
        if cote == 1
            t = max([t, temps(1)]);
        else
            t = min([t, temps(end)]);
        end
    end
end

% Un signal se nomme par son nom, ou par son nom derrière le chemin de son
% bloc, les barres écrites en points. Un élément de bus porte le chemin du
% bus dans son nom.
function trouves = nommes(obj, nom)
    nom = texte(nom, 'name');
    trouves = {};
    for s = matlibre_sdi_arbre(obj.matlibre_signaux)
        s = s{1}; %#ok<FXSET>
        chemin = strrep(s.BlockPath, '/', '.');
        if strcmp(s.Name, nom) || strcmp([chemin, '.', s.Name], nom)
            trouves{end + 1} = s; %#ok<AGROW>
        end
    end
end

function t = enTableau(liste)
    t = Simulink.sdi.Signal.empty;
    for k = 1:numel(liste)
        t(1, k) = liste{k};
    end
end

function ids = identifiants(liste)
    ids = zeros(0, 1, 'int32');
    for k = 1:numel(liste)
        ids(k, 1) = liste{k}.ID;
    end
end

function v = texte(v, nom)
    if isnumeric(v) && isempty(v)
        v = '';
    end
    if ~(ischar(v) || (isstring(v) && isscalar(v)))
        error('MatLibre:sdi:Valeur', ...
              'The value of ''%s'' must be a character vector or a string.', nom);
    end
    v = char(v);
end
