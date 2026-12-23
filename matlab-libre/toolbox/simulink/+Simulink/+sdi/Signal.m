classdef Signal < handle
%SIMULINK.SDI.SIGNAL Un signal du Simulation Data Inspector.
%   Un objet SIGNAL désigne un signal d'un passage : en changer une
%   propriété change ce que montre l'inspecteur. On l'obtient par
%   GETSIGNALBYINDEX, GETSIGNALSBYNAME ou GETALLSIGNALS d'un
%   SIMULINK.SDI.RUN, ou par SIMULINK.SDI.GETSIGNAL(ID).
%
%   Ce qu'il est, en lecture seule : ID et RunID ; Domain ('Signals' pour
%   un signal journalisé, 'Outports' pour une sortie du modèle, vide sinon) ;
%   Model, BlockPath, FullBlockPath, BlockName ; DataType, Complexity
%   ('real' ou 'complex'), Dimensions, Channel, NumPoints, NumBytes,
%   StoredUnits ; Values, une TIMESERIES — une structure pour un bus — ;
%   RootSource, TimeSource et DataSource, d'où viennent des données
%   importées ; Children, les éléments d'un bus, les canaux d'un vecteur
%   ou les parties réelle et imaginaire d'un signal complexe.
%
%   Ce qui se règle : Name, Description, PortIndex, DisplayUnits,
%   SampleTime ; Checked, qui trace le signal ou l'efface ; LineColor (un
%   triplet), LineDashed ('-', '--', ':', '-.'), LineWidth (1 à 20) ;
%   DisplayScaling et DisplayOffset, un facteur et un décalage du seul
%   tracé ; ComplexFormat ; InterpMethod ('linear', 'zoh', 'none').
%   Pour la comparaison, quand le signal est celui de référence : AbsTol,
%   RelTol, TimeTol, SyncMethod ('union' ou 'intersection') et
%   OverrideGlobalTol, qui les fait passer avant celles de COMPARERUNS.
%   Poser une tolérance met OverrideGlobalTol à vrai.
%
%   Méthodes
%      plotOnSubPlot - Trace le signal dans une case de la grille
%      export        - Rend ses valeurs, une timeseries
%      expand        - Éclate un vecteur en un signal par canal
%      collapse      - Le recompose
%      min, max, bounds, mean, median, std, rms - Ses statistiques :
%                      MAX(S), MAX(S,DEBUT) ou MAX(S,DEBUT,FIN)
%
%   Exemple :
%      ts = timeseries([0; 3; 1], [0 1 2], 'Name', 'pic');
%      [idPassage, ~, idSignal] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      s = Simulink.sdi.getSignal(idSignal);
%      s.Name                        % 'pic'
%      max(s)                        % 3
%      s.LineColor = [1 0 0];
%      s.Checked = true;
%      Simulink.sdi.deleteRun(idPassage);
%
%   Voir aussi SIMULINK.SDI.RUN, SIMULINK.SDI.GETSIGNAL,
%   SIMULINK.SDI.COMPARESIGNALS, SIMULINK.SDI.VIEW.
    properties (SetAccess = private)
        ID = int32(0)
        RunID = int32(0)
    end
    properties
        Name = ''
    end
    properties (SetAccess = private)
        Domain = ''
        Model = ''
        BlockPath = ''
        FullBlockPath = ''
        BlockName = ''
    end
    properties
        PortIndex = []
        Description = ''
    end
    properties (SetAccess = private)
        DataType = 'double'
        Complexity = 'real'
        StoredUnits = ''
    end
    properties
        DisplayUnits = ''
        SampleTime = ''
    end
    properties (SetAccess = private)
        Dimensions = 1
        Channel = []
        RootSource = ''
        TimeSource = ''
        DataSource = ''
    end
    properties (Dependent)
        NumPoints
        NumBytes
        Values
        Children
        Checked
    end
    properties
        LineColor = [0 0.4470 0.7410]
        LineDashed = '-'
        LineWidth = 1
        DisplayScaling = 1
        DisplayOffset = 0
        ComplexFormat = 'real-imaginary'
        InterpMethod = 'linear'
        AbsTol = 0
        RelTol = 0
        TimeTol = 0
        OverrideGlobalTol = false
        SyncMethod = 'union'
    end
    properties (Hidden, SetAccess = private)
        matlibre_serie = []        % la timeseries, telle qu'elle est venue
        matlibre_genre = 'simple'  % simple, complexe, partie, bus ou canaux
        matlibre_enfants = {}
        matlibre_traces = zeros(0, 2)
        matlibre_nomPropre = ''    % son nom dans le bus qui le porte
        matlibre_cle = ''          % ce que la simulation y range, à chaque reprise
    end

    methods
        function obj = Signal(d)
            % D porte les propriétés à poser, sous leur nom ; SERIE,
            % GENRE, ENFANTS et NOMPROPRE le reste.
            if nargin == 0
                return
            end
            for nom = fieldnames(d).'
                switch nom{1}
                    case 'serie'
                        obj.matlibre_serie = d.serie;
                    case 'genre'
                        obj.matlibre_genre = d.genre;
                    case 'enfants'
                        obj.matlibre_enfants = d.enfants;
                    case 'nomPropre'
                        obj.matlibre_nomPropre = d.nomPropre;
                    case 'traces'
                        obj.matlibre_traces = d.traces;
                    otherwise
                        obj.(nom{1}) = d.(nom{1});
                end
            end
            if isfield(d, 'OverrideGlobalTol')
                obj.OverrideGlobalTol = d.OverrideGlobalTol;
            else
                obj.OverrideGlobalTol = false;
            end
        end

        function n = get.NumPoints(obj)
            n = numel(instants(obj));
        end
        function n = get.NumBytes(obj)
            if obj.matlibre_groupe
                n = sum(cellfun(@(e) e.NumBytes, obj.matlibre_enfants));
                return
            end
            v = obj.matlibre_serie.Data; %#ok<NASGU>
            t = obj.matlibre_serie.Time; %#ok<NASGU>
            infos = whos('v', 't');
            n = sum([infos.bytes]);
        end
        function v = get.Values(obj)
            switch obj.matlibre_genre
                case 'bus'
                    v = struct();
                    for k = 1:numel(obj.matlibre_enfants)
                        e = obj.matlibre_enfants{k};
                        v.(matlab.lang.makeValidName(e.matlibre_nomPropre)) = e.Values;
                    end
                case 'canaux'
                    v = recomposer(obj.matlibre_enfants, obj.Dimensions);
                    v.Name = obj.Name;
                otherwise
                    v = obj.matlibre_serie;
                    if ~isempty(v)
                        v.Name = obj.Name;
                    end
            end
        end
        function c = get.Children(obj)
            c = Simulink.sdi.Signal.empty;
            for k = 1:numel(obj.matlibre_enfants)
                c(1, k) = obj.matlibre_enfants{k};
            end
        end
        function oui = get.Checked(obj)
            oui = ~isempty(obj.matlibre_traces);
        end
        function set.Checked(obj, v)
            v = vraiOuFaux(v, 'Checked');
            if v
                refuserGroupe(obj);
                % « plots the signal on the active subplot »
                place = matlibre_sdi_depot('lire', 'actif');
                obj.matlibre_traces = union(obj.matlibre_traces, place, 'rows');
            else
                obj.matlibre_traces = zeros(0, 2);
            end
            matlibre_sdi_depot('toucher');
        end

        function set.Name(obj, v)
            obj.Name = texte(v, 'Name');
            matlibre_sdi_depot('toucher');
        end
        function set.Description(obj, v)
            obj.Description = texte(v, 'Description');
        end
        function set.DisplayUnits(obj, v)
            obj.DisplayUnits = texte(v, 'DisplayUnits');
            matlibre_sdi_depot('toucher');
        end
        function set.SampleTime(obj, v)
            obj.SampleTime = texte(v, 'SampleTime');
        end
        function set.LineColor(obj, v)
            if ~(isnumeric(v) && numel(v) == 3 && all(v(:) >= 0 & v(:) <= 1))
                refuser('LineColor', 'a 1-by-3 vector of values between 0 and 1');
            end
            obj.LineColor = double(v(:)).';
            matlibre_sdi_depot('toucher');
        end
        function set.LineDashed(obj, v)
            obj.LineDashed = parmi(v, {'-', '--', ':', '-.'}, 'LineDashed');
            matlibre_sdi_depot('toucher');
        end
        function set.LineWidth(obj, v)
            if ~(isnumeric(v) && isscalar(v) && v == round(v) && v >= 1 && v <= 20)
                refuser('LineWidth', 'an integer between 1 and 20');
            end
            obj.LineWidth = double(v);
            matlibre_sdi_depot('toucher');
        end
        function set.DisplayScaling(obj, v)
            if ~reelScalaire(v) || v == 0
                refuser('DisplayScaling', 'a nonzero real scalar');
            end
            obj.DisplayScaling = double(v);
            matlibre_sdi_depot('toucher');
        end
        function set.DisplayOffset(obj, v)
            if ~reelScalaire(v)
                refuser('DisplayOffset', 'a real scalar');
            end
            obj.DisplayOffset = double(v);
            matlibre_sdi_depot('toucher');
        end
        function set.ComplexFormat(obj, v)
            obj.ComplexFormat = parmi(v, {'real-imaginary', 'magnitude', 'magnitude-phase', ...
                                          'phase'}, 'ComplexFormat');
            matlibre_sdi_depot('toucher');
        end
        function set.InterpMethod(obj, v)
            obj.InterpMethod = parmi(v, {'linear', 'zoh', 'none'}, 'InterpMethod');
            matlibre_sdi_depot('toucher');
        end
        function set.AbsTol(obj, v)
            obj.AbsTol = tolerance(v, 'AbsTol');
            obj.OverrideGlobalTol = true;
        end
        function set.RelTol(obj, v)
            obj.RelTol = tolerance(v, 'RelTol');
            obj.OverrideGlobalTol = true;
        end
        function set.TimeTol(obj, v)
            obj.TimeTol = tolerance(v, 'TimeTol');
            obj.OverrideGlobalTol = true;
        end
        function set.OverrideGlobalTol(obj, v)
            obj.OverrideGlobalTol = vraiOuFaux(v, 'OverrideGlobalTol');
            matlibre_sdi_depot('toucher');
        end
        function set.SyncMethod(obj, v)
            obj.SyncMethod = parmi(v, {'union', 'intersection'}, 'SyncMethod');
        end

        function plotOnSubPlot(obj, r, c, coche)
            %PLOTONSUBPLOT(S,R,C,TF) trace le signal dans la case de la
            %ligne R et de la colonne C de la grille, ou l'en efface.
            for v = {r, c}
                if ~(isnumeric(v{1}) && isscalar(v{1}) && any(v{1} == 1:8))
                    refuser('plotOnSubPlot', 'subplot indices between 1 and 8');
                end
            end
            place = [double(r), double(c)];
            if vraiOuFaux(coche, 'checked')
                refuserGroupe(obj);
                obj.matlibre_traces = union(obj.matlibre_traces, place, 'rows');
            else
                obj.matlibre_traces = setdiff(obj.matlibre_traces, place, 'rows');
            end
            matlibre_sdi_depot('toucher');
        end

        function varargout = export(obj, varargin)
            %EXPORT(S) rend les valeurs du signal, une timeseries ;
            %EXPORT(S,DEBUT,FIN) celles de cet intervalle ; un tableau de
            %signaux rend un Simulink.SimulationData.Dataset.
            %EXPORT(...,To="file",Filename=F) les écrit dans un .mat.
            liste = cell(1, numel(obj));
            for k = 1:numel(obj)
                liste{k} = obj(k);
            end
            varargout = matlibre_sdi_exporter(liste, numel(obj) == 1, varargin{:});
        end

        function expand(obj)
            %EXPAND(S) éclate un signal à plusieurs canaux en autant de
            %signaux scalaires, nommés S(1), S(2)... : S devient le premier.
            if ~strcmp(obj.matlibre_genre, 'simple') || prod(obj.Dimensions) == 1
                return
            end
            matlibre_sdi_canaux('eclater', obj);
        end
        function collapse(obj)
            %COLLAPSE(S) recompose le signal dont S est un canal : le
            %premier canal porte les données, les autres disparaissent.
            matlibre_sdi_canaux('recomposer', obj);
        end

        function v = max(obj, varargin)
            v = max(valeursEntre(obj, varargin{:}));
        end
        function v = min(obj, varargin)
            v = min(valeursEntre(obj, varargin{:}));
        end
        function [bas, haut] = bounds(obj, varargin)
            v = valeursEntre(obj, varargin{:});
            bas = min(v);
            haut = max(v);
        end
        function v = mean(obj, varargin)
            v = mean(double(valeursEntre(obj, varargin{:})));
        end
        function v = median(obj, varargin)
            v = median(double(valeursEntre(obj, varargin{:})));
        end
        function v = std(obj, varargin)
            v = std(double(valeursEntre(obj, varargin{:})));
        end
        function v = rms(obj, varargin)
            v = sqrt(mean(abs(double(valeursEntre(obj, varargin{:}))) .^ 2));
        end
    end

    methods (Hidden)
        function oui = matlibre_groupe(obj)
            % vrai pour un bus ou un vecteur éclaté : ses enfants seuls
            % portent des données
            oui = any(strcmp(obj.matlibre_genre, {'bus', 'canaux'}));
        end
        function matlibre_poser(obj, varargin)
            % matlibre_poser(S,CHAMP,VALEUR,...) : une propriété que la
            % classe garde pour elle, changée par les fonctions du dépôt
            for k = 1:2:numel(varargin)
                obj.(varargin{k}) = varargin{k + 1};
            end
            matlibre_sdi_depot('toucher');
        end
        function s = matlibre_copier(obj, idPassage)
            % une copie, enfants compris, pour le passage IDPASSAGE ; elle
            % n'est pas tracée
            d = struct('ID', matlibre_sdi_depot('numero'), 'RunID', idPassage);
            for nom = properties(obj).'
                if ~any(strcmp(nom{1}, {'ID', 'RunID', 'NumPoints', 'NumBytes', 'Values', ...
                                        'Children', 'Checked'}))
                    d.(nom{1}) = obj.(nom{1});
                end
            end
            d.serie = obj.matlibre_serie;
            d.genre = obj.matlibre_genre;
            d.nomPropre = obj.matlibre_nomPropre;
            d.enfants = cell(1, numel(obj.matlibre_enfants));
            for k = 1:numel(d.enfants)
                d.enfants{k} = obj.matlibre_enfants{k}.matlibre_copier(idPassage);
            end
            s = Simulink.sdi.Signal(d);
            matlibre_sdi_depot('inscrire', s);
        end
    end
