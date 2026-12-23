classdef SharedTestFixturePluginData < matlab.unittest.plugins.plugindata.PluginData
%SHAREDTESTFIXTUREPLUGINDATA Ce que reçoit un greffon autour d'une fixation partagée.
%   setupSharedTestFixture et teardownSharedTestFixture : Name est le nom
%   de la fixation, Description ce qu'elle dit avoir fait, posé quand la
%   superclasse a rendu la main, et ResultDetails de quoi ajouter aux
%   Details des résultats concernés (voir APPEND).
%
%   Exemple :
%      d = matlab.unittest.plugins.plugindata.SharedTestFixturePluginData;
%      isa(d, 'matlab.unittest.plugins.plugindata.PluginData')    % 1
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.TESTRUNNERPLUGIN, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (Dependent, SetAccess = private)
        Description
        ResultDetails
    end
    methods
        function d = SharedTestFixturePluginData(varargin)
            d@matlab.unittest.plugins.plugindata.PluginData(varargin{:});
        end
        function v = get.Description(d)
            v = d.CadreSession.Description;
        end
        function v = get.ResultDetails(d)
            v = matlab.unittest.plugins.plugindata.ResultDetails(d.CadreSession, ...
                                                                  d.CadreIndices);
        end
    end
end
