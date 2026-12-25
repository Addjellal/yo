classdef RunPluginData < matlab.unittest.plugins.plugindata.PluginData
%RUNPLUGINDATA Ce que reçoivent runSession, runTestClass, runTest et runTestMethod.
%   Name est le nom de ce qui tourne, TestSuite les tests concernés,
%   TestResult leurs résultats, à jour après l'appel de la superclasse, et
%   ResultDetails de quoi ajouter à leurs Details (voir APPEND).
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.RunPluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN, MATLAB.UNITTEST.TESTRESULT.
    properties (Dependent, SetAccess = private)
        TestSuite
        TestResult
        ResultDetails
    end
    methods
        function d = RunPluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.TestSuite(d)
            v = d.CadreSession.Suite(d.CadreIndices);
        end
        function v = get.TestResult(d)
            v = resultats(d.CadreSession, d.CadreIndices);
        end
        function v = get.ResultDetails(d)
            v = matlab.unittest.plugins.plugindata.ResultDetails(d.CadreSession, ...
                                                                  d.CadreIndices);
        end
    end
end
