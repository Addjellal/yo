classdef TestSuiteRunPluginData < matlab.unittest.plugins.plugindata.RunPluginData
%TESTSUITERUNPLUGINDATA Ce que reçoit runTestSuite.
%   Les propriétés de RunPluginData, plus NumGroups, le nombre de groupes
%   entre lesquels la suite est partagée, et Group, le rang de celui-ci :
%   MatLibre lance les tests en série, tous deux valent 1.
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.TestSuiteRunPluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.PLUGINDATA.RUNPLUGINDATA, TESTRUNNER.
    properties (Dependent, SetAccess = private)
        NumGroups
        Group
    end
    methods
        function d = TestSuiteRunPluginData(varargin)
            d@matlab.unittest.plugins.plugindata.RunPluginData(varargin{:});
        end
        function v = get.NumGroups(d)
            v = 1;
        end
        function v = get.Group(d)
            v = 1;
        end
    end
end
