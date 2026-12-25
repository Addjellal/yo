classdef SuppressedWarningsFixture < matlab.unittest.fixtures.Fixture
%SUPPRESSEDWARNINGSFIXTURE Éteint des avertissements, le temps d'un test.
%   F = matlab.unittest.fixtures.SuppressedWarningsFixture(IDENTIFIANTS)
%   éteint, quand on l'installe, les avertissements nommés : un
%   identifiant, un tableau de chaînes ou une cellule. Le démontage remet
%   chacun dans l'état où il était. F.Warnings en est la cellule.
%
%   Exemple :
%      f = matlab.unittest.fixtures.SuppressedWarningsFixture('essai:bruit');
%      applyAndRun(f, @() warning('essai:bruit', 'on ne me voit pas'))
%
%   Voir aussi WARNING, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = immutable)
        Warnings = {}
    end
    methods
        function fixture = SuppressedWarningsFixture(identifiants)
            fixture.Warnings = reshape(cellstr(identifiants), 1, []);
        end
        function setup(fixture)
            for k = 1:numel(fixture.Warnings)
                etat = warning('query', fixture.Warnings{k});
                addTeardown(fixture, @warning, etat);
                warning('off', fixture.Warnings{k});
            end
            fixture.SetupDescription = sprintf('Suppressed the warnings: %s.', ...
                                               strjoin(fixture.Warnings, ', '));
            fixture.TeardownDescription = 'Restored the warnings to their original state.';
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = isequal(sort(fixture.Warnings), sort(autre.Warnings));
        end
    end
end