end

function t = instants(obj)
    if obj.matlibre_groupe
        t = [];
        if ~isempty(obj.matlibre_enfants)
            t = instants(obj.matlibre_enfants{1});
        end
        return
    end
    t = obj.matlibre_serie.Time;
end

% Les canaux d'un vecteur, remis en un seul signal.
% Les canaux d'un échantillon de dimensions DIMS ; s'il en manque — on les a
% supprimés —, ceux qui restent font un vecteur.
function serie = recomposer(canaux, dims)
    serie = canaux{1}.matlibre_serie;
    colonnes = cellfun(@(c) reshape(c.matlibre_serie.Data, [], 1), canaux, ...
                       'UniformOutput', false);
    donnees = [colonnes{:}];
    if sum(dims > 1) > 1 && prod(dims) == numel(canaux)
        donnees = reshape(donnees.', [dims, numel(serie.Time)]);
    end
    methode = serie.DataInfo;
    serie = timeseries(donnees, serie.Time);
    serie.DataInfo = methode;
end

% Les valeurs d'un signal scalaire, de DEBUT à FIN compris.
function v = valeursEntre(obj, debut, fin)
    if numel(obj) ~= 1 || ~strcmp(obj.Complexity, 'real') || prod(obj.Dimensions) ~= 1 || ...
       obj.matlibre_groupe
        error('MatLibre:sdi:SignalScalaire', ...
              ['Signal statistics need a real scalar signal: use the Children property ' ...
               'of the signal, or expand it.']);
    end
    v = reshape(obj.matlibre_serie.Data, [], 1);
    t = obj.matlibre_serie.Time;
    if nargin < 2
        return
    end
    if nargin < 3
        fin = Inf;
    end
    if ~reelScalaire(debut) || debut < 0 || ~(isnumeric(fin) && isscalar(fin)) || fin <= debut
        error('MatLibre:sdi:Intervalle', ...
              'The start time must be a nonnegative scalar, less than the end time.');
    end
    v = v(t >= debut & t <= fin);
end

function refuserGroupe(obj)
    if obj.matlibre_groupe
        error('MatLibre:sdi:SignalCompose', ...
              ['''%s'' is a composite signal, which cannot be plotted: plot the signals of ' ...
               'its Children property.'], obj.Name);
    end
end

function oui = reelScalaire(v)
    oui = (isnumeric(v) || islogical(v)) && isscalar(v) && isreal(v) && isfinite(v);
end

function v = tolerance(v, nom)
    if ~reelScalaire(v) || v < 0
        refuser(nom, 'a nonnegative real scalar');
    end
    v = double(v);
end

function v = vraiOuFaux(v, nom)
    if ~((islogical(v) || isnumeric(v)) && isscalar(v) && (v == 0 || v == 1))
        refuser(nom, 'true or false');
    end
    v = logical(v);
end

function v = texte(v, nom)
    if isnumeric(v) && isempty(v)
        v = '';
    end
    if ~(ischar(v) || (isstring(v) && isscalar(v)))
        refuser(nom, 'a character vector or a string');
    end
    v = char(v);
end

function v = parmi(v, admis, nom)
    v = texte(v, nom);
    if ~any(strcmp(v, admis))
        refuser(nom, ['one of ''', strjoin(admis, ''', '''), '''']);
    end
end

function refuser(nom, attendu)
    error('MatLibre:sdi:Valeur', 'The value of ''%s'' must be %s.', nom, attendu);
end
