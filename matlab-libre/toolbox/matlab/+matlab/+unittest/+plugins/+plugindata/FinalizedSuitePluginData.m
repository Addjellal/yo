classdef FinalizedSuitePluginData < matlab.unittest.plugins.plugindata.PluginData
%FINALIZEDSUITEPLUGINDATA Ce que reçoit reportFinalizedSuite.
%   TestSuite et TestResult sont les tests qui ont tourné et leurs
%   résultats, SuiteIndices leurs rangs dans la suite. En parallèle, l'étape
%   a lieu une fois par groupe de tests : Group est le rang du groupe,
%   NumGroups leur nombre, tous deux 1 en série, et CommunicationBuffer le
%   tampon où un greffon reprend ce qu'il y a mis sur l'ouvrier (voir
%   MATLAB.UNITTEST.PLUGINS.PARALLELIZABLE).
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
        CommunicationBuffer
    end
    methods
        function d = FinalizedSuitePluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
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
