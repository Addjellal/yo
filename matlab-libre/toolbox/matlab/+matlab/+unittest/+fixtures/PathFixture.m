classdef PathFixture < matlab.unittest.fixtures.Fixture
%PATHFIXTURE Ajoute des dossiers au chemin, le temps d'un test.
%   F = matlab.unittest.fixtures.PathFixture(DOSSIERS) ajoute au chemin,
%   quand on l'installe, DOSSIERS, un texte, un tableau de chaînes ou une
%   cellule, qui doivent exister ; le démontage remet le chemin d'avant.
%   IncludingSubfolders=true y ajoute leurs sous-dossiers, sauf ceux des
%   classes, des espaces de noms, private et resources ; Position="end" les
%   met à la fin plutôt qu'au début.
%
%   Exemple :
%      f = matlab.unittest.fixtures.PathFixture(tempdir);
%      applyAndRun(f, @() disp(contains(path, f.Folders)))    % 1
%
%   Voir aussi ADDPATH, PATH, MATLAB.UNITTEST.FIXTURES.FIXTURE.
    properties (SetAccess = immutable)
        Folders = strings(1, 0)
        IncludeSubfolders = false
        Position = 'begin'
    end
    methods
        function fixture = PathFixture(dossiers, varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'IncludingSubfolders', false, 'Position', 'begin'});
            dossiers = reshape(cellstr(dossiers), 1, []);
            for k = 1:numel(dossiers)
                if ~isfolder(dossiers{k})
                    error('MatLibre:unittest:dossierAbsent', ...
                          'The folder ''%s'' does not exist.', dossiers{k});
                end
                dossiers{k} = matlab.unittest.internal.absolu(dossiers{k});
            end
            fixture.Folders = string(dossiers);
            fixture.IncludeSubfolders = logical(o.IncludingSubfolders);
            fixture.Position = lower(char(o.Position));
            if ~any(strcmp(fixture.Position, {'begin', 'end'}))
                error('MatLibre:unittest:position', 'Position must be "begin" or "end".');
            end
        end
        function setup(fixture)
            dossiers = cellstr(fixture.Folders);
            if fixture.IncludeSubfolders
                for k = 1:numel(dossiers)
                    dossiers{k} = genpath(dossiers{k});
                end
                dossiers = strsplit(strjoin(dossiers, pathsep), pathsep);
                dossiers = dossiers(~cellfun(@isempty, dossiers));
            end
            avant = path;
            addpath(strjoin(dossiers, pathsep), ['-' fixture.Position]);
            addTeardown(fixture, @remettre, avant, path, dossiers);
            cites = cellfun(@(d) ['''' d ''''], cellstr(fixture.Folders), 'UniformOutput', false);
            fixture.SetupDescription = sprintf('Added %s to the path.', strjoin(cites, ', '));
            fixture.TeardownDescription = 'Restored the path to its original state.';
        end
    end
    methods (Access = protected)
        function oui = isCompatible(fixture, autre)
            oui = isequal(fixture.Folders, autre.Folders) && ...
                  fixture.IncludeSubfolders == autre.IncludeSubfolders && ...
                  strcmp(fixture.Position, autre.Position);
        end
    end
end

function remettre(avant, apres, dossiers)
% Le chemin d'avant ; s'il a changé depuis, on n'en ôte que ce que la
% fixation y a mis.
    if strcmp(path, apres)
        path(avant);
        return;
    end
    presents = strsplit(path, pathsep);
    anciens = strsplit(avant, pathsep);
    for k = 1:numel(dossiers)
        if any(strcmp(presents, dossiers{k})) && ~any(strcmp(anciens, dossiers{k}))
            rmpath(dossiers{k});
        end
    end
end
