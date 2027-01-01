classdef TestSuiteRunPluginData < matlab.unittest.plugins.plugindata.RunPluginData
%TESTSUITERUNPLUGINDATA Ce que reçoit runTestSuite.
%   Les propriétés de RunPluginData, plus NumGroups, le nombre de groupes
%   entre lesquels la suite est partagée, et Group, le rang de celui-ci :
%   tous deux valent 1 quand les tests tournent en série.
%   CommunicationBuffer est le tampon par où un greffon fait passer ses
%   données à reportFinalizedSuite (voir
%   MATLAB.UNITTEST.PLUGINS.PARALLELIZABLE).
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.TestSuiteRunPluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.PLUGINDATA.RUNPLUGINDATA, TESTRUNNER.
    properties (Dependent, SetAccess = private)
        NumGroups
        Group
        CommunicationBuffer
    end
    methods
        function d = TestSuiteRunPluginData(varargin)
            d@matlab.unittest.plugins.plugindata.RunPluginData(varargin{:});
        end
        function v = get.NumGroups(d)
            v = d.CadreSession.NombreGroupes;
        end
        function v = get.Group(d)
            v = d.CadreSession.Groupe;
        end
        function v = get.CommunicationBuffer(d)
            v = d.CadreSession.Tampon;
        end
    end
end
