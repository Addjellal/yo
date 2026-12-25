classdef FinalizedSuitePluginData < matlab.unittest.plugins.plugindata.PluginData
%FINALIZEDSUITEPLUGINDATA Ce que reçoit reportFinalizedSuite.
%   TestSuite et TestResult sont les tests qui ont tourné et leurs
%   résultats, SuiteIndices leurs rangs dans la suite ; NumGroups et Group
%   valent 1, MatLibre lançant les tests en série.
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.FinalizedSuitePluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN, MATLAB.UNITTEST.TESTRESULT.
    properties (Dependent, SetAccess = private)
        NumGroups
        Group
        SuiteIndices
        TestSuite
        TestResult
    end
    methods
        function d = FinalizedSuitePluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.NumGroups(d)
            v = 1;
        end
        function v = get.Group(d)
            v = 1;
        end
        function v = get.SuiteIndices(d)
            v = d.CadreIndices;
        end
        function v = get.TestSuite(d)
            v = d.CadreSession.Suite(d.CadreIndices);
        end
        function v = get.TestResult(d)
            v = resultats(d.CadreSession, d.CadreIndices);
        end
    end
end
