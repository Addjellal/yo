classdef FinalizedResultPluginData < matlab.unittest.plugins.plugindata.PluginData
%FINALIZEDRESULTPLUGINDATA Ce que reçoit reportFinalizedResult.
%   Index est le rang, dans la suite, d'un test dont le résultat ne
%   changera plus, TestSuite ce test, et TestResult son résultat.
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.FinalizedResultPluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN, MATLAB.UNITTEST.TESTRESULT.
    properties (Dependent, SetAccess = private)
        Index
        TestSuite
        TestResult
    end
    methods
        function d = FinalizedResultPluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.Index(d)
            v = d.CadreSession.Rangs(d.CadreIndices);
        end
        function v = get.TestSuite(d)
            v = d.CadreSession.Suite(d.CadreIndices);
        end
        function v = get.TestResult(d)
            v = resultats(d.CadreSession, d.CadreIndices);
        end
    end
end
