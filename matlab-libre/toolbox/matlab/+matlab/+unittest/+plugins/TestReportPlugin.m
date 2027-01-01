classdef TestReportPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%TESTREPORTPLUGIN Écrit un rapport HTML des tests.
%   P = matlab.unittest.plugins.TestReportPlugin.producingHTML écrit, à la
%   fin de l'exécution, un rapport dans un dossier temporaire, dont il
%   donne le nom ; producingHTML(DOSSIER) l'écrit dans DOSSIER, et
%   producingHTML(FICHIER), où FICHIER finit par « .html », en un seul
%   fichier. Ce qui existe est remplacé. Options :
%      MainFile="index.html"             la page principale du dossier ;
%      Title="MATLAB Test Report"        le titre ;
%      IncludingCommandWindowText=true   y joint ce qui s'est affiché ;
%      IncludingPassingDiagnostics=true  montre aussi ce qui passe ;
%      LoggingLevel=N                    les messages de LOG (1).
%   GENERATEHTMLREPORT de matlab.unittest.TestResult en écrit un depuis des
%   résultats.
%
%   Exemple :
%      nom = [tempname '.html'];
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, matlab.unittest.plugins.TestReportPlugin.producingHTML(nom))
%      r = run(lanceur, testsuite('matlab.unittest.TestCase'));
%      contains(fileread(nom), 'MATLAB Test Report')    % 1
%      delete(nom)
%
%   Voir aussi TESTRUNNER, MATLAB.UNITTEST.TESTRESULT, MATLAB.UNITTEST.PLUGINS.XMLPLUGIN.
    properties (SetAccess = private)
        IncludeCommandWindowText = false
        IncludePassingDiagnostics = false
        LoggingLevel = matlab.automation.Verbosity.Terse
    end
    properties (Access = private)
        Options = struct()
        Entrees = {}
        Copie = false
    end
    methods (Static)
        function plugin = producingHTML(varargin)
            plugin = matlab.unittest.plugins.TestReportPlugin;
            destination = '';
            if mod(numel(varargin), 2) == 1
                destination = varargin{1};
                varargin(1) = [];
                if ~ischar(destination) && ~(isstring(destination) && isscalar(destination))
                    error('MatLibre:unittest:fichier', 'The file or folder name must be text.');
                end
                % Le dossier courant peut changer pendant les tests.
                destination = matlab.unittest.internal.absolu(destination);
            end
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'MainFile', 'index.html', 'Title', 'MATLAB Test Report', ...
                     'IncludingCommandWindowText', false, ...
                     'IncludingPassingDiagnostics', false, 'LoggingLevel', 1});
            plugin.IncludeCommandWindowText = logical(o.IncludingCommandWindowText);
            plugin.IncludePassingDiagnostics = logical(o.IncludingPassingDiagnostics);
            plugin.LoggingLevel = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.LoggingLevel, 0));
            plugin.Options = struct('Destination', destination, 'MainFile', char(o.MainFile), ...
                                    'Title', char(o.Title), 'Commandes', '');
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            s = pluginData.CadreSession;
            if plugin.IncludeCommandWindowText
                matlibre_copieAffichage('debut');
                plugin.Copie = true;
            end
            arret = [];
            try
                runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            catch arret
                % Une assertion fatale : le rapport dit ce qui a tourné.
            end
            o = plugin.Options;
            if plugin.IncludeCommandWindowText
                o.Commandes = matlibre_copieAffichage('fin');
                plugin.Copie = false;
            end
            n = numel(s.Suite);
            groupes = arrayfun(@matlab.unittest.internal.groupe, s.Suite, ...
                               'UniformOutput', false);
            textes = cell(1, n);
            for i = 1:n
                textes{i} = cellfun(@(e) strjoin(cadreLignes(e, 3), newline), ...
                                    plugin.Entrees{i}, 'UniformOutput', false);
            end
            matlab.unittest.internal.rapportHTML(resultats(s, 1:n), reshape(groupes, 1, []), ...
                                                 textes, o);
            if ~isempty(arret)
                rethrow(arret);
            end
        end
    end
    methods (Hidden)
        function donnees = cadreRapporter(plugin)
            donnees = plugin.Entrees;
        end
        function cadreReprendre(plugin, rangs, donnees)
            plugin.Entrees(rangs) = donnees;
        end
        function cadrePreparer(plugin, session, ~)
            session.VeutReussites = session.VeutReussites || plugin.IncludePassingDiagnostics;
            session.NiveauJournal = max(session.NiveauJournal, double(plugin.LoggingLevel));
            plugin.Entrees = repmat({{}}, 1, numel(session.Suite));
            plugin.Copie = false;
        end
        function cadreEnregistrer(plugin, entree, session)
            if matlab.unittest.internal.retenir(entree, true, plugin.IncludePassingDiagnostics, ...
                                                plugin.LoggingLevel)
                for i = session.Indices
                    plugin.Entrees{i}{end + 1} = entree;
                end
            end
        end
        function cadreDegager(plugin)
            if plugin.Copie
                matlibre_copieAffichage('fin');
                plugin.Copie = false;
            end
        end
    end
end
