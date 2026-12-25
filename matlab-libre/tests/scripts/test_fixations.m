%% test_fixations : les fixations de matlab.unittest (E71)
% matlab.unittest.fixtures.Fixture et ses sous-classes, applyFixture,
% applyAndRun, l'attribut SharedTestFixtures, onFailure. Les textes
% attendus viennent des pages « Write Tests Using Shared Test Fixtures »,
% « Create Basic Custom Fixture », « Add Diagnostics on Failure » et de
% celles des classes.
disp('--- fixations ---');
ici = fileparts(mfilename('fullpath'));
addpath(fullfile(ici, 'unittest', 'fixations'));
global journalTests
cheminAvant = path;
dossierAvant = pwd;

%% ------------------- les fixations fournies, par applyAndRun
f = matlab.unittest.fixtures.EnvironmentVariableFixture('MATLIBRE_ESSAI_FIX', 'oui');
vu = evalc('applyAndRun(f, @() disp(getenv(''MATLIBRE_ESSAI_FIX'')))');
assert(strcmp(strtrim(vu), 'oui'), 'EnvironmentVariableFixture');
assert(~isenv('MATLIBRE_ESSAI_FIX'), 'la variable est rétablie');
f = matlab.unittest.fixtures.WorkingFolderFixture;
vu = strsplit(strtrim(evalc('applyAndRun(f, @() fprintf(''%s\n'', pwd, path))')), newline);
assert(~strcmp(vu{1}, dossierAvant) && ~isfolder(vu{1}), 'WorkingFolderFixture');
assert(any(strcmp(strsplit(vu{2}, pathsep), dossierAvant)), 'le départ est sur le chemin');
assert(strcmp(pwd, dossierAvant) && strcmp(path, cheminAvant), 'dossier et chemin rétablis');
autre = tempname;
mkdir(fullfile(autre, 'sous'))
f = matlab.unittest.fixtures.CurrentFolderFixture(autre);
vu = strtrim(evalc('applyAndRun(f, @() disp(pwd))'));
assert(endsWith(vu, regexprep(autre, '^.*[/\\]', '')), 'CurrentFolderFixture');
f = matlab.unittest.fixtures.PathFixture(autre, IncludingSubfolders=true, Position="end");
vu = strsplit(strtrim(evalc('applyAndRun(f, @() disp(path))')), pathsep);
assert(strcmp(vu{end}, fullfile(autre, 'sous')) && strcmp(vu{end - 1}, autre), 'PathFixture');
assert(strcmp(path, cheminAvant), 'le chemin est rétabli');
rmdir(autre, 's')
f = matlab.unittest.fixtures.SuppressedWarningsFixture('essai:bruit');
assert(isempty(evalc('applyAndRun(f, @() warning(''essai:bruit'', ''muet''))')), ...
       'SuppressedWarningsFixture');
assert(contains(evalc('warning(''essai:bruit'', ''entendu'')'), 'entendu'), ...
       'avertissement rétabli');

%% ------------------- une fixation à soi : ordre des rangements
% « addTeardown » : le dernier ajouté passe le premier.
journalTests = {};
applyAndRun(FixationEssai('x'), @() disp(''));
assert(isequal(journalTests, {'setup x', 'teardown x', 'second x', 'premier x'}), 'ordre');
journalTests = {};
f = FixationRateeEssai;
idErreur = '';
try
    applyAndRun(f, @() error('essai:pasIci', 'non'));
catch e
    idErreur = e.identifier;
end
assert(strcmp(idErreur, 'essai:fixation'), 'l''erreur de setup remonte');
% teardown ne range que ce qu'un setup complet a posé ; addTeardown, tout.
assert(isequal(journalTests, {'setup ratee', 'rangement ratee'}), 'setup interrompu');

%% ------------------- interactif
tc = matlab.unittest.TestCase.forInteractiveUse;
d = tc.createTemporaryFolder;
journalTests = {};
tc.applyFixture(FixationEssai('y'));
assert(isfolder(d) && isequal(journalTests, {'setup y'}), 'posées');
clear tc
assert(~isfolder(d) && numel(journalTests) == 4, 'rangées quand l''objet disparaît');
journalTests = {};
tc = matlab.unittest.TestCase.forInteractiveUse(?PartageUnEssai);
assert(isempty(journalTests) && isempty(tc.getSharedTestFixtures), ...
       'ApplySharedTestFixtures est faux par défaut');
tc = matlab.unittest.TestCase.forInteractiveUse(?PartageUnEssai, ApplySharedTestFixtures=true);
assert(isequal(journalTests, {'setup a', 'setup b'}) && ...
       numel(tc.getSharedTestFixtures('FixationEssai')) == 2, 'ApplySharedTestFixtures');
clear tc
assert(isequal(journalTests(3:end), {'teardown b', 'second b', 'premier b', 'teardown a', ...
                                     'second a', 'premier a'}), 'démontées dans l''ordre inverse');

%% ------------------- applyFixture dans une suite
journalTests = {};
texte = evalc('r = runtests(''ApplicationEssai'');');
assert(isequal([r.Passed], [true false true]) && isequal([r.Incomplete], [false true false]), ...
       'applyFixture');
assert(isequal(journalTests, {'setup classe', 'setup test', 'teardown test', 'second test', ...
                              'premier test', 'setup tard', 'teardown tard', 'second tard', ...
                              'premier tard', 'setup ratee', 'rangement ratee', ...
                              'teardown classe', 'second classe', 'premier classe'}), ...
       'rangements de la classe et des tests');
