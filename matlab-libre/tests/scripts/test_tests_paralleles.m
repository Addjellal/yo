%% test_tests_paralleles : runInParallel, et UseParallel de runtests (E71)
% L'en-tête, trois groupes par ouvrier et le tampon des greffons viennent des
% pages de runInParallel, de runtests et de « Run Tests in Parallel with
% Custom Plugin ». L'ordre où finissent les groupes n'est jamais attendu.
disp('--- tests en parallèle ---');
import matlab.unittest.TestRunner
import matlab.unittest.plugins.*
import matlab.automation.streams.ToFile
ici = fileparts(mfilename('fullpath'));
essais = fullfile(ici, 'unittest');
ajoutes = {fullfile(essais, 'parallele'), fullfile(essais, 'greffons')};
addpath(ajoutes{:});
depart = pwd;
bac = tempname;
mkdir(bac)
avertit = warning('off', 'essai:attention');
if ~isempty(gcp('nocreate')), delete(gcp), end
parpool(4);

%% ------------------- les mêmes résultats, dans le même ordre
dossiers = {fullfile(essais, 'parallele'), essais, fullfile(essais, 'greffons'), ...
            fullfile(essais, 'parametres'), fullfile(essais, 'enfonctions'), ...
            fullfile(essais, 'sections')};
for k = 1:numel(dossiers)
    options = {'IncludeSubfolders', k == 1};
    evalc('a = runtests(dossiers{k}, options{:});');
    texte = evalc('b = runtests(dossiers{k}, options{:}, UseParallel=true);');
    assert(~isempty(a) && isequal({a.Name}, {b.Name}), 'l''ordre de la suite');
    assert(isequal([a.Passed], [b.Passed]) && isequal([a.Failed], [b.Failed]) && ...
           isequal([a.Incomplete], [b.Incomplete]), 'les mêmes résultats : %s', dossiers{k});
    for t = 1:numel(a)
        ra = a(t).Details.DiagnosticRecord;
        rb = b(t).Details.DiagnosticRecord;
        assert(isequal({ra.Event}, {rb.Event}) && ...
               isequal({ra.EventLocation}, {rb.EventLocation}), 'les mêmes diagnostics');
    end
    if k == 1
        assert(all([b.Passed]), 'les tests ne se voient pas : %s', texte);
    end
    assert(strcmp(pwd, depart), 'le dossier courant revient');
end

%% ------------------- l'affichage
suite = testsuite(fullfile(essais, 'parallele'), IncludeSubfolders=true);
n = numel(suite);
texte = evalc('r = run(testrunner("textoutput"), suite);');
assert(~contains(texte, 'Split tests'), 'en série');
texte = evalc('r = runInParallel(testrunner("textoutput"), suite);');
lignes = strsplit(texte, newline);
entete = '^Split tests into \d+ groups and running them on 4 workers\.$';
assert(~isempty(regexp(lignes{1}, entete, 'once')), 'l''en-tête : %s', lignes{1});
nombre = sscanf(lignes{1}, 'Split tests into %d');
assert(nombre <= 12 && nombre > 4, 'trois groupes par ouvrier au plus');
filet = repmat('-', 1, 16);
for g = 1:nombre
    ou = find(strcmp(lignes, sprintf('Finished Group %d', g)));
    assert(isscalar(ou) && strcmp(lignes{ou - 1}, filet) && strcmp(lignes{ou + 1}, filet), ...
           'le groupe %d', g);
end
% Chaque bloc est entier : ce qu'il annonce, il le finit.
blocs = regexp(texte, 'Finished Group \d+', 'split');
for b = blocs(2:end)
    assert(numel(strfind(b{1}, 'Running ')) == numel(strfind(b{1}, 'Done ')) && ...
           contains(b{1}, 'Running '), 'un bloc entier');
end
texte = evalc('r = runInParallel(testrunner("textoutput"), suite(1:2));');
assert(startsWith(texte, 'Split tests into 2 groups'), 'un test par groupe au moins');
texte = evalc('r = runInParallel(testrunner("textoutput"), suite([]));');
assert(isempty(r) && ~contains(texte, 'Split'), 'une suite vide');
texte = evalc('runtests(''ExempleGreffonEssai'', UseParallel="on");');
assert(numel(strfind(texte, 'Failure Summary:')) == 1 && ...
       strfind(texte, 'Failure Summary:') > max(strfind(texte, 'Finished Group')), ...
       'un seul résumé, à la fin');

