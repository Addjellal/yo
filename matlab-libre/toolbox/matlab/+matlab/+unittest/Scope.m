classdef Scope
%SCOPE Ce qui tournait quand un événement de test a eu lieu.
%   La propriété EventScope d'un enregistrement de diagnostic vaut
%   matlab.unittest.Scope.TestMethod (un test), TestClass (la mise en place
%   ou le rangement d'une classe) ou SharedTestFixture (une fixation
%   partagée).
%
%   Exemple :
%      char(matlab.unittest.Scope.TestMethod)    % 'TestMethod'
%
%   Voir aussi MATLAB.UNITTEST.PLUGINS.DIAGNOSTICSRECORDINGPLUGIN.
    enumeration
        SharedTestFixture
        TestClass
        TestMethod
    end
end
