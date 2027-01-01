classdef Dictionary < handle
%DICTIONARY Un dictionnaire de données ouvert.
%   DD = SIMULINK.DATA.DICTIONARY.OPEN('donnees.sldd') le rend ;
%   SIMULINK.DATA.DICTIONARY.CREATE en crée un. Ses variables vivent par
%   sections : GETSECTION(DD,'Design Data') rend celle que lisent les
%   modèles liés au dictionnaire (réglage DataDictionary), 'Configurations'
%   et 'Other Data' les deux autres.
%
%   Propriétés : DataSources, les dictionnaires qu'il référence ;
%   EnableAccessToBaseWorkspace, vrai si les modèles liés lisent aussi
%   l'espace de travail de base, et HasAccessToBaseWorkspace, vrai si lui
%   ou l'un de ceux qu'il référence le permet ; HasUnsavedChanges, vrai
%   quand des changements ne sont pas écrits ; NumberOfEntries, le nombre
%   de ses entrées, celles des références comprises.
%
%   FILEPATH(DD) rend le chemin du fichier. SAVECHANGES(DD) écrit les
%   changements, DISCARDCHANGES(DD) les défait ; les deux valent aussi
%   pour les dictionnaires référencés. ADDDATASOURCE(DD,'autre.sldd') en
%   référence un autre, dont les entrées se voient alors ;
%   REMOVEDATASOURCE(DD,'autre.sldd') l'oublie.
%
%   [IMPORTEES,EXISTANTES,REFUSEES] = IMPORTFROMBASEWORKSPACE(DD) prend les
%   variables de l'espace de base ; 'varList' les nomme,
%   'existingVarsAction' dit quoi faire de celles qui existent déjà
%   ('none', 'overwrite', 'error'), 'clearWorkspaceVars' retire de
%   l'espace celles qui sont importées. Une TIMESERIES se refuse.
%
%   LISTENTRY(DD) affiche les entrées ; les options 'Ascending', 'Class',
%   'LastModifiedBy', 'Limit', 'Name', 'Section' et 'SortBy' trient et
%   filtrent. CLOSE(DD) délie l'objet du dictionnaire, sans rien écrire
%   ni défaire.
%
%   Absents : SHOW et HIDE (il n'y a pas de Model Explorer),
%   IMPORTENUMTYPES, EXPORTTOVERSION et FileFormat.
%
%   Exemple :
%      f = [tempname() '.sldd'];
%      dd = Simulink.data.dictionary.create(f);
%      addEntry(getSection(dd, 'Design Data'), 'K', 3);
%      dd.NumberOfEntries                    % 1
%      saveChanges(dd);
%      dd.HasUnsavedChanges                  % false
%      close(dd);
%      delete(f);
%
%   Voir aussi SIMULINK.DATA.DICTIONARY.OPEN, SIMULINK.DATA.DICTIONARY.SECTION.
    properties (Dependent, SetAccess = private)
        DataSources
        HasAccessToBaseWorkspace
    end
    properties (Dependent)
        EnableAccessToBaseWorkspace
    end
    properties (Dependent, SetAccess = private)
        HasUnsavedChanges
        NumberOfEntries
    end
    properties (Hidden, SetAccess = private)
        Chemin = ''
        Jeton = 0
    end
    methods
        function dd = Dictionary(fichier)
            if nargin > 0
                dd.Chemin = fichier;
                dd.Jeton = matlibre_sl_dictionnaire('connecter', fichier);
            end
        end
        function f = filepath(dd)
            f = matlibre_sl_dictionnaire('verifier', dd.Chemin, dd.Jeton);
        end
        function v = get.DataSources(dd)
            v = matlibre_sl_dictionnaire('sources', filepath(dd));
            v = v(:);
        end
        function v = get.HasUnsavedChanges(dd)
            v = matlibre_sl_dictionnaire('modifie', filepath(dd));
        end
        function v = get.NumberOfEntries(dd)
            v = matlibre_sl_dictionnaire('nombre', filepath(dd));
        end
        function v = get.HasAccessToBaseWorkspace(dd)
            v = matlibre_sl_dictionnaire('acces', filepath(dd));
        end
        function v = get.EnableAccessToBaseWorkspace(dd)
            v = matlibre_sl_dictionnaire('base', filepath(dd));
        end
        function set.EnableAccessToBaseWorkspace(dd, v)
            if ~(islogical(v) || isnumeric(v)) || ~isscalar(v) || ~any(v == [0 1])
                error('SLDD:sldd:InvalidArguments', ...
                      'EnableAccessToBaseWorkspace vaut true ou false.');
            end
            matlibre_sl_dictionnaire('base', filepath(dd), logical(v));
        end
        function s = getSection(dd, nom)
            if nargin < 2
                error('SLDD:sldd:InvalidSection', ...
                      ['GETSECTION(DD,NOM) : la section se nomme ''Design Data'', ' ...
                       '''Configurations'' ou ''Other Data''.']);
            end
            s = Simulink.data.dictionary.Section(filepath(dd), nom);
        end
        function saveChanges(dd)
            matlibre_sl_dictionnaire('enregistrer', filepath(dd));
        end
        function discardChanges(dd)
            matlibre_sl_dictionnaire('abandonner', filepath(dd));
        end
        function close(dd)
            filepath(dd);
            matlibre_sl_dictionnaire('deconnecter', dd.Chemin);
            dd.Chemin = '';
        end
        function addDataSource(dd, sources)
            for s = cellstr(sources)
                matlibre_sl_dictionnaire('ajoutersource', filepath(dd), s{1});
            end
        end
        function removeDataSource(dd, source)
            matlibre_sl_dictionnaire('retirersource', filepath(dd), source);
        end
        function [importees, existantes, refusees] = importFromBaseWorkspace(dd, varargin)
            o = struct('varList', {{}}, 'existingVarsAction', 'none', 'clearWorkspaceVars', false);
            o = options(o, varargin, 'IMPORTFROMBASEWORKSPACE');
            matlibre_sl_importer('', '', {}, {}, o.existingVarsAction, false);
            liste = reshape(cellstr(o.varList), 1, []);
            if ~any(strcmpi(varargin(1:2:end), 'varList'))
                liste = reshape(evalin('base', 'who'), 1, []);
            end
            valeurs = cell(size(liste));
            refusees = {};
            for k = 1:numel(liste)
                if evalin('base', sprintf('exist(''%s'', ''var'')', liste{k})) ~= 1
                    error('SLDD:sldd:VariableNotFound', ...
                          'L''espace de travail de base n''a pas de variable ''%s''.', liste{k});
                end
                valeurs{k} = evalin('base', liste{k});
                if estSerie(valeurs{k})
                    refusees{end + 1} = liste{k}; %#ok<AGROW>
                end
            end
            garder = ~ismember(liste, refusees);
            f = filepath(dd);
            [importees, existantes] = matlibre_sl_importer(f, '', liste(garder), ...
                                                           valeurs(garder), ...
                                                           o.existingVarsAction, nargout < 2);
            refusees = refusees(:);
            if nargout < 3 && ~isempty(refusees)
                warning('SLDD:sldd:UnsupportedVariables', ...
                        'Un dictionnaire de donnees ne range pas de TIMESERIES : %s.', ...
                        strjoin(refusees.', ', '));
            end
            if o.clearWorkspaceVars
                for k = 1:numel(importees)
                    evalin('base', sprintf('clear(''%s'')', importees{k}));
                end
            end
        end
        function listEntry(dd, varargin)
            o = struct('Ascending', true, 'Class', '', 'LastModifiedBy', '', 'Limit', inf, ...
                       'Name', '', 'Section', '', 'SortBy', 'Name');
            o = options(o, varargin, 'LISTENTRY');
            if ~any(strcmp(o.SortBy, {'Name', 'Section', 'LastModified', 'LastModifiedBy'}))
                error('SLDD:sldd:InvalidArguments', ...
                      ['L''option SortBy vaut ''Name'', ''Section'', ''LastModified'' ou ' ...
                       '''LastModifiedBy'' ; pas ''%s''.'], char(o.SortBy));
            end
            f = filepath(dd);
            lignes = cell(0, 6);
            motif = ['^' regexptranslate('wildcard', char(o.Name)) '$'];
            for s = {'Design Data', 'Configurations', 'Other Data'}
                for nom = matlibre_sl_dictionnaire('entrees', f, s{1})
                    [v, origine] = matlibre_sl_dictionnaire('lire', f, s{1}, nom{1});
                    l = {nom{1}, s{1}, matlibre_sl_dictionnaire('statut', origine, s{1}, ...
                                                                nom{1}), ...
                         matlibre_sl_dictionnaire('date', origine, s{1}, nom{1}), ...
                         matlibre_sl_dictionnaire('auteur', origine, s{1}, nom{1}), class(v)};
                    if (isempty(o.Name) || ~isempty(regexp(nom{1}, motif, 'once'))) && ...
                       (isempty(o.Section) || strcmp(o.Section, s{1})) && ...
                       (isempty(o.Class) || strcmp(o.Class, l{6})) && ...
                       (isempty(o.LastModifiedBy) || strcmp(o.LastModifiedBy, l{5}))
                        lignes(end + 1, :) = l; %#ok<AGROW>
                    end
                end
            end
            clefs = lignes(:, strcmp({'Name', 'Section', '', 'LastModified', 'LastModifiedBy'}, ...
                                     o.SortBy));
            if strcmp(o.SortBy, 'LastModified')
                clefs = cellfun(@rang, clefs, 'UniformOutput', false);
            end
            if ~isempty(lignes)
                [~, ordre] = sort(clefs);
                if ~o.Ascending
                    ordre = flip(ordre);
                end
                lignes = lignes(ordre(1:min(end, o.Limit)), :);
            end
            forme = '  %-16s  %-14s  %-9s  %-27s  %-14s  %s\n';
            fprintf(forme, 'Name', 'Section', 'Status', 'LastModified', 'LastModifiedBy', 'Class');
            for k = 1:size(lignes, 1)
                fprintf(forme, lignes{k, :});
            end
        end
        function disp(dd)
            if isempty(dd.Chemin)
                fprintf('  Dictionary delie de son dictionnaire de donnees\n\n');
                return
            end
            sources = '{0x1 cell}';
            if ~isempty(dd.DataSources)
                sources = ['{''' strjoin(dd.DataSources.', ''', ''') '''}'];
            end
            fprintf('  Dictionary with properties:\n\n');
            fprintf('                    DataSources: %s\n', sources);
            fprintf('       HasAccessToBaseWorkspace: %d\n', dd.HasAccessToBaseWorkspace);
            fprintf('    EnableAccessToBaseWorkspace: %d\n', dd.EnableAccessToBaseWorkspace);
            fprintf('              HasUnsavedChanges: %d\n', dd.HasUnsavedChanges);
            fprintf('                NumberOfEntries: %d\n\n', dd.NumberOfEntries);
        end
    end
end

% Les options 'Nom', VALEUR, posées sur la structure O des valeurs par défaut.
function o = options(o, args, qui)
    if mod(numel(args), 2) ~= 0
        error('SLDD:sldd:InvalidArguments', '%s : les options vont par paires.', qui);
    end
    connues = fieldnames(o);
    for k = 1:2:numel(args)
        q = find(strcmpi(connues, char(args{k})), 1);
        if isempty(q)
            error('SLDD:sldd:InvalidArguments', '%s ne connait pas l''option ''%s'' : %s.', ...
                  qui, char(args{k}), strjoin(connues.', ', '));
        end
        o.(connues{q}) = args{k + 1};
    end
end

% Une timeseries, ou une structure qui en a les champs, ne se range pas.
function oui = estSerie(v)
    oui = isa(v, 'timeseries') || ...
          (isstruct(v) && all(isfield(v, {'Time', 'Data', 'TimeInfo', 'DataInfo'})));
end

% '2014-Aug-26 18:42:08.439709' dans un ordre qui suit le temps.
function s = rang(s)
    mois = {'Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'};
    if numel(s) > 8
        s = sprintf('%s%02d%s', s(1:5), find(strcmp(mois, s(6:8)), 1), s(9:end));
    end
end
