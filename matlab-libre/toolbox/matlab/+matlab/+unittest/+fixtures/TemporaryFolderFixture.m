classdef TemporaryFolderFixture < matlab.unittest.fixtures.Fixture
%TEMPORARYFOLDERFIXTURE Dossier temporaire, le temps d'un test.
%   F = matlab.unittest.fixtures.TemporaryFolderFixture crée, quand on
%   l'installe, un dossier au nom unique, F.Folder, et le supprime avec son
%   contenu quand on la démonte. WithSuffix=TEXTE termine son nom par
%   TEXTE ; PreservingOnFailure=true le garde si un test qui s'en sert a
%   échoué, et l'écrit dans le diagnostic.
%
%   Exemple :
%      f = matlab.unittest.fixtures.TemporaryFolderFixture;
%      applyAndRun(f, @() disp(isfolder(f.Folder)))    % 1
%      isfolder(f.Folder)    % 0
%
%   Voir aussi MATLAB.UNITTEST.FIXTURES.WORKINGFOLDERFIXTURE, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = private)
        Folder = ''
    end
    properties (SetAccess = immutable)
        PreserveOnFailure = false
        Suffix = ''
    end
    methods
        function fixture = TemporaryFolderFixture(varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'PreservingOnFailure', false, 'WithSuffix', ''});
            fixture.PreserveOnFailure = logical(o.PreservingOnFailure);
            fixture.Suffix = char(o.WithSuffix);
        end
        function setup(fixture)
            dossier = [tempname fixture.Suffix];
            [fait, message] = mkdir(dossier);
            if ~fait
                error('MatLibre:unittest:dossierTemporaire', ...
                      'Unable to create the temporary folder "%s": %s', dossier, message);
            end
            fixture.Folder = dossier;
            fixture.SetupDescription = sprintf('Created the temporary folder "%s".', dossier);
            if fixture.PreserveOnFailure
                onFailure(fixture, sprintf('Temporary folder preserved on failure: %s', dossier));
            end
        end
        function teardown(fixture)
            dossier = fixture.Folder;
            if fixture.PreserveOnFailure && cadreAEchoue(fixture)
                fixture.TeardownDescription = sprintf('Preserved the temporary folder "%s".', ...
                                                      dossier);
                return;
            end
            if isfolder(dossier)
                oublierFonctions(dossier);
                [fait, message] = rmdir(dossier, 's');
                if ~fait
                    error('MatLibre:unittest:dossierTemporaire', ...
                          'Unable to delete the temporary folder "%s": %s', dossier, message);
                end
            end
            fixture.TeardownDescription = sprintf( ...
                'Deleted the temporary folder "%s" and all its contents.', dossier);
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = fixture.PreserveOnFailure == autre.PreserveOnFailure && ...
                  strcmp(fixture.Suffix, autre.Suffix);
        end
    end
end

function oublierFonctions(dossier)
% « clears from memory the definitions of functions and classes defined in
% the temporary folder ».
    fichiers = dir(fullfile(dossier, '*.m'));
    for k = 1:numel(fichiers)
        [~, nom] = fileparts(fichiers(k).name);
        if isvarname(nom)
            clear(nom);
        end
    end
end
