classdef TestRunProgressPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
%TESTRUNPROGRESSPLUGIN Écrit l'avancement d'une exécution de tests.
%   P = matlab.unittest.plugins.TestRunProgressPlugin.withVerbosity(NIVEAU)
%   écrit, au niveau 1 ("Terse"), un point par test ; au niveau 2
%   ("Concise"), celui de RUNTESTS, « Running » et « Done » autour de
%   chaque classe et de chaque fixation partagée ; au niveau 3
%   ("Detailed"), chaque test et sa durée ; au niveau 4 ("Verbose"), chaque
%   méthode appelée. withVerbosity(NIVEAU, FLUX) écrit dans FLUX, un
%   matlab.automation.streams.OutputStream.
%
%   Exemple :
%      p = matlab.unittest.plugins.TestRunProgressPlugin.withVerbosity("Terse");
%      lanceur = matlab.unittest.TestRunner.withNoPlugins;
%      addPlugin(lanceur, p)
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSOUTPUTPLUGIN.
    properties (Access = private)
        Niveau = 2
        Flux
    end
    methods (Static)
        function plugin = withVerbosity(niveau, flux)
            plugin = matlab.unittest.plugins.TestRunProgressPlugin;
            plugin.Niveau = matlab.unittest.internal.niveau(niveau, 0);
            if nargin < 2
                flux = matlab.automation.streams.ToStandardOutput;
            end
            plugin.Flux = matlab.unittest.internal.exigerFlux(flux);
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            finirPoints(pluginData.CadreSession, plugin.Flux);
        end
        function setupSharedTestFixture(plugin, pluginData)
            annoncer(plugin, pluginData, 2, 'Setting up %s\n', pluginData.Name);
            setupSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            conclure(plugin, pluginData, 'Done setting up %s');
        end
        function teardownSharedTestFixture(plugin, pluginData)
            annoncer(plugin, pluginData, 2, 'Tearing down %s\n', pluginData.Name);
            teardownSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            conclure(plugin, pluginData, 'Done tearing down %s');
        end
        function runTestClass(plugin, pluginData)
            debut = tic;
            detaille = plugin.Niveau > 2;
            annoncer(plugin, pluginData, 2, '%sRunning %s\n', blanks(detaille), pluginData.Name);
            runTestClass@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            if detaille
                annoncer(plugin, pluginData, 2, ' Done %s in %.5g seconds\n__________\n\n', ...
                         pluginData.Name, toc(debut));
            else
                annoncer(plugin, pluginData, 2, 'Done %s\n__________\n\n', pluginData.Name);
            end
        end
        function setupTestClass(plugin, pluginData)
            debut = tic;
            annoncer(plugin, pluginData, 3, '  Setting up %s\n', pluginData.Name);
            setupTestClass@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            annoncer(plugin, pluginData, 3, '  Done setting up %s in %.5g seconds\n', ...
                     pluginData.Name, toc(debut));
        end
        function teardownTestClass(plugin, pluginData)
            debut = tic;
            annoncer(plugin, pluginData, 3, '  Tearing down %s\n', pluginData.Name);
            teardownTestClass@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            annoncer(plugin, pluginData, 3, '  Done tearing down %s in %.5g seconds\n', ...
                     pluginData.Name, toc(debut));
        end
        function runTest(plugin, pluginData)
            debut = tic;
            annoncer(plugin, pluginData, 3, '   Running %s\n', pluginData.Name);
            runTest@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            annoncer(plugin, pluginData, 3, '   Done %s in %.5g seconds\n', ...
                     pluginData.Name, toc(debut));
            if plugin.Niveau == 1 || plugin.Niveau == 2
                point(pluginData.CadreSession, plugin.Flux);
            end
        end
    end
    methods (Hidden)
        function flux = cadreFlux(plugin)
            flux = plugin.Flux;
        end
        function cadrePreparer(plugin, session, ~)
            session.VeutEvaluations = session.VeutEvaluations || plugin.Niveau > 3;
        end
        function cadreEvaluer(plugin, genre, nom, session)
            if plugin.Niveau > 3
                ecrire(session, plugin.Flux, '    Evaluating %s: %s\n', genre, nom);
            end
        end
    end
    methods (Access = private)
        function annoncer(plugin, pluginData, niveau, varargin)
            if plugin.Niveau >= niveau
                ecrire(pluginData.CadreSession, plugin.Flux, varargin{:});
            end
        end
        function conclure(plugin, pluginData, format)
            fin = '';
            if ~isempty(pluginData.Description)
                fin = [': ' pluginData.Description];
            end
            annoncer(plugin, pluginData, 2, [format '%s\n__________\n\n'], pluginData.Name, fin);
        end
    end
end
