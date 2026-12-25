classdef WorkingFolderFixture < matlab.unittest.fixtures.Fixture
%WORKINGFOLDERFIXTURE Dossier de travail temporaire, le temps d'un test.
%   F = matlab.unittest.fixtures.WorkingFolderFixture ajoute, quand on
%   l'installe, le dossier courant au chemin, crée un dossier temporaire,
%   F.Folder, et en fait le dossier courant ; le démontage remet le chemin
%   et le dossier courant d'avant, F.StartingFolder, et supprime l'autre.
%   WithSuffix= et PreservingOnFailure= sont celles de
%   TemporaryFolderFixture.
%
%   Exemple :
%      avant = pwd;
%      f = matlab.unittest.fixtures.WorkingFolderFixture;
%      applyAndRun(f, @() disp(strcmp(pwd, avant)))    % 0
%      strcmp(pwd, avant)    % 1
%
%   Voir aussi MATLAB.UNITTEST.FIXTURES.TEMPORARYFOLDERFIXTURE, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = private)
        Folder = ''
        StartingFolder = ''
    end
    properties (SetAccess = immutable)
        PreserveOnFailure = false
        Suffix = ''
    end
    methods
        function fixture = WorkingFolderFixture(varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'PreservingOnFailure', false, 'WithSuffix', ''});
            fixture.PreserveOnFailure = logical(o.PreservingOnFailure);
            fixture.Suffix = char(o.WithSuffix);
        end
        function setup(fixture)
            fixture.StartingFolder = pwd;
            applyFixture(fixture, matlab.unittest.fixtures.PathFixture(pwd));
            temporaire = applyFixture(fixture, ...
                matlab.unittest.fixtures.TemporaryFolderFixture( ...
                    'PreservingOnFailure', fixture.PreserveOnFailure, ...
                    'WithSuffix', fixture.Suffix));
            applyFixture(fixture, ...
                         matlab.unittest.fixtures.CurrentFolderFixture(temporaire.Folder));
            % Tel que l'écrit PWD : sous macOS, le dossier temporaire passe par
            % un lien (/var, qui est /private/var).
            fixture.Folder = pwd;
            fixture.SetupDescription = sprintf( ...
                'Changed the current folder to the temporary folder "%s".', fixture.Folder);
            fixture.TeardownDescription = sprintf( ...
                'Restored the current folder to "%s".', fixture.StartingFolder);
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = fixture.PreserveOnFailure == autre.PreserveOnFailure && ...
                  strcmp(fixture.Suffix, autre.Suffix);
        end
    end
end
