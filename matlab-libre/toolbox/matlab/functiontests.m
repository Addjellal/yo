function tests = functiontests(fonctions)
%FUNCTIONTESTS Tests écrits en fonctions.
%   TESTS = FUNCTIONTESTS(F) rend un tableau de matlab.unittest.Test, un
%   par poignée de la cellule F dont le nom commence ou finit par « test »,
%   sans égard à la casse. La fonction principale d'un fichier de tests
%   l'appelle avec ses fonctions locales :
%
%      function tests = racineTest
%      tests = functiontests(localfunctions);
%      end
%
%      function testRacine(testCase)
%      verifyEqual(testCase, sqrt(4), 2)
%      end
%
%   Chaque test reçoit un matlab.unittest.FunctionTestCase. Les fonctions
%   nommées setupOnce et teardownOnce passent une fois, avant et après les
%   tests du fichier ; setup et teardown, autour de chacun. TestData porte
%   ce qu'elles préparent. RUNTESTS('racineTest'), ou RUN(TESTS), les
%   lance.
%
%   Exemple :
%      t = functiontests({});
%      isempty(t)    % 1
%
%   Voir aussi LOCALFUNCTIONS, RUNTESTS, MATLAB.UNITTEST.FUNCTIONTESTCASE.
    if isa(fonctions, 'function_handle')
        fonctions = {fonctions};
    end
    if ~iscell(fonctions) || ...
            ~all(cellfun(@(f) isa(f, 'function_handle'), fonctions(:)))
        error('MatLibre:unittest:functiontests', ...
              'functiontests takes a cell array of function handles.');
    end
    tests = matlab.unittest.Test.empty(1, 0);
    encadrement = struct('Test', [], 'setupOnce', [], 'setup', [], 'teardown', [], ...
                         'teardownOnce', []);
    retenus = {};
    for k = 1:numel(fonctions)
        nom = func2str(fonctions{k});
        if any(strcmp(nom, {'setupOnce', 'setup', 'teardown', 'teardownOnce'}))
            encadrement.(nom) = fonctions{k};
        elseif strncmpi(nom, 'test', 4) || ...
                (numel(nom) >= 4 && strcmpi(nom(end - 3:end), 'test'))
            retenus{end + 1} = fonctions{k}; %#ok<AGROW>
        end
    end
    for k = 1:numel(retenus)
        lieu = matlibre_lieuPoignee(retenus{k});
        [dossier, base] = fileparts(lieu{1});
        nom = func2str(retenus{k});
        if isempty(base)
            base = nom;
        else
            % « pkg.fichier/fonction », et le parent du dossier « +pkg »
            % pour dossier de base, comme pour une classe.
            [dossier, prefixe] = matlab.unittest.internal.espaceDeNoms(dossier);
            base = [prefixe base];
        end
        encadrement.Test = retenus{k};
        tests(end + 1) = matlab.unittest.Test([base '/' nom], nom, '', dossier, {}, lieu{1}, ...
                                              struct('Fonctions', encadrement)); %#ok<AGROW>
    end
end
