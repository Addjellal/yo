classdef CodeCoveragePlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%CODECOVERAGEPLUGIN Mesure ce que des tests font tourner d'un code.
%   P = matlab.unittest.plugins.CodeCoveragePlugin.forFile(FICHIERS) compte,
%   pendant les tests, combien de fois tourne chaque instruction, et chaque
%   fonction, de ces fichiers .m, puis écrit un rapport HTML.
%   forFolder(DOSSIERS) le fait pour les fichiers .m d'un dossier, et avec
%   IncludingSubfolders=true de ses sous-dossiers ; forNamespace(NOMS) pour
%   ceux d'un espace de noms, et avec IncludingInnerNamespaces=true de ceux
%   qu'il contient. forPackage en est l'ancien nom.
%
%   Producing=FORMAT choisit ce qu'on en fait, parmi ceux de
%   matlab.unittest.plugins.codecoverage : CoverageReport, un rapport HTML ;
%   CoberturaFormat, un fichier XML ; CoverageResult, un résultat à lire par
%   programme ; ou un tableau de plusieurs. MetricLevel="statement" est le
%   seul niveau mesuré : les instructions et les fonctions.
%
%   Dans un même lanceur, deux de ces greffons doivent viser des fichiers
%   différents. Un fichier qui ne s'analyse pas est laissé de côté, avec un
%   avertissement.
%
%   Exemple :
%      format = matlab.unittest.plugins.codecoverage.CoverageResult;
%      p = matlab.unittest.plugins.CodeCoveragePlugin.forFile( ...
%              which('strjoin'), Producing=format);
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, p)
%      run(lanceur, testsuite('matlab.unittest.TestCase'));
%      numel(format.Result)    % 1
%
%   Voir aussi RUNTESTS, TESTRUNNER, MATLAB.COVERAGE.RESULT,
%   MATLAB.UNITTEST.PLUGINS.CODECOVERAGE.COVERAGEREPORT.
    properties (Access = private)
        % Des fichiers et des dossiers, et s'il faut descendre dans ceux-ci.
        Sources = {}
        Descendre = false
        Formats = {}
        Fichiers = {}
        Mesure = 0
    end
    methods (Static)
        function plugin = forFile(fichiers, varargin)
            fichiers = lireNoms(fichiers, 'file');
            for k = 1:numel(fichiers)
                fichiers{k} = trouverFichier(fichiers{k});
            end
            plugin = construire(matlab.unittest.plugins.CodeCoveragePlugin, fichiers, varargin, ...
                                '');
        end
        function plugin = forFolder(dossiers, varargin)
            dossiers = lireNoms(dossiers, 'folder');
            for k = 1:numel(dossiers)
                if ~isfolder(dossiers{k})
                    error('MatLibre:unittest:dossierAbsent', ...
                          'The folder ''%s'' does not exist.', dossiers{k});
                end
                dossiers{k} = matlab.unittest.internal.absolu(dossiers{k});
            end
            plugin = construire(matlab.unittest.plugins.CodeCoveragePlugin, dossiers, varargin, ...
                                'IncludingSubfolders');
        end
        function plugin = forNamespace(noms, varargin)
            noms = lireNoms(noms, 'namespace');
            dossiers = {};
            for k = 1:numel(noms)
                dossiers = [dossiers, dossiersDe(noms{k})]; %#ok<AGROW>
            end
            for k = 1:2:numel(varargin) - 1
                if strcmpi(char(varargin{k}), 'IncludingSubpackages')
                    varargin{k} = 'IncludingInnerNamespaces';
                end
            end
            plugin = construire(matlab.unittest.plugins.CodeCoveragePlugin, dossiers, varargin, ...
                                'IncludingInnerNamespaces');
        end
        function plugin = forPackage(noms, varargin)
            plugin = matlab.unittest.plugins.CodeCoveragePlugin.forNamespace(noms, varargin{:});
        end
    end
    methods (Static, Hidden)
        function plugin = cadrePour(sources, formats)
            % ReportCoverageFor de RUNTESTS : des fichiers et des dossiers
            % mêlés. FORMATS est une cellule.
            sources = lireNoms(sources, 'file or folder');
            for k = 1:numel(sources)
                if isfolder(sources{k})
                    sources{k} = matlab.unittest.internal.absolu(sources{k});
                else
                    sources{k} = trouverFichier(sources{k});
                end
            end
            plugin = matlab.unittest.plugins.CodeCoveragePlugin;
            plugin.Sources = sources;
            plugin.Formats = formats;
        end
    end
    methods (Access = private)
        function plugin = construire(plugin, sources, options, descendre)
            connues = {'Producing', [], 'MetricLevel', 'statement'};
            if ~isempty(descendre)
                connues = [connues, {descendre, false}];
            end
            o = matlab.unittest.internal.optionsNommees(options, connues);
            niveau = char(o.MetricLevel);
            if any(strcmpi(niveau, {'decision', 'condition', 'mcdc'}))
                error('MatLibre:unittest:couverture', ...
                      'MatLibre does not measure ''%s'' coverage. Use MetricLevel="statement".', ...
                      niveau);
            elseif ~strcmpi(niveau, 'statement')
                error('MatLibre:unittest:couverture', 'Unknown metric level ''%s''.', niveau);
            end
            plugin.Sources = sources;
            plugin.Descendre = ~isempty(descendre) && logical(o.(descendre));
            if isempty(o.Producing)
                plugin.Formats = {matlab.unittest.plugins.codecoverage.CoverageReport};
                return;
            end
            if ~isa(o.Producing, 'matlab.unittest.plugins.codecoverage.CoverageFormat')
                error('MatLibre:unittest:couverture', ...
                      ['The Producing argument must be a ' ...
                       'matlab.unittest.plugins.codecoverage.CoverageFormat array.']);
            end
            for k = 1:numel(o.Producing)
                plugin.Formats{k} = o.Producing(k);
            end
        end
        function fichiers = lister(plugin)
            fichiers = {};
            for source = plugin.Sources
                if isfolder(source{1})
                    fichiers = [fichiers, sousFichiers(source{1}, plugin.Descendre)]; %#ok<AGROW>
                else
                    fichiers{end + 1} = source{1}; %#ok<AGROW>
                end
            end
            fichiers = unique(fichiers, 'stable');
        end
        function commencer(plugin)
            gardes = true(1, numel(plugin.Fichiers));
            for k = 1:numel(plugin.Fichiers)
                try
                    m = matlibre_couverture('debut', plugin.Fichiers(k));
                    matlibre_couverture('fin', m);
                catch err
                    gardes(k) = false;
                    warning('MatLibre:unittest:couverture', ...
                            'Unable to collect coverage for the file ''%s'': %s', ...
                            plugin.Fichiers{k}, err.message);
                end
            end
            plugin.Mesure = matlibre_couverture('debut', plugin.Fichiers(gardes));
        end
        function produire(plugin)
            mesures = matlibre_couverture('fin', plugin.Mesure);
            plugin.Mesure = 0;
            resultats = matlab.coverage.Result.empty(1, 0);
            for k = 1:numel(mesures)
                resultats(k) = matlab.coverage.Result(mesures{k});
            end
            for k = 1:numel(plugin.Formats)
                cadreProduire(plugin.Formats{k}, resultats);
            end
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            commencer(plugin);
            arret = [];
            try
                runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            catch arret
                % Une assertion fatale : le rapport dit ce qui a tourné.
            end
            produire(plugin);
            if ~isempty(arret)
                rethrow(arret);
            end
        end
    end
    methods (Hidden)
        function cadrePreparer(plugin, session, lanceur)
            plugin.Mesure = 0;
            if session.Ouvrier
                return;   % la mesure de l'appelant suit les ouvriers
            end
            plugin.Fichiers = lister(plugin);
            for g = lanceur.Greffons
                if g{1} == plugin
                    break;
                elseif isa(g{1}, 'matlab.unittest.plugins.CodeCoveragePlugin')
                    communs = intersect(g{1}.Fichiers, plugin.Fichiers);
                    if ~isempty(communs)
                        error('MatLibre:unittest:couverture', ...
                              ['The file ''%s'' is covered by more than one ' ...
                               'CodeCoveragePlugin. Pass an array of formats to a single ' ...
                               'plugin instead.'], communs{1});
                    end
                end
            end
        end
        function cadreDegager(plugin)
            if plugin.Mesure > 0
                matlibre_couverture('fin', plugin.Mesure);
                plugin.Mesure = 0;
            end
        end
    end
