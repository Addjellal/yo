classdef TestContentCreationPluginData < matlab.unittest.plugins.plugindata.PluginData
%TESTCONTENTCREATIONPLUGINDATA Ce que reçoivent les méthodes create... d'un greffon.
%   createSharedTestFixture, createTestClassInstance et
%   createTestMethodInstance rendent l'objet que crée le lanceur. Name est
%   le nom de la fixation, de la classe ou du test, ResultDetails de quoi
%   ajouter aux Details des résultats concernés (voir APPEND).
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.TestContentCreationPluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    properties (Dependent, SetAccess = private)
        ResultDetails
    end
    methods
        function d = TestContentCreationPluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.ResultDetails(d)
            v = matlab.unittest.plugins.plugindata.ResultDetails(d.CadreSession, ...
                                                                  d.CadreIndices);
        end
    end
end