%% ------------------- UseParallel
for valeur = {true, "on", "auto", 'on'}
    texte = evalc('runtests(''ExempleGreffonEssai'', UseParallel=valeur{1});');
    assert(contains(texte, 'Split tests into'), 'en parallèle');
end
for valeur = {false, "off"}
    texte = evalc('runtests(''ExempleGreffonEssai'', UseParallel=valeur{1});');
    assert(~contains(texte, 'Split tests into'), 'en série');
end
texte = evalc(['runtests(''ExempleGreffonEssai/testThree'', UseParallel="on", ' ...
               'Debug=true);']);
assert(~contains(texte, 'Split tests into'), 'Debug l''emporte');
assertError(@() runtests('ExempleGreffonEssai', UseParallel="peut-etre"), ...
            'MatLibre:unittest:parallele');

%% ------------------- un greffon à soi
p = CompteTestsPlugin;
l = testrunner("minimal");
addPlugin(l, p)
texte = evalc('r = runInParallel(l, suite);');
assert(p.Total == n, 'le tampon : %d au lieu de %d', p.Total, n);
assert(isequal(sort(p.Groupes), 1:numel(p.Groupes)) && isequal(sort(p.Rangs), 1:n), ...
       'une fois par groupe, et chaque test une fois');
assert(isequal([p.Lus{:}], {suite(p.Rangs).Name}), 'TestResult du groupe');
assert(isequal(sort(p.Index), 1:n), 'Index est le rang dans la suite');
assert(startsWith(texte, sprintf('## Running a total of %d tests\nSplit tests', n)) && ...
       endsWith(strtrim(texte), '## Done running tests'), 'runSession chez l''appelant');
assert(contains(texte, sprintf('### Group 1 of %d', numel(p.Groupes))), 'Group et NumGroups');
p = CompteTestsPlugin;
l = testrunner("minimal");
addPlugin(l, p)
evalc('run(l, suite);');
assert(p.Total == n && isequal(p.Groupes, 1), 'en série, un seul groupe');
p.Muet = true;
evalc('runInParallel(l, suite(1:3));');
assert(p.Total == 0, 'DefaultData');
t = matlab.unittest.plugins.plugindata.CommunicationBuffer({p});
assertError(@() retrieveFrom(p, t), 'MatLibre:unittest:tamponVide');

%% ------------------- les greffons refusés
p.EnSerie = true;
assertError(@() runInParallel(l, suite), 'MatLibre:unittest:paralleleNonPris');
l = testrunner("minimal");
addPlugin(l, StopOnFailuresPlugin)
assertError(@() runInParallel(l, suite), 'MatLibre:unittest:paralleleNonPris');
l = testrunner("minimal");
addPlugin(l, EtapesEssaiPlugin('seul'))
assertError(@() runInParallel(l, suite), 'MatLibre:unittest:paralleleNonPris');

%% ------------------- les fichiers des greffons
exemple = testsuite('ExempleGreffonEssai');
lu = cell(1, 2);
for k = 1:2
    d = fullfile(bac, sprintf('%d', k));
    mkdir(d)
    l = testrunner("minimal");
    addPlugin(l, XMLPlugin.producingJUnitFormat(fullfile(d, 'j.xml')))
    addPlugin(l, TAPPlugin.producingVersion13(ToFile(fullfile(d, 't.tap'))))
    addPlugin(l, TestReportPlugin.producingHTML(fullfile(d, 'r.html')))
    addPlugin(l, LoggingPlugin.withVerbosity(4, ToFile(fullfile(d, 'l.txt')), ...
                                             HideTimestamp=true))
    if k == 1
        evalc('run(l, exemple);');
    else
        evalc('runInParallel(l, exemple);');
    end
    lu{k} = struct('tap', fileread(fullfile(d, 't.tap')), ...
                   'junit', regexprep(fileread(fullfile(d, 'j.xml')), 'time="[^"]*"', ''), ...
                   'html', fileread(fullfile(d, 'r.html')), ...
                   'journal', {sort(strsplit(fileread(fullfile(d, 'l.txt')), newline))});
end
assert(strcmp(lu{1}.tap, lu{2}.tap) && contains(lu{2}.tap, 'not ok 1 - '), ...
       'TAP, dans l''ordre de la suite');
