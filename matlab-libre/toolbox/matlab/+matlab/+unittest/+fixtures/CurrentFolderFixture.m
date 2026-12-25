classdef CurrentFolderFixture < matlab.unittest.fixtures.Fixture
%CURRENTFOLDERFIXTURE Change le dossier courant, le temps d'un test.
%   F = matlab.unittest.fixtures.CurrentFolderFixture(DOSSIER) fait de
%   DOSSIER, qui doit exister, le dossier courant quand on l'installe ; le
%   démontage revient à celui d'avant, F.StartingFolder. F.Folder est le
%   chemin complet de DOSSIER.
%
%   Exemple :
%      f = matlab.unittest.fixtures.CurrentFolderFixture(matlabroot);
%      applyAndRun(f, @() disp(strcmp(pwd, f.Folder)))    % 1
%
%   Voir aussi CD, MATLAB.UNITTEST.FIXTURES.WORKINGFOLDERFIXTURE, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = immutable)
        Folder = ''
    end
    properties (SetAccess = private)
        StartingFolder = ''
    end
    methods
        function fixture = CurrentFolderFixture(dossier)
            if ~(ischar(dossier) || (isstring(dossier) && isscalar(dossier))) || ...
                    ~isfolder(dossier)
                error('MatLibre:unittest:dossierAbsent', 'The folder ''%s'' does not exist.', ...
                      char(string(dossier)));
            end
            fixture.Folder = matlab.unittest.internal.absolu(dossier);
        end
        function setup(fixture)
            fixture.StartingFolder = pwd;
            cd(fixture.Folder);
            addTeardown(fixture, @cd, fixture.StartingFolder);
            fixture.SetupDescription = sprintf('Changed the current folder to "%s".', ...
                                               fixture.Folder);
            fixture.TeardownDescription = sprintf('Restored the current folder to "%s".', ...
                                                  fixture.StartingFolder);
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = strcmp(fixture.Folder, autre.Folder);
        end
    end
end
