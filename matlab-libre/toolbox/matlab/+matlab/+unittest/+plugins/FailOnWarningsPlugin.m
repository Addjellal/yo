classdef FailOnWarningsPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%FAILONWARNINGSPLUGIN Fait échouer un test qui émet un avertissement.
%   P = matlab.unittest.plugins.FailOnWarningsPlugin note un échec de
%   vérification pour chaque test, mise en place de classe ou fixation
%   partagée qui émet un avertissement, sauf si celui-ci est éteint, ou
%   jugé par une vérification (verifyWarning, verifyWarningFree,
%   IssuesWarnings, IssuesNoWarnings). Ignoring=IDENTIFIANTS, un tableau de
%   chaînes ou une cellule, en laisse passer. RUNTESTS(..., Strict=true)
%   l'ajoute.
%
%   Exemple :
%      p = matlab.unittest.plugins.FailOnWarningsPlugin(Ignoring="essai:bruit");
%      p.Ignore    % {'essai:bruit'}
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, RUNTESTS, WARNING, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Ignore = {}
    end
    properties (Access = private)
        Ecoutes = []
    end
    methods
        function plugin = FailOnWarningsPlugin(varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, {'Ignoring', {}});
            plugin.Ignore = reshape(cellstr(o.Ignoring), 1, []);
        end
    end
    methods (Access = protected)
        function setupSharedTestFixture(plugin, pluginData)
            ecouter(plugin);
            setupSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            juger(plugin, pluginData);
        end
        function teardownSharedTestFixture(plugin, pluginData)
            ecouter(plugin);
            teardownSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            juger(plugin, pluginData);
        end
        function setupTestClass(plugin, pluginData)
            ecouter(plugin);
            setupTestClass@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            juger(plugin, pluginData);
        end
        function teardownTestClass(plugin, pluginData)
            ecouter(plugin);
            teardownTestClass@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            juger(plugin, pluginData);
        end
        % De la mise en place d'un test à la fin de ses rangements.
        function setupTestMethod(plugin, pluginData)
            ecouter(plugin);
            setupTestMethod@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
        function teardownTestMethod(plugin, pluginData)
            teardownTestMethod@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            juger(plugin, pluginData);
        end
    end
    methods (Hidden)
        function cadrePreparer(plugin, ~, ~)
            plugin.Ecoutes = [];
        end
        function cadreDegager(plugin)
            for ecoute = fliplr(plugin.Ecoutes)
                matlibre_avertissements('fin', ecoute);
            end
            plugin.Ecoutes = [];
        end
    end
    methods (Access = private)
        function ecouter(plugin)
            plugin.Ecoutes(end + 1) = matlibre_avertissements('debut');
        end
        function juger(plugin, pluginData)
            [identifiants, messages, piles] = ...
                matlibre_avertissements('restants', plugin.Ecoutes(end));
            plugin.Ecoutes(end) = [];
            objet = pluginData.CadreSession.Courant;
            cadre = {};
            for k = 1:numel(identifiants)
                if any(strcmp(plugin.Ignore, identifiants{k}))
                    continue;
                end
                [~, lieux] = matlab.unittest.internal.pileDeTest(piles{k}, '', {class(objet)});
                filet = repmat('-', 1, numel(identifiants{k}));
                cadre = [cadre, {['    ' filet], ['    ' identifiants{k}], ['    ' filet]}, ...
                         matlab.unittest.internal.marge(strsplit(messages{k}, newline), 4), ...
                         matlab.unittest.internal.marge(lieux, 8)]; %#ok<AGROW>
            end
            if ~isempty(cadre)
                cadreEchouer(objet, 'verifyThat', ...
                             [{[pluginData.Name ' issued warnings:']}, cadre], {}, {});
            end
        end
    end
end
