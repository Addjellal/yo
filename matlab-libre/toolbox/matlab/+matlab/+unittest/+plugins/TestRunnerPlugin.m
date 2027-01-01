classdef (Abstract) TestRunnerPlugin < handle & matlab.mixin.Heterogeneous
%TESTRUNNERPLUGIN Classe de base des greffons d'un lanceur de tests.
%   Un greffon s'ajoute à un lanceur par addPlugin et prolonge les étapes
%   d'une exécution. Ceux de MatLibre sont dans matlab.unittest.plugins :
%   TestRunProgressPlugin, DiagnosticsOutputPlugin,
%   DiagnosticsRecordingPlugin, LoggingPlugin, StopOnFailuresPlugin,
%   FailOnWarningsPlugin, XMLPlugin, TAPPlugin, TestReportPlugin,
%   CodeCoveragePlugin.
%
%   Le sien dérive de cette classe et surcharge, dans un bloc « methods
%   (Access = protected) », les étapes qu'il lui faut. Chacune reçoit le
%   greffon et un matlab.unittest.plugins.plugindata.PluginData, et doit
%   appeler la méthode de même nom de sa superclasse, qui fait le travail :
%
%      runSession                 toute la session
%        runTestSuite             la suite
%          createSharedTestFixture, setupSharedTestFixture
%          runTestClass           les tests d'une classe ou d'un fichier
%            createTestClassInstance, setupTestClass
%            runTest              un test
%              createTestMethodInstance, setupTestMethod
%              runTestMethod      la méthode de test
%              teardownTestMethod
%            teardownTestClass
%          teardownSharedTestFixture
%          reportFinalizedResult  un résultat est définitif
%        reportFinalizedSuite     tous le sont
%
%   Les méthodes create... rendent la fixation ou l'objet de test, auquel
%   le greffon peut attacher des écouteurs. De plusieurs greffons, le
%   premier ajouté entoure les suivants. Un greffon qui doit marcher en
%   parallèle dérive aussi de matlab.unittest.plugins.Parallelizable.
%
%   Exemple :
%      lanceur = matlab.unittest.TestRunner.withNoPlugins;
%      p = matlab.unittest.plugins.DiagnosticsOutputPlugin;
%      isa(p, 'matlab.unittest.plugins.TestRunnerPlugin')    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTRUNNER, MATLAB.UNITTEST.PLUGINS.PLUGINDATA.PLUGINDATA.
    methods (Access = protected)
        function runSession(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'runSession');
        end
        function runTestSuite(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'runTestSuite');
        end
        function objet = createSharedTestFixture(plugin, pluginData) %#ok<INUSL>
            objet = cadreSuivant(pluginData, 'createSharedTestFixture');
        end
        function setupSharedTestFixture(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'setupSharedTestFixture');
        end
        function runTestClass(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'runTestClass');
        end
        function objet = createTestClassInstance(plugin, pluginData) %#ok<INUSL>
            objet = cadreSuivant(pluginData, 'createTestClassInstance');
        end
        function setupTestClass(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'setupTestClass');
        end
        function runTest(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'runTest');
        end
        function objet = createTestMethodInstance(plugin, pluginData) %#ok<INUSL>
            objet = cadreSuivant(pluginData, 'createTestMethodInstance');
        end
        function setupTestMethod(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'setupTestMethod');
        end
        function runTestMethod(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'runTestMethod');
        end
        function teardownTestMethod(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'teardownTestMethod');
        end
        function teardownTestClass(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'teardownTestClass');
        end
        function teardownSharedTestFixture(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'teardownSharedTestFixture');
        end
        function reportFinalizedResult(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'reportFinalizedResult');
        end
        function reportFinalizedSuite(plugin, pluginData) %#ok<INUSL>
            cadreSuivant(pluginData, 'reportFinalizedSuite');
        end
    end
    methods (Sealed, Hidden)
        function varargout = cadreEtape(plugin, etape, pluginData)
            [varargout{1:nargout}] = plugin.(etape)(pluginData);
        end
    end
    % Ce dont les greffons de MatLibre se servent, sans passer par les
    % événements de chaque objet.
    methods (Hidden)
        function cadrePreparer(plugin, session, lanceur) %#ok<INUSD>
            % Avant la session : ce que le greffon demande.
        end
        function cadreEnregistrer(plugin, entree, session) %#ok<INUSD>
            % Un diagnostic : qualification, erreur ou message de log.
        end
        function cadreEvaluer(plugin, genre, nom, session) %#ok<INUSD>
            % Une méthode, ou un rangement, va passer.
        end
        function cadreDegager(plugin) %#ok<MANU>
            % Après la session, même interrompue : rendre ce qui a été pris.
        end
        % En parallèle : ce que la copie du greffon rapporte d'un ouvrier,
        % que l'original reprend, RANGS étant ceux des tests du groupe ; et le
        % flux où il écrit, [] s'il n'en a pas.
        function donnees = cadreRapporter(plugin) %#ok<MANU>
            donnees = [];
        end
        function cadreReprendre(plugin, rangs, donnees) %#ok<INUSD>
        end
        function flux = cadreFlux(plugin) %#ok<MANU>
            flux = [];
        end
    end
end