assert(contains(texte, 'Error using FixationRateeEssai/setup (line 8)'), 'où l''erreur est née');
journalTests = {};
texte = evalc('r = runtests(''PreserveEssai'');');
assert(isequal(cellfun(@isfolder, journalTests), [true false]), 'PreservingOnFailure');
assert(all(endsWith(journalTests, '_essai')), 'WithSuffix');
assert(contains(texte, ['Temporary folder preserved on failure: ' journalTests{1}]), ...
       'le dossier gardé est nommé');
rmdir(journalTests{1})

%% ------------------- fixations partagées entre classes
suite = testsuite({'PartageUnEssai', 'PartageDeuxEssai', 'PartageTroisEssai'});
assert(numel(suite(1).SharedTestFixtures) == 2 && ...
       isa(suite(1).SharedTestFixtures, 'matlab.unittest.fixtures.Fixture'), 'SharedTestFixtures');
journalTests = {};
texte = evalc('r = run(suite);');
assert(all([r.Passed]), 'fixations partagées');
% b, commune aux trois classes, ne se pose qu'une fois.
attendu = {'setup a', 'setup b', 'PartageUnEssai ab', 'teardown a', 'second a', 'premier a', ...
           'PartageDeuxEssai b', 'setup c', 'PartageTroisEssai bc', 'teardown c', 'second c', ...
           'premier c', 'teardown b', 'second b', 'premier b'};
assert(isequal(journalTests, attendu), 'une seule installation');
debut = {'Setting up FixationEssai', 'Done setting up FixationEssai: Pose a', '__________', '', ...
         'Setting up FixationEssai', 'Done setting up FixationEssai: Pose b', '__________', '', ...
         'Running PartageUnEssai', '.', 'Done PartageUnEssai', '__________', '', ...
         'Tearing down FixationEssai', 'Done tearing down FixationEssai: Ote a', '__________'};
lignes = strsplit(texte, newline, 'CollapseDelimiters', false);
assert(isequal(lignes(1:numel(debut)), debut), 'ce que dit le lanceur');
% needsReset : la fixation se refait en passant à la classe suivante.
journalTests = {'refaire'};
evalc('r = run(suite(1:2));');
assert(all([r.Passed]) && isequal(journalTests(2:end), ...
       {'setup a', 'setup b', 'PartageUnEssai ab', 'teardown b', 'second b', 'premier b', ...
        'teardown a', 'second a', 'premier a', 'setup b', 'PartageDeuxEssai b', 'teardown b', ...
        'second b', 'premier b'}), 'needsReset');
lanceur = testrunner('minimal');
journalTests = {};
evalc('r = run(lanceur, testsuite(''PartageRateEssai''));');
assert(all([r.Failed]) && all([r.Incomplete]), 'une fixation partagée qui échoue');
assert(isequal(journalTests, {'setup d', 'setup ratee', 'rangement ratee', 'teardown d', ...
                              'second d', 'premier d'}), 'aucun test ne tourne');
% Une classe qui en sort, et dont la fixation partagée s'efface, laisse la
% suivante chez elle.
r = run(lanceur, testsuite({'SortieEssai', 'SortieDeuxEssai', 'SortieSuiteEssai'}));
assert(all([r.Passed]), 'le dossier de la classe suivante');
% Un test qui garde sa fixation se détruit quand même après l'exécution.
journalTests = {};
r = run(lanceur, testsuite('GardeeEssai'));
assert(r.Passed && sum(strcmp(journalTests, 'delete')) == 2, 'les objets de test se détruisent');
% PrebuiltFixtures : le lanceur les tient pour déjà installées.
lanceur.PrebuiltFixtures = [FixationEssai('a'), FixationEssai('b')];
journalTests = {''};
r = run(lanceur, suite(1:2));
assert(isequal(journalTests(2:end), {'PartageUnEssai ab', 'PartageDeuxEssai b'}) && ...
       all([r.Passed]), 'PrebuiltFixtures');

%% ------------------- onFailure
journalTests = {};
texte = evalc('r = runtests(''EchecsAjoutesEssai'');');
assert(isequal([r.Failed], [false true true false false]), 'onFailure');
assert(isequal(journalTests, {'evalue', 'evalue'}), 'évalués à l''échec seulement');
bloc = {'    ----------------------', '    Additional Diagnostic:', ...
        '    ----------------------', '    le contexte', '    ------------------', ...
        '    Stack Information:'};
assert(contains(texte, strjoin(bloc, newline)), 'Additional Diagnostic');
entree = r(3).Details.DiagnosticRecord;
assert(strcmp(strtrim(entree.AdditionalDiagnosticResults.DiagnosticText), ...
              'texte de la fonction'), 'une poignée donne ce qu''elle affiche');

%% ------------------- la classe d'un paquet
% Un dossier relatif se lit depuis celui qui porte le paquet, dans le
% lanceur comme en interactif.
paquet = fullfile(ici, 'unittest', 'fixations', 'espace');
addpath(paquet);
r = run(lanceur, testsuite('partages.PartageRelatifEssai'));
assert(all([r.Passed]), 'lanceur, classe d''un paquet');
tc = matlab.unittest.TestCase.forInteractiveUse(?partages.PartageRelatifEssai, ...
                                                ApplySharedTestFixtures=true);
assert(contains(path, 'voisin'), 'forInteractiveUse, classe d''un paquet');
clear tc
assert(~contains(path, 'voisin'), 'et ses rangements');
rmpath(paquet);

rmpath(fullfile(ici, 'unittest', 'fixations'));
disp('fixations : toutes les verifications passent');