end

function noms = lireNoms(noms, genre)
    if ischar(noms) || isstring(noms) || iscellstr(noms)
        noms = reshape(cellstr(noms), 1, []);
    else
        noms = {};
    end
    if isempty(noms) || any(cellfun(@isempty, noms))
        error('MatLibre:unittest:couverture', 'The %s name must be nonempty text.', genre);
    end
end

function fichier = trouverFichier(nom)
    fichier = nom;
    if ~isfile(nom)
        % Un nom du chemin de recherche ; WHICH dit « built-in (...) » d'une
        % fonction native.
        fichier = char(which(nom));
    end
    if ~isfile(fichier)
        error('MatLibre:unittest:couverture', 'The file ''%s'' does not exist.', nom);
    end
    [~, ~, extension] = fileparts(fichier);
    if ~strcmpi(extension, '.m')
        error('MatLibre:unittest:couverture', ...
              'The file ''%s'' must have a .m extension.', nom);
    end
    fichier = matlab.unittest.internal.absolu(fichier);
end

function fichiers = sousFichiers(dossier, descendre)
    contenu = dir(dossier);
    noms = {contenu.name};
    dossiers = [contenu.isdir];
    fichiers = sort(noms(~dossiers & endsWith(noms, '.m', 'IgnoreCase', true)));
    fichiers = cellfun(@(n) fullfile(dossier, n), fichiers, 'UniformOutput', false);
    if descendre
        for sous = sort(noms(dossiers & ~startsWith(noms, '.')))
            fichiers = [fichiers, sousFichiers(fullfile(dossier, sous{1}), true)]; %#ok<AGROW>
        end
    end
end

function dossiers = dossiersDe(nom)
% Les dossiers « +a/+b » de l'espace de noms « a.b » : il peut en avoir
% plusieurs sur le chemin.
    morceaux = strcat('+', strsplit(nom, '.'));
    racines = unique([{pwd}, strsplit(path, pathsep)], 'stable');
    dossiers = {};
    for racine = racines
        candidat = fullfile(racine{1}, morceaux{:});
        if isfolder(candidat)
            dossiers{end + 1} = matlab.unittest.internal.absolu(candidat); %#ok<AGROW>
        end
    end
    if isempty(dossiers)
        error('MatLibre:unittest:couverture', 'The namespace ''%s'' does not exist.', nom);
    end
end
