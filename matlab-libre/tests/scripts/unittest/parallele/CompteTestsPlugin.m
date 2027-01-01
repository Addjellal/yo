classdef CompteTestsPlugin < matlab.unittest.plugins.TestRunnerPlugin & ...
        matlab.unittest.plugins.Parallelizable
% Un greffon comme celui de la page « Run Tests in Parallel with Custom
% Plugin » : chaque ouvrier compte, l'appelant additionne.
    properties
        Total = 0
        Groupes = []
        Rangs = []
        Index = []
        Muet = false
        EnSerie = false
        Lus = {}
    end
    properties (Access = private)
        Compte = 0
        Vus = []
    end
    methods
        function oui = supportsParallel(plugin)
            oui = ~plugin.EnSerie;
        end
    end
    methods (Access = protected)
        function runSession(plugin, pluginData)
            plugin.Total = 0;
            fprintf('## Running a total of %d tests\n', numel(pluginData.TestSuite));
            runSession@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            fprintf('## Done running tests\n');
        end
        function runTestSuite(plugin, pluginData)
            plugin.Compte = 0;
            plugin.Vus = [];
            fprintf('### Group %d of %d\n', pluginData.Group, pluginData.NumGroups);
            runTestSuite@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
            if ~plugin.Muet
                plugin.storeIn(pluginData.CommunicationBuffer, 'remplace');
                plugin.storeIn(pluginData.CommunicationBuffer, ...
                               struct('Compte', plugin.Compte, 'Vus', plugin.Vus));
            end
        end
        function runTest(plugin, pluginData)
            plugin.Compte = plugin.Compte + 1;
            runTest@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
        function reportFinalizedResult(plugin, pluginData)
            plugin.Vus(end + 1) = pluginData.Index;
            reportFinalizedResult@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
        function reportFinalizedSuite(plugin, pluginData)
            lu = plugin.retrieveFrom(pluginData.CommunicationBuffer, ...
                                     DefaultData=struct('Compte', 0, 'Vus', []));
            plugin.Total = plugin.Total + lu.Compte;
            plugin.Index = [plugin.Index, lu.Vus];
            plugin.Groupes(end + 1) = pluginData.Group;
            plugin.Rangs = [plugin.Rangs, pluginData.SuiteIndices];
            plugin.Lus{end + 1} = {pluginData.TestResult.Name};
            reportFinalizedSuite@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
    end
end
