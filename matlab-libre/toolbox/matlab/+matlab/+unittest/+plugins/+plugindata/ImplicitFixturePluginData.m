classdef ImplicitFixturePluginData < matlab.unittest.plugins.plugindata.PluginData
%IMPLICITFIXTUREPLUGINDATA Ce que reçoivent les méthodes d'un greffon autour d'une mise en place.
%   setupTestClass, teardownTestClass, setupTestMethod et
%   teardownTestMethod : Name est le nom de la classe ou du test, et
%   ResultDetails de quoi ajouter aux Details des résultats concernés (voir
%   APPEND).
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.ImplicitFixturePluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN.
    properties (Dependent, SetAccess = private)
        ResultDetails
    end
    methods
        function d = ImplicitFixturePluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.ResultDetails(d)
            v = matlab.unittest.plugins.plugindata.ResultDetails(d.CadreSession, ...
                                                                  d.CadreIndices);
        end
    end
end