assert(strcmp(lu{1}.junit, lu{2}.junit), 'JUnit');
assert(contains(lu{2}.html, 'Values must be equal.') && ...
       numel(strfind(lu{1}.html, 'ExempleGreffonEssai/test')) == ...
       numel(strfind(lu{2}.html, 'ExempleGreffonEssai/test')), 'HTML');
assert(isequal(lu{1}.journal, lu{2}.journal) && any(contains(lu{2}.journal, 'coucou')), ...
       'un flux dans un fichier');

%% ------------------- la couverture
source = fullfile(essais, 'couverture', 'source');
addpath(source)
mesures = cell(1, 2);
for k = 1:2
    format = matlab.unittest.plugins.codecoverage.CoverageResult;
    l = testrunner("minimal");
    addPlugin(l, CodeCoveragePlugin.forFile(fullfile(source, 'quadraticSolver.m'), ...
                                            Producing=format))
    solveur = testsuite(fullfile(essais, 'couverture', 'SolverTest.m'));
    if k == 1
        run(l, solveur);
    else
        evalc('runInParallel(l, solveur);');
    end
    [~, d] = coverageSummary(format.Result, "statement");
    mesures{k} = [d.statement.ExecutionCount];
end
assert(isequal(mesures{1}, mesures{2}) && isequal(mesures{1}, [3 1 2 2]), ...
       'les comptes des ouvriers s''ajoutent');
rmpath(source)

%% ------------------- fixations préfabriquées, assertion fatale
l = testrunner("minimal");
dossierEssai = matlab.unittest.fixtures.TemporaryFolderFixture;
l.PrebuiltFixtures = dossierEssai;
evalc('r = runInParallel(l, suite(1:4));');
assert(all([r.Passed]), 'PrebuiltFixtures');
fatales = fullfile(essais, 'fatales');
nom = fullfile(bac, 'fatale.xml');
l = testrunner("minimal");
addPlugin(l, XMLPlugin.producingJUnitFormat(nom))
fatale = testsuite(fullfile(fatales, 'FataleRangementEssai.m'));
arrive = false;
try
    evalc('runInParallel(l, fatale);');
catch err
    arrive = strcmp(err.identifier, 'MatLibre:unittest:fatale');
end
assert(arrive, 'une assertion fatale arrête tout');
assert(isfile(nom), 'et le rapport s''écrit');
assert(strcmp(pwd, depart), 'le dossier courant');

%% ------------------- ce que reçoit un ouvrier
c = CompteurPartage;
m = containers.Map('a', c);
s = struct('c', c, 'm', m, 'f', @() c.N);
f = matlibre_lancerIsole(pwd, @changer, 1, s);
s2 = fetchOutputs(f);
assert(c.N == 0 && ~isKey(m, 'neuf'), 'rien ne change chez l''appelant');
assert(s2.c.N == 1 && s2.c ~= c && isKey(s2.m, 'neuf') && s2.m('a') == s2.c && ...
       s2.f() == 1, 'un objet reste un seul objet');
% Un travail sans fin s'interrompt.
f = {matlibre_lancerIsole(pwd, @sansFin, 1)};
matlibre_arreterTravaux(f);
assertError(@() fetchOutputs(f{1}), 'MATLAB:parallel:UnknownFuture');

% Il s'arrête aussi après un EVAL, et du fond d'un travail lancé de là.
for auFond = [false true]
    temoin = fullfile(bac, sprintf('parti%d', auFond));
    f = {matlibre_lancerIsole(pwd, @evalPuisSansFin, 1, temoin, auFond)};
    assert(attendreFichier(temoin), 'le travail est parti');
    matlibre_arreterTravaux(f);
end
% Ce qui attend derrière des parfeval s'annule sans les attendre.
feu = fullfile(bac, 'feu');
occupes = cell(1, 16);
for k = 1:numel(occupes)
    occupes{k} = parfeval(@attendreFichier, 1, feu);
end
matlibre_arreterTravaux({matlibre_lancerIsole(pwd, @sansFin, 1)});
assert(~isfile(feu) && ~strcmp(occupes{end}.State, 'finished'), 'sans les attendre');
fclose(fopen(feu, 'w'));
assert(all(cellfun(@(f) fetchOutputs(f), occupes)), 'qui finissent ensuite');

%% ------------------- des tests en parallèle dans des tests en parallèle
evalc('r = runInParallel(testrunner("minimal"), testsuite(fullfile(essais, ''imbriques'')));');
assert(numel(r) == 4 && all([r.Passed]), 'une suite dans une suite');
assert(strcmp(pwd, depart), 'le dossier courant');

