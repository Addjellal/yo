classdef TAPPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%TAPPLUGIN Écrit les résultats des tests au format TAP.
%   P = matlab.unittest.plugins.TAPPlugin.producingVersion13 écrit une
%   ligne « ok » ou « not ok » par test, au format Test Anything Protocol
%   version 13, les diagnostics suivant dans un bloc YAML ;
%   producingOriginalFormat, au format d'origine, les diagnostics suivant
%   en commentaires. Tous deux prennent d'abord un FLUX, l'écran par
%   défaut (voir MATLAB.AUTOMATION.STREAMS.TOFILE), puis
%   IncludingPassingDiagnostics=true, pour écrire aussi les vérifications
%   qui passent, LoggingLevel=, le niveau des messages de LOG (1), et
%   OutputDetail=, le détail des diagnostics (3).
%
%   Exemple :
%      nom = [tempname '.tap'];
%      flux = matlab.automation.streams.ToFile(nom);
%      lanceur = testrunner("minimal");
%      addPlugin(lanceur, matlab.unittest.plugins.TAPPlugin.producingVersion13(flux))
%      r = run(lanceur, testsuite('matlab.unittest.TestCase'));
%      strtok(fileread(nom), newline)    % 'TAP version 13'
%      delete(nom)
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.XMLPLUGIN, MATLAB.UNITTEST.PLUGINS.TESTREPORTPLUGIN.
    properties (SetAccess = private)
        IncludePassingDiagnostics = false
        LoggingLevel = matlab.automation.Verbosity.Terse
        OutputDetail = matlab.automation.Verbosity.Detailed
    end
    properties (Access = private)
        Flux
        Version13 = true
        Entrees = {}
    end
    methods (Static)
        function plugin = producingVersion13(varargin)
            plugin = matlab.unittest.plugins.TAPPlugin;
            regler(plugin, varargin);
        end
        function plugin = producingOriginalFormat(varargin)
            plugin = matlab.unittest.plugins.TAPPlugin;
            plugin.Version13 = false;
            regler(plugin, varargin);
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            s = pluginData.CadreSession;
            if plugin.Version13
                ecrire(s, plugin.Flux, 'TAP version 13\n');
            end
            ecrire(s, plugin.Flux, '1..%d\n', numel(s.Suite));
            arret = [];
            try
                runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            catch arret
                % Une assertion fatale : le fichier dit ce qui a tourné.
            end
            if s.Parallele
                % Les groupes finissent dans le désordre, TAP se lit dans
                % l'ordre de la suite.
                for i = find(s.Fini)
                    dire(plugin, s, i);
                end
            end
            if ~isempty(arret)
                rethrow(arret);
            end
        end
        function reportFinalizedResult(plugin, pluginData)
            if ~pluginData.CadreSession.Ouvrier
                dire(plugin, pluginData.CadreSession, pluginData.Index);
            end
            reportFinalizedResult@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
    end
    methods (Access = private)
        function dire(plugin, s, i)
            etat = 'ok';
            fin = '';
            if s.Echoue(i)
                etat = 'not ok';
            elseif s.Incomplet(i)
                % La page ne le montre pas ; c'est ainsi que TAP dit un test
                % sauté.
                fin = [' # SKIP ' strjoin(s.Raisons{i}, ' ')];
            end
            ecrire(s, plugin.Flux, '%s\n', sprintf('%s %d - %s%s', etat, i, s.Suite(i).Name, fin));
            lignes = {};
            for e = plugin.Entrees{i}
                if plugin.Version13
                    lignes = [lignes, yaml(e{1})]; %#ok<AGROW>
                else
                    texte = cadreLignes(e{1}, double(plugin.OutputDetail));
                    texte = strsplit(strjoin(texte, newline), newline, ...
                                     'CollapseDelimiters', false);
                    lignes = [lignes, cellfun(@(l) ['# ' l], texte, ...
                                              'UniformOutput', false)]; %#ok<AGROW>
                end
            end
            if ~isempty(lignes)
                print(plugin.Flux, '%s', sprintf('%s\n', lignes{:}));
            end
            plugin.Entrees{i} = {};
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
        end
        function cadreEnregistrer(plugin, entree, session)
            if plugin.OutputDetail > 0 && ...
                    matlab.unittest.internal.retenir(entree, true, ...
                                                     plugin.IncludePassingDiagnostics, ...
                                                     plugin.LoggingLevel)
                for i = session.Indices
                    plugin.Entrees{i}{end + 1} = entree;
                end
            end
        end
    end
    methods (Access = private)
        function regler(plugin, arguments)
            plugin.Flux = matlab.automation.streams.ToStandardOutput;
            if mod(numel(arguments), 2) == 1
                plugin.Flux = matlab.unittest.internal.exigerFlux(arguments{1});
                arguments(1) = [];
            end
            o = matlab.unittest.internal.optionsNommees(arguments, ...
                    {'IncludingPassingDiagnostics', false, 'LoggingLevel', 1, 'OutputDetail', 3});
            plugin.IncludePassingDiagnostics = logical(o.IncludingPassingDiagnostics);
            plugin.LoggingLevel = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.LoggingLevel, 0));
            plugin.OutputDetail = matlab.automation.Verbosity( ...
                matlab.unittest.internal.niveau(o.OutputDetail, 0));
        end
    end
end

function lignes = yaml(entree)
% Le bloc YAML d'un diagnostic : une entrée par genre, son texte en retrait.
    lieu = strrep(entree.EventLocation, '''', '''''');
    lignes = {'    ---', '    Event:', ...
              sprintf('        Event Name: ''%s''', entree.Event), ...
              sprintf('        Event Location: ''%s''', lieu)};
    for champ = cadreChamps(entree)
        if isempty(champ{1}{2})
            continue;
        end
        texte = strsplit(strjoin(champ{1}{2}, newline), newline, 'CollapseDelimiters', false);
        lignes = [lignes, {['        ' champ{1}{1} ': |']}, ...
                  matlab.unittest.internal.marge(texte, 12)]; %#ok<AGROW>
    end
    lignes{end + 1} = '    ...';
end
