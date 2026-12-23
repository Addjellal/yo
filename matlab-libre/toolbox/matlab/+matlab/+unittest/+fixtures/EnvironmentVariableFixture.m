classdef EnvironmentVariableFixture < matlab.unittest.fixtures.Fixture
%ENVIRONMENTVARIABLEFIXTURE Pose une variable d'environnement, le temps d'un test.
%   F = matlab.unittest.fixtures.EnvironmentVariableFixture(NOM, VALEUR)
%   donne VALEUR à la variable d'environnement NOM quand on l'installe ; le
%   démontage lui rend sa valeur d'avant, ou l'efface si elle n'existait
%   pas. F.Name et F.Value sont des chaînes.
%
%   Exemple :
%      f = matlab.unittest.fixtures.EnvironmentVariableFixture('ESSAI_ENV', 'oui');
%      applyAndRun(f, @() disp(getenv('ESSAI_ENV')))    % oui
%      isenv('ESSAI_ENV')    % 0
%
%   Voir aussi SETENV, GETENV, ISENV, UNSETENV, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = immutable)
        Name = ""
        Value = ""
    end
    methods
        function fixture = EnvironmentVariableFixture(nom, valeur)
            fixture.Name = string(nom);
            fixture.Value = string(valeur);
            if ~isscalar(fixture.Name) || ~isscalar(fixture.Value) || strlength(fixture.Name) == 0
                error('MatLibre:unittest:variableEnvironnement', ...
                      'The name and the value of an environment variable must be scalar text.');
            end
        end
        function setup(fixture)
            nom = char(fixture.Name);
            if isenv(nom)
                addTeardown(fixture, @setenv, nom, getenv(nom));
                fixture.TeardownDescription = sprintf( ...
                    'Restored the environment variable "%s" to its original value.', nom);
            else
                addTeardown(fixture, @unsetenv, nom);
                fixture.TeardownDescription = sprintf( ...
                    'Unset the environment variable "%s".', nom);
            end
            setenv(nom, char(fixture.Value));
            fixture.SetupDescription = sprintf('Set the environment variable "%s" to "%s".', ...
                                               nom, char(fixture.Value));
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = fixture.Name == autre.Name && fixture.Value == autre.Value;
        end
    end
end