%% ------------------- le dossier de l'appelant
% Un greffon connu de ce seul dossier, qui y écrit sans en donner le nom.
chez = fullfile(bac, 'chez');
mkdir(chez)
ecrire(fullfile(chez, 'GreffonChezEssai.m'), {
    'classdef GreffonChezEssai < matlab.unittest.plugins.TestRunnerPlugin & ...'
    '        matlab.unittest.plugins.Parallelizable'
    '    properties'
    '        Lieux = {}'
    '    end'
    '    methods (Access = protected)'
    '        function runTestSuite(plugin, pluginData)'
    '            runTestSuite@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);'
    '            plugin.storeIn(pluginData.CommunicationBuffer, aideChezEssai);'
    '        end'
    '        function reportFinalizedSuite(plugin, pluginData)'
    '            plugin.Lieux{end + 1} = pwd;'
    '            n = plugin.retrieveFrom(pluginData.CommunicationBuffer);'
    '            f = fopen(''groupes.txt'', ''a'');'
    '            fprintf(f, ''%d\n'', n);'
    '            fclose(f);'
    '        end'
    '    end'
    'end'});
ecrire(fullfile(chez, 'aideChezEssai.m'), {'function n = aideChezEssai()', 'n = 7;', 'end'});
partout = [suite, testsuite('ExempleGreffonEssai'), testsuite(fullfile(essais, 'enfonctions'))];
cd(chez)
ici = pwd;
p = GreffonChezEssai;
l = testrunner("minimal");
addPlugin(l, p)
evalc('r = runInParallel(l, partout);');
apres = pwd;
cd(depart)
assert(numel(r) == numel(partout) && strcmp(apres, ici), 'les tests ont tourné');
assert(~isempty(p.Lieux) && all(strcmp(p.Lieux, ici)), 'chaque groupe finit chez l''appelant');
lignes = strsplit(strtrim(fileread(fullfile(chez, 'groupes.txt'))), newline);
assert(numel(lignes) == numel(p.Lieux) && all(strcmp(strtrim(lignes), '7')), ...
       'un nom de fichier relatif');

%% ------------------- une mesure dans une mesure
source = fullfile(essais, 'couverture', 'source');
addpath(source)
solveur = fullfile(source, 'quadraticSolver.m');
m = matlibre_couverture('debut', {solveur});
dedans = fetchOutputs(matlibre_lancerIsole(pwd, @mesurerDedans, 1, solveur));
dehors = matlibre_couverture('fin', m);
assert(dedans == 2 && dehors{1}.Functions(1, 5) == 4, ...
       'la mesure d''un ouvrier s''ajoute à celle qu''il a reçue : %d et %d', dedans, ...
       dehors{1}.Functions(1, 5));
rmpath(source)

warning(avertit)
delete(gcp)
rmpath(ajoutes{:});
rmdir(bac, 's')
disp('test_tests_paralleles : tout est bon');

function s = changer(s)
    s.c.N = s.c.N + 1;
    s.m('neuf') = 1;
end

function ecrire(fichier, lignes)
    f = fopen(fichier, 'w');
    fprintf(f, '%s\n', lignes{:});
    fclose(f);
end

function n = mesurerDedans(fichier)
% Quatre appels, dont deux sous la mesure d'ici.
    quadraticSolver(1, -3, 2);
    m = matlibre_couverture('debut', {fichier});
    quadraticSolver(1, -3, 2);
    quadraticSolver(1, -3, 2);
    lu = matlibre_couverture('fin', m);
    quadraticSolver(1, -3, 2);
    n = lu{1}.Functions(1, 5);
end

function vu = attendreFichier(nom)
% Une minute au plus : largement ce qu'il faut à qui l'écrit.
    for k = 1:6000
        vu = isfile(nom);
        if vu
            return;
        end
        pause(0.01)
    end
end

function n = evalPuisSansFin(temoin, auFond)
    if auFond
        n = fetchOutputs(matlibre_lancerIsole(pwd, @evalPuisSansFin, 1, temoin, false));
        return;
    end
    eval('n = 1;');
    evalc('n = 2;');
    fetchOutputs(parfeval(@() eval('3;'), 0));
    fclose(fopen(temoin, 'w'));
    n = sansFin;
end

function n = sansFin()
    n = 0;
    while true
        n = n + 1;
    end
end
