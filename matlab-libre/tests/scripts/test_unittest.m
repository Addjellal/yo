%% test_unittest : le cadre de tests matlab.unittest (E5)
% Les qualifications (verify, assert, assume, fatalAssert), leur
% diagnostic interactif, le lanceur de runtests (classes, mises en place,
% rangements, scripts), les suites et les résultats. Les textes attendus
% viennent des pages de MathWorks (verifyEqual, verifyTrue, verifySize,
% runtests, TestResult, analyze-failed-test-results...).
disp('--- unittest ---');
dossier = fullfile(fileparts(mfilename('fullpath')), 'unittest');
addpath(dossier);
global journalTests

%% ------------------- qualifications interactives
tc = matlab.unittest.TestCase.forInteractiveUse;
assert(isa(tc, 'matlab.unittest.TestCase'), 'forInteractiveUse');
assert(strcmp(strtrim(evalc('tc.verifyEqual(5, 5)')), 'Verification passed.'), 'passage');
lignes = sortieDe(tc, 'tc.verifyEqual([5 5], 5)');
attendu = {'Verification failed.', '    ---------------------', '    Framework Diagnostic:', ...
           '    ---------------------', '    verifyEqual failed.', ...
           '    --> Sizes do not match.', '        ', '        Actual size:', ...
           '             1     2', '        Expected size:', '             1     1', '    ', ...
           '    Actual Value:', '         5     5', '    Expected Value:', '         5', ...
           '    ------------------', '    Stack Information:', '    ------------------'};
assert(isequal(lignes(1:numel(attendu)), attendu), 'diagnostic de verifyEqual (tailles)');
lignes = sortieDe(tc, 'tc.verifyEqual(int8(5), int16(5), "Classes must match.")');
attendu = {'Verification failed.', '    ----------------', '    Test Diagnostic:', ...
           '    ----------------', '    Classes must match.', '    ---------------------', ...
           '    Framework Diagnostic:', '    ---------------------', '    verifyEqual failed.', ...
           '    --> Classes do not match.', '        ', '        Actual Class:', ...
           '            int8', '        Expected Class:', '            int16', '    ', ...
           '    Actual Value:', '      int8', '    ', '       5', '    Expected Value:', ...
           '      int16', '    ', '       5'};
assert(isequal(lignes(1:numel(attendu)), attendu), 'diagnostic de test, classes');
% Chaque qualification, qui passe puis qui échoue, et la raison donnée.
cas = {
    'tc.verifyTrue(true)', 'tc.verifyTrue(false)', '--> The value must evaluate to "true".'
    'tc.verifyTrue(true)', 'tc.verifyTrue(1)', ...
        '--> The value must be logical. It is of type "double".'
    'tc.verifyTrue(true)', 'tc.verifyTrue([true true])', ...
        '--> The value must be scalar. It has a size of [1  2].'
    'tc.verifyFalse(false)', 'tc.verifyFalse(true)', '--> The value must evaluate to "false".'
    'tc.verifyEqual({''a'', struct, 5}, {''a'', struct, 5})', 'tc.verifyEqual(1.5, 2)', ...
        '--> The numeric values are not equal using "isequaln".'
    'tc.verifyEqual(NaN, NaN)', 'tc.verifyEqual(''abc'', ''abd'')', ...
        '--> The values are not equal using "isequaln".'
    'tc.verifyEqual(1.5, 2, AbsTol=1)', 'tc.verifyEqual(1.5, 2, RelTol=0.1)', ...
        '--> The error was not within relative tolerance.'
    'tc.verifyEqual([1 100], [1.1 101.1], AbsTol=1, RelTol=0.02)', ...
        'tc.verifyEqual([1.1 101.1], [1 100], AbsTol=1)', ...
        '--> The error was not within absolute tolerance.'
    'tc.verifyNotEqual(int8(5), int16(5))', 'tc.verifyNotEqual(5, 5)', ...
        '--> The numeric values are equal using "isequaln".'
    'tc.verifyReturnsTrue(@true)', 'tc.verifyReturnsTrue(@false)', ...
        '--> The function handle did not evaluate to "true".'
    'tc.verifyError(@() error(''a:b'', ''x''), ''a:b'')', ...
        'tc.verifyError(@() error(''a:b'', ''x''), ''c:d'')', ...
        '--> The function threw the wrong exception.'
    'tc.verifyError(@() error(''a:b'', ''x''), ?MException)', 'tc.verifyError(@() 1, ''a:b'')', ...
        '--> The function did not throw any exception.'
    'tc.verifyWarning(@() warning(''w:i'', ''x''), ''w:i'')', ...
        'tc.verifyWarning(@() warning(''w:i'', ''x''), ''w:j'')', ...
        '--> The function handle did not issue the expected warning(s).'
    'tc.verifyWarning(@() warning(''w:i'', ''x''), ''w:i'')', ...
        'tc.verifyWarning(@() 1, ''w:i'')', ...
        '--> The function handle did not issue any warnings.'
    'tc.verifyWarningFree(@() 1)', 'tc.verifyWarningFree(@() warning(''w:i'', ''x''))', ...
        '--> The function issued warnings.'
    'tc.verifyGreaterThan(3, 2)', 'tc.verifyGreaterThan(5, 9)', ...
        '--> The value must be greater than the minimum value.'
    'tc.verifyGreaterThan([5 6 7], 2)', 'tc.verifyGreaterThan([1 2 3; 4 5 6], 4)', ...
        '--> Each element must be greater than the minimum value.'
    'tc.verifyGreaterThanOrEqual(3, 3)', 'tc.verifyGreaterThanOrEqual(5, 9)', ...
        '--> The value must be greater than or equal to the minimum value.'
    'tc.verifyLessThan(2, 3)', 'tc.verifyLessThan(eye(2), eye(2))', ...
        ['--> Each element must be less than each corresponding element of the maximum ' ...
         'value array.']
    'tc.verifyLessThanOrEqual(3, 3)', 'tc.verifyLessThanOrEqual(9, 5)', ...
        '--> The value must be less than or equal to the maximum value.'
    'tc.verifyEmpty('''')', 'tc.verifyEmpty([2 3])', '--> The value must be empty.'
    'tc.verifyNotEmpty({[], []})', 'tc.verifyNotEmpty(ones(2, 5, 0, 3))', ...
        '--> The value has a size of [2  5  0  3].'
    'tc.verifySize([1 3 5], [1 3])', 'tc.verifySize(eye(2), [4 1])', ...
        '--> The value had an incorrect size.'
    'tc.verifyLength(ones(2, 5, 3), 5)', 'tc.verifyLength(eye(2), 4)', ...
        '--> The array has an incorrect length.'
    'tc.verifyNumElements(eye(7), 49)', 'tc.verifyNumElements([1 2 3; 4 5 6], 5)', ...
        '--> The value did not have the correct number of elements.'
    'tc.verifyClass(5, ?double)', 'tc.verifyClass(0, ''logical'')', ...
        '--> The value''s class is incorrect.'
    'tc.verifyInstanceOf(tc, ''handle'')', 'tc.verifyInstanceOf(1, ''logical'')', ...
        '--> The value must be an instance of the expected type.'
    'tc.verifySubstring("This is a long message.", "long")', ...
        'tc.verifySubstring("This is a long message.", "Long")', ...
        '--> The value does not contain the substring.'
    'tc.verifyMatches("Some Text", "^Som")', 'tc.verifyMatches("Some Text", "^som")', ...
        '--> The value does not match the regular expression.'
    'tc.verifyMatches('''', ''^$'')', 'tc.verifyMatches(''a'', ''^$'')', ...
        '--> The value does not match the regular expression.'
    };
for k = 1:size(cas, 1)
    assert(strcmp(strtrim(evalc(cas{k, 1})), 'Verification passed.'), ...
           sprintf('qualification qui passe : %s', cas{k, 1}));
    lignes = sortieDe(tc, cas{k, 2});
    assert(strcmp(lignes{1}, 'Verification failed.') && any(strcmp(lignes, ['    ' cas{k, 3}])), ...
           sprintf('qualification qui echoue : %s', cas{k, 2}));
end
% Une tolérance d'une autre classe que la valeur est ignorée.
lignes = sortieDe(tc, 'tc.verifyEqual(single(106), single(105), AbsTol=3)');
assert(any(strcmp(lignes, ['    --> The tolerance was ignored. The tolerance as specified ' ...
                           'does not support comparisons of single values.'])), ...
       'tolerance d''un autre type');
assert(strcmp(strtrim(evalc('tc.verifyEqual(single(106), single(105), AbsTol=single(3))')), ...
              'Verification passed.'), 'tolerance du meme type');
% Une tolerance entiere s'applique dans la classe des valeurs : deux int64
% au-dela de 2^53 ne se confondent pas.
lignes = sortieDe(tc, ['tc.verifyEqual(int64(1700000000000000000), ' ...
                       'int64(1700000000000000000) + 100, AbsTol=int64(10))']);
assert(any(strcmp(lignes, '    --> The error was not within absolute tolerance.')), ...
       'ecart int64 de 100 hors d''une tolerance de 10');
assert(strcmp(strtrim(evalc(['tc.verifyEqual(int64(1700000000000000000), ' ...
                             'int64(1700000000000000000) + 5, AbsTol=int64(10))'])), ...
              'Verification passed.'), 'ecart int64 de 5 dans une tolerance de 10');
lignes = sortieDe(tc, ['tc.verifyEqual(intmin(''int64''), intmax(''int64''), ' ...
                       'AbsTol=intmax(''int64''))']);
assert(any(strcmp(lignes, '    --> The error was not within absolute tolerance.')), ...
       'ecart int64 au-dela de intmax');
assert(strcmp(strtrim(evalc(['tc.verifyEqual(intmax(''uint64''), ' ...
                             'intmax(''uint64'') - uint64(615), AbsTol=uint64(615))'])), ...
              'Verification passed.'), 'ecart uint64 egal a la tolerance');
% L'ecart du tableau d'echec ne sature pas dans la classe : -7 et -0.7
% pour uint8(3) face a uint8(10), -200 pour int8(-100) face a int8(100).
lignes = sortieDe(tc, 'tc.verifyEqual(uint8(3), uint8(10))');
assert(any(~cellfun(@isempty, regexp(lignes, '^\s+3\s+10\s+-7\s+-0\.7$'))), ...
       'tableau d''echec : ecart uint8 sans saturation');
lignes = sortieDe(tc, 'tc.verifyEqual(int8(-100), int8(100))');
assert(any(~cellfun(@isempty, regexp(lignes, '^\s+-100\s+100\s+-200\s+-2$'))), ...
       'tableau d''echec : ecart int8 sans saturation');
% RelTol entiere : abs(intmin) et le produit RelTol.*abs(expected) ne
% saturent pas (|0 - (-128)| = 128 <= 1*128).
assert(strcmp(strtrim(evalc('tc.verifyEqual(int8(0), int8(-128), RelTol=int8(1))')), ...
              'Verification passed.'), 'RelTol int8 face a intmin');
assert(strcmp(strtrim(evalc('tc.verifyEqual(int64(-5), int64(5), RelTol=int64(2))')), ...
              'Verification passed.'), 'RelTol int64 a la limite');
lignes = sortieDe(tc, 'tc.verifyEqual(int64(-5), int64(5), RelTol=int64(1))');
assert(any(strcmp(lignes, '    --> The error was not within relative tolerance.')), ...
       'RelTol int64 depassee');
% Le diagnostic d'une fonction ne s'évalue qu'en cas d'échec, et c'est ce
% qu'elle écrit.
assert(strcmp(strtrim(evalc('tc.verifyTrue(true, @() error(''a:b'', ''jamais''))')), ...
              'Verification passed.'), 'diagnostic paresseux');
lignes = sortieDe(tc, 'tc.verifyTrue(false, @() disp(''ecrit par le rappel''))');
assert(any(strcmp(lignes, '    ecrit par le rappel')), 'diagnostic d''une fonction');
lignes = sortieDe(tc, 'tc.verifyFail()');
assert(strcmp(lignes{1}, 'Verification failed.') && ~any(strcmp(lignes, ...
       '    Framework Diagnostic:')), 'verifyFail : pas de diagnostic du cadre');
% Les sorties de verifyError : celles de la fonction quand elle ne lève rien.
evalc('valeur = tc.verifyError(@() 7, ''a:b'');');
assert(valeur == 7, 'sortie de verifyError');
% « If the function throws an exception, all outputs are <missing> ».
evalc('sortie = tc.verifyError(@() error(''a:b'', ''non''), ''a:b'');');
assert(ismissing(sortie), 'la sortie d''un appel qui echoue est manquante');
% La pile nomme le fichier et la ligne de l'appel.
lignes = sortieDe(tc, 'tc.verifyTrue(false)');
assert(any(strncmp(lignes, '    In ', 7)), 'Stack Information');
% assert, assume et fatalAssert arrêtent ; verify non.
genres = {'assertTrue', 'Assertion', 'MatLibre:unittest:assertion'
          'assumeTrue', 'Assumption', 'MatLibre:unittest:hypothese'
          'fatalAssertTrue', 'Fatal assertion', 'MatLibre:unittest:fatale'};
for k = 1:size(genres, 1)
    assert(strcmp(strtrim(evalc(['tc.' genres{k, 1} '(true)'])), [genres{k, 2} ' passed.']), ...
           genres{k, 1});
    identifiant = '';
    try
        evalc(['tc.' genres{k, 1} '(false)']);
    catch err
        identifiant = err.identifier;
    end
    assert(strcmp(identifiant, genres{k, 3}), sprintf('%s arrete', genres{k, 1}));
end
disp('qualifications : ok');

%% ------------------- runtests sur un dossier
journalTests = {};
sortie = evalc('r = runtests(dossier);');
lignes = strsplit(sortie, newline, 'CollapseDelimiters', false);
assert(isa(r, 'matlab.unittest.TestResult') && numel(r) == 8, 'un resultat par test');
noms = arrayfun(@(x) x.Name, r, 'UniformOutput', false);
assert(isequal(noms, {'EchecsEssai/passe', 'EchecsEssai/verification', ...
                      'EchecsEssai/assertion', 'EchecsEssai/hypothese', 'EchecsEssai/erreur', ...
                      'MiseEnPlaceEssai/premier', 'MiseEnPlaceEssai/second', ...
                      'testScriptEssai'}), 'noms et ordre des tests');
etats = [[r.Passed]; [r.Failed]; [r.Incomplete]];
assert(isequal(etats, logical([1 0 0 0 0 1 1 1; 0 1 1 0 1 0 0 0; 0 0 1 1 1 0 0 0])), ...
       'Passed, Failed, Incomplete');
% Une vérification qui échoue laisse le test continuer, une assertion non.
assert(any(strcmp(journalTests, 'apres la verification')) && ...
       ~any(strcmp(journalTests, 'apres l''assertion')), 'verify continue, assert arrete');
% Mises en place et rangements : la superclasse d'abord ; addTeardown à
% l'envers ; chaque test a sa copie de l'objet ; TestClassSetup une fois.
ordre = journalTests(~strcmp(journalTests, 'apres la verification'));
assert(isequal(ordre, {'classe', 'parent', 'mise en place', 'premier', 'teardown', ...
                       'rangement 2', 'rangement 1', 'parent', 'mise en place', 'second', ...
                       'teardown', 'rangement 2', 'rangement 1', 'fin de classe'}), ...
       'ordre des mises en place et rangements');
separateur = repmat('=', 1, 80);
for attendu = {'Running EchecsEssai', 'Done EchecsEssai', '__________', separateur, ...
               'Verification failed in EchecsEssai/verification.', ...
               'Assertion failed in EchecsEssai/assertion.', ...
               'Error occurred in EchecsEssai/erreur and it did not run to completion.', ...
               '    ''essai:panne''', 'Running MiseEnPlaceEssai', 'Running testScriptEssai', ...
               'Failure Summary:', ...
               '     EchecsEssai/verification    X                 Failed by verification.', ...
               '     EchecsEssai/erreur          X         X       Errored.'}
    assert(any(strcmp(lignes, attendu{1})), sprintf('sortie du lanceur : %s', attendu{1}));
end
assert(any(strcmp(lignes, sprintf('    In %s (EchecsEssai.verification) at 14', ...
                                  fullfile(dossier, 'EchecsEssai.m')))), 'pile dans le lanceur');
assert(any(strcmp(lignes, '    Error using EchecsEssai/erreur (line 28)')), ...
       'rapport d''erreur d''une methode');
% L'affichage d'un tableau de résultats et d'un résultat.
affichage = strsplit(evalc('disp(r)'), newline, 'CollapseDelimiters', false);
assert(strcmp(affichage{1}, '  1×8 TestResult array with properties:') && ...
       any(strcmp(affichage, 'Totals:')) && ...
       any(strcmp(affichage, '   4 Passed, 3 Failed, 3 Incomplete.')), 'affichage du tableau');
affichage = strsplit(evalc('disp(r(1))'), newline, 'CollapseDelimiters', false);
assert(strcmp(affichage{1}, '  TestResult with properties:') && ...
       any(strcmp(affichage, '          Name: ''EchecsEssai/passe''')) && ...
       any(strcmp(affichage, '   1 Passed, 0 Failed, 0 Incomplete.')), 'affichage d''un resultat');
t = table(r);
assert(isequal(size(t), [8 6]) && isequal(t.Properties.VariableNames, ...
       {'Name', 'Passed', 'Failed', 'Incomplete', 'Duration', 'Details'}), 'table(resultats)');
leve = '';
try
    assertSuccess(r);
catch err
    leve = err.message;
end
assert(strcmp(leve, 'At least one test failed in the test session.'), 'assertSuccess');
disp('runtests : ok');

%% ------------------- suites et TestCase.run
assert(numel(matlab.unittest.TestSuite.fromClass(?MiseEnPlaceEssai)) == 2, 'fromClass');
assert(numel(matlab.unittest.TestSuite.fromFile(fullfile(dossier, 'EchecsEssai.m'))) == 5, ...
       'fromFile');
assert(numel(matlab.unittest.TestSuite.fromFolder(dossier)) == 8, 'fromFolder');
s = matlab.unittest.TestSuite.fromName('EchecsEssai/erreur');
assert(numel(s) == 1 && strcmp(s.ProcedureName, 'erreur') && strcmp(s.TestClass, 'EchecsEssai'), ...
       'fromName');
s = testsuite('MiseEnPlaceEssai', Tag = 'Rapide');
assert(numel(s) == 1 && isequal(s.Tags, {'Classe', 'Rapide'}), 'filtre Tag et TestTags');
s = testsuite(dossier, Name = 'Echecs*', ProcedureName = 'a????????');
assert(numel(s) == 1 && strcmp(s.Name, 'EchecsEssai/assertion'), 'jokers * et ?');
s = selectIf(matlab.unittest.TestSuite.fromClass(?EchecsEssai), 'ProcedureName', 'passe');
assert(numel(s) == 1, 'selectIf');
assert(isempty(testsuite('AbstraiteEssai')), 'une classe de test abstraite ne se lance pas');
evalc('r2 = run(MiseEnPlaceEssai(), ''second'');');
assert(isscalar(r2) && r2.Passed && strcmp(r2.Name, 'MiseEnPlaceEssai/second'), ...
       'run(testCase, methode)');
evalc('r3 = run(s);');
assert(r3.Passed, 'run(suite)');
refus = {@() runtests(fullfile(dossier, 'aideEssai.m')), 'MatLibre:unittest:pasUnFichierDeTests'
         @() testsuite(dossier, OutputDetail = 3), 'MatLibre:unittest:optionNonPrise'
         @() testsuite('EchecsEssai/inconnu'), 'MatLibre:unittest:testInconnu'};
for k = 1:size(refus, 1)
    identifiant = '';
    try
        refus{k, 1}();
    catch err
        identifiant = err.identifier;
    end
    assert(strcmp(identifiant, refus{k, 2}), sprintf('refus %d', k));
end
% Une assertion fatale abandonne toute la session.
dossierFatal = tempname;
mkdir(dossierFatal);
fid = fopen(fullfile(dossierFatal, 'FataleEssai.m'), 'w');
fprintf(fid, ['classdef FataleEssai < matlab.unittest.TestCase\n methods (Test)\n' ...
              '  function t(tc)\n   tc.addTeardown(@() evalin(''base'', ' ...
              '''journalTests{end + 1} = ''''range'''';''));\n' ...
              '   tc.verifyTrue(false);\n   tc.fatalAssertTrue(false);\n  end\n end\nend\n']);
fclose(fid);
identifiant = '';
journalTests = {};
sortie = '';
try
    sortie = evalc('runtests(fullfile(dossierFatal, ''FataleEssai.m''));');
catch err
    identifiant = err.identifier;
end
assert(strcmp(identifiant, 'MatLibre:unittest:fatale'), 'fatalAssert abandonne la session');
assert(isequal(journalTests, {'range'}), 'fatalAssert : les rangements passent');
assert(~any(strcmp(strsplit(path, pathsep), dossierFatal)), ...
       'runtests retablit le chemin');
rmdir(dossierFatal, 's');
% Un fichier d'un dossier d'espace de noms : son test porte le nom
% qualifie (« The test name includes the namespace name, filename ... »),
% et le dossier de base est le parent du premier dossier « + ».
espace = fullfile(fileparts(mfilename('fullpath')), 'unittest', 'espace');
fichierEspace = fullfile(espace, '+essaitests', 'EspaceEssai.m');
s = matlab.unittest.TestSuite.fromFile(fichierEspace);
assert(isequal({s.Name}, {'essaitests.EspaceEssai/premier'}), 'fromFile : nom qualifie');
assert(strcmp(s(1).BaseFolder, espace), 'fromFile : dossier de base');
evalc('re = runtests(fichierEspace);');
assert(numel(re) == 1 && re.Passed, 'runtests d''un fichier d''espace de noms');
evalc('re = runtests(fullfile(espace, ''+essaitests''));');
assert(numel(re) == 1 && re.Passed && strcmp(re.Name, 'essaitests.EspaceEssai/premier'), ...
       'runtests d''un dossier d''espace de noms');
% Avec un separateur final (la completion du terminal l'ecrit) ou un
% composant « . », le dossier reste un dossier d'espace de noms.
for variante = {[fullfile(espace, '+essaitests') filesep], ...
                fullfile(espace, '+essaitests', '.')}
    evalc('re = runtests(variante{1});');
    assert(numel(re) == 1 && re.Passed && strcmp(re.Name, 'essaitests.EspaceEssai/premier'), ...
           ['runtests de ' variante{1}]);
end
assert(~any(strcmp(strsplit(path, pathsep), espace)), 'runtests retablit le chemin');
% Un fichier de tests ecrits en fonctions, que MatLibre ne sait pas lancer,
% est un fichier invalide : un avertissement par fichier et les autres
% tests tournent (InvalidFileFoundAction "warn", le defaut), ou une erreur
% ("error").
% Un fichier de tests en fonctions dont la fonction principale echoue.
invalides = fullfile(dossier, 'invalides');
lastwarn('');
evalc('re = runtests(invalides);');
[~, idAvertissement] = lastwarn;
assert(strcmp(idAvertissement, 'MatLibre:unittest:fichierInvalide'), ...
       'un fichier de tests en fonctions qui echoue est signale');
assert(numel(re) == 1 && re.Passed && strcmp(re.Name, 'testVoisinEssai'), ...
       'les autres tests du dossier tournent');
identifiant = '';
try
    evalc('runtests(invalides, ''InvalidFileFoundAction'', ''error'');');
catch err
    identifiant = err.identifier;
end
assert(strcmp(identifiant, 'MatLibre:unittest:fichierInvalide'), ...
       'InvalidFileFoundAction="error" refuse le fichier');
verifierTestsEnFonctions(fullfile(dossier, 'enfonctions'));
verifierSections(fullfile(dossier, 'sections'));
verifierParametres(fullfile(dossier, 'parametres'));
verifierContraintes(tc);
verifierCasRares(tc);
fatales = fullfile(fileparts(mfilename('fullpath')), 'unittest', 'fatales');
cas = {'FataleMiseEnPlaceEssai', ...
          {'mise en place', 'rangement de classe', 'demontage de classe'}, ...
          'diagnostic de la mise en place'
       'FataleRangementEssai', ...
          {'test', 'second rangement', 'rangement', 'demontage', ...
           'rangement de classe', 'demontage de classe'}, ...
          'diagnostic du rangement'
       'FataleRangementClasseEssai', ...
          {'test', 'rangement de classe', 'demontage de classe'}, ...
          'diagnostic du rangement de classe'};
for k = 1:size(cas, 1)
    identifiant = '';
    journalTests = {};
    sortie = evalc(['try, runtests(fullfile(fatales, [cas{k, 1} ''.m''])); ' ...
                    'catch err, identifiant = err.identifier; end']);
    assert(strcmp(identifiant, 'MatLibre:unittest:fatale'), [cas{k, 1} ' : session abandonnee']);
    assert(isequal(journalTests, cas{k, 2}), [cas{k, 1} ' : rangements, une fois chacun']);
    assert(numel(strfind(sortie, cas{k, 3})) == 1, [cas{k, 1} ' : diagnostic ecrit une fois']);
end
% Un dossier vide ; un échec dans le rangement de classe ; une méthode
% héritée dans la pile ; une méthode « qualifier » d'une classe de test ;
% un script qui tourne sous son nom, dans son dossier.
dossierVide = tempname;
mkdir(dossierVide);
assert(isempty(runtests(dossierVide)), 'dossier sans test');
rmdir(dossierVide);
autres = fullfile(dossier, 'autres');
sortie = evalc('ra = runtests(autres);');
lignes = strsplit(sortie, newline, 'CollapseDelimiters', false);
nomsAutres = arrayfun(@(x) x.Name, ra, 'UniformOutput', false);
assert(isequal(nomsAutres, {'HeriteeEssai/negatif', 'RangementClasseEssai/unique', ...
                            'testCheminEssai'}), 'tests du dossier autres');
assert(ra(1).Failed && ra(2).Failed && ~ra(2).Incomplete && ra(3).Passed, ...
       'rangement de classe en echec, script');
assert(any(strcmp(lignes, sprintf('    In %s (BaseAideEssai.verifierPositif) at 10', ...
                                  fullfile(autres, 'BaseAideEssai.m')))), ...
       'pile d''une methode heritee');
ligneResume = ['     RangementClasseEssai/unique    X                 ' ...
               'Failed by verification.'];
assert(any(strcmp(lignes, ligneResume)), 'resume du rangement de classe');
disp('suites : ok');

%% ------------------- ?Classe, texte d'une valeur, dbstack
assert(strcmp(metaclasseMasquee(), 'double'), '?Classe ne passe pas par une variable');
assert(strcmp(matlibre_texteValeur({}), '  0×0 empty cell array'), 'texte de {}');
texte = strsplit(matlibre_texteValeur(ones(1, 1, 2)), newline);
assert(strcmp(texte{1}, '(:,:,1) ='), 'texte d''un tableau a trois dimensions');
assert(ligneCourante() > 0, 'dbstack rend la ligne de chaque cadre');
clear global journalTests
rmpath(dossier);
disp('unittest : toutes les verifications passent');

function verifierTestsEnFonctions(d)
% functiontests et localfunctions (pages « functiontests », « Write Test
% Using Setup and Teardown Functions »).
    global journalTests
    journalTests = {};
    sortie = evalc('re = runtests(d);');
    assert(isequal({re.Name}, {'enFonctionsTest/testZebre', 'enFonctionsTest/additionTest'}) && ...
           all([re.Passed]), 'tests en fonctions : noms, ordre, reussite');
    assert(isequal(journalTests, {'setupOnce', 'setup', 'testZebre', 'teardown', 'setup', ...
                                  'additionTest', 'teardown', 'teardownOnce'}), ...
           'setupOnce, setup, teardown, teardownOnce');
    assert(contains(sortie, sprintf('Running enFonctionsTest\n..\nDone enFonctionsTest\n')), ...
           'sortie des tests en fonctions');
    addpath(d);
    nettoyage = onCleanup(@() rmpath(d)); %#ok<NASGU>
    s = enFonctionsTest;
    assert(isa(s, 'matlab.unittest.Test') && isequal(size(s), [1 2]) && ...
           strcmp(s(2).ProcedureName, 'additionTest') && isempty(s(1).TestClass), ...
           'functiontests rend un tableau de Test');
    evalc('re = runtests(''enFonctionsTest/additionTest'');');
    assert(isscalar(re) && re.Passed, 'un test nomme d''un fichier de fonctions');
    f = localfunctions;
    assert(iscell(f) && size(f, 2) == 1 && isa(f{1}, 'function_handle') && ...
           strcmp(func2str(f{1}), 'verifierTestsEnFonctions'), 'localfunctions');
end

function verifierSections(d)
% Un test par section « %% » (page « Write Script-Based Unit Tests »).
    sortie = evalc('re = runtests(d);');
    attendus = {'Test1_SumOfAngles', 'Test2_LesVariablesPartageesSontRemises', ...
                'Test3_30_60_90Triangle', 'Section4'};
    assert(isequal({re.Name}, strcat({'sectionsEssaiTest/'}, attendus)), 'noms des sections');
    assert(isequal([re.Failed], [false false true false]) && ...
           isequal([re.Incomplete], [false false true false]), 'une section en echec');
    lignes = strsplit(sortie, newline, 'CollapseDelimiters', false);
    assert(any(strcmp(lignes, ['Error occurred in sectionsEssaiTest/Test3_30_60_90Triangle ' ...
                               'and it did not run to completion.'])) && ...
           any(strcmp(lignes, '    Error using sectionsEssaiTest (line 22)')), ...
           'la ligne est celle du fichier');
end

function verifierParametres(d)
% TestParameter, MethodSetupParameter, ClassSetupParameter (pages « Use
% Parameters in Class-Based Tests », « Create Advanced Parameterized
% Test »).
    global journalTests
    addpath(d);
    nettoyage = onCleanup(@() rmpath(d)); %#ok<NASGU>
    s = testsuite('AleaEssai');
    noms = {s.Name};
    assert(numel(s) == 12 && strcmp(noms{1}, 'AleaEssai[generateur=g1]/[graine=0]simple') && ...
           strcmp(noms{12}, 'AleaEssai[generateur=g2]/[graine=123]etat(dim=grand)'), ...
           'noms avec les trois genres de parametres');
    journalTests = {};
    sortie = evalc('re = run(s);');
    assert(all([re.Passed]) && isequal(journalTests, {'classe g1', 'classe g2'}), ...
           'TestClassSetup passe une fois par valeur');
    assert(contains(sortie, sprintf('Running AleaEssai\n.......... ..\nDone AleaEssai\n')), ...
           'une seule ligne Running, points par dix');
    p = s(4).Parameterization;
    assert(isequal({p.Property}, {'generateur', 'graine', 'dim'}) && ...
           isequal({p.Value}, {'g1', 0, 3}) && isequal({p.Name}, {'g1', '0', 'grand'}), ...
           'Parameterization');
    s = testsuite('TapisEssai');
    noms = {s.Name};
    noms = noms(strcmp({s.ProcedureName}, 'noms'));
    assert(isequal(noms, strcat({'TapisEssai/noms(divers='}, ...
           {'0', 'int16_1', '1x4_single', '3x3_double', '@false', 'function_handle', 'true', ...
            'a', 'a_1'}, {')'})), 'noms tires d''une cellule');
    noms = {s(strcmp({s.ProcedureName}, 'classe')).Name};
    assert(numel(noms) == 6 && strcmp(noms{2}, 'TapisEssai/classe(type=single,niveau=moyen)'), ...
           'toutes les combinaisons, la derniere entree la plus rapide');
    assert(~any(strcmp({s.ProcedureName}, 'vide')), 'un parametre sans valeur : aucun test');
    noms = {s(strcmp({s.ProcedureName}, 'carre')).Name};
    assert(isequal(noms, {'TapisEssai/carre(niveau=bas,cote=petit)', ...
                          'TapisEssai/carre(niveau=moyen,cote=grand)'}), 'sequential');
    paires = s(strcmp({s.ProcedureName}, 'paires'));
    vues = {};
    for k = 1:numel(paires)
        v = {paires(k).Parameterization.Name};
        vues = [vues, {[v{1} '-' v{2}], [v{1} '-' v{3}], [v{2} '-' v{3}]}]; %#ok<AGROW>
    end
    assert(numel(unique(vues)) == 16 && numel(paires) < 12, 'pairwise couvre chaque paire');
    sortie = evalc('re = run(s);');
    assert(all([re.Passed]), 'les tests a parametres passent');
    assert(~isempty(regexp(sortie, ['\n\[Terse\] Diagnostic logged \(\d{4}-\d\d-\d\d ' ...
                                    '\d\d:\d\d:\d\d\): single 2 9\n\.'], 'once')), ...
           'log de niveau 1');
    s = testsuite('TapisEssai', 'ParameterName', 'double', 'ParameterProperty', 'type');
    assert(~isempty(s) && all(contains({s.Name}, 'type=double')), 'filtres des parametres');
    s = testsuite('TapisEssai/carre');
    assert(numel(s) == 2, 'toutes les variantes d''une methode');
    s = testsuite('AleaEssai[generateur=g2]/[graine=0]simple');
    assert(isscalar(s) && strcmp(s.Name, 'AleaEssai[generateur=g2]/[graine=0]simple'), ...
           'une variante par son nom');
end

function verifierContraintes(tc)
% verifyThat et matlab.unittest.constraints, verifySameHandle, log, et les
% avertissements multiples.
    import matlab.unittest.constraints.*
    carte = containers.Map();
    causee = addCause(MException('a:b', 'x'), addCause(MException('c:d', 'y'), ...
                                                       MException('e:f', 'z')));
    causee = addCause(causee, MException('g:h', 't'));
    fichier = [mfilename('fullpath') '.m'];
    % valeur, contrainte satisfaite, contrainte qui ne l'est pas
    cas = {
        true, IsTrue, IsFalse
        5, IsEqualTo(5), IsEqualTo(6)
        "Bon Jour", IsEqualTo("bonjour", IgnoringCase = true, IgnoringWhitespace = true), ...
            IsEqualTo("bon jour")
        struct('a', 1, 'b', 2), IsEqualTo(struct('a', 1, 'b', 3), IgnoringFields = "b"), ...
            IsEqualTo(struct('a', 1, 'b', 3))
        1.05, IsEqualTo(1, Within = AbsoluteTolerance(0.1)), ...
            IsEqualTo(1, Within = RelativeTolerance(0.01))
        1.05, IsEqualTo(1, Within = AbsoluteTolerance(0.01) | RelativeTolerance(0.1)), ...
            IsEqualTo(1, Within = AbsoluteTolerance(0.1) & RelativeTolerance(0.01))
        single(1.05), IsEqualTo(single(1), Within = AbsoluteTolerance(1e-9, single(0.1))), ...
            IsEqualTo(single(1), Within = AbsoluteTolerance(0.1))
        carte, IsSameHandleAs(carte), IsSameHandleAs(containers.Map())
        carte, IsValid, HasLength(4)
        [1 2 3], HasSize([1 3]), ~HasSize([1 3])
        [1 2 3], HasLength(3) & ~IsEmpty, IsEmpty | HasElementCount(4)
        [1 2 3], IsGreaterThan(0) & IsLessThan(4), IsGreaterThanOrEqualTo(2)
        [1 2 3], IsLessThanOrEqualTo(3), IsScalar
        5, IsInstanceOf(?double) & IsOfClass('double'), IsOfClass(?single)
        'bonjour', ContainsSubstring('JOUR', IgnoringCase = true), ContainsSubstring('JOUR')
        'abab', ContainsSubstring('ab', WithCount = 2), ContainsSubstring('ab', WithCount = 1)
        'bonjour', StartsWithSubstring('bon') & EndsWithSubstring('jour'), ...
            StartsWithSubstring('jour')
        'jour', IsSubstringOf('bonjour') & Matches('^j'), IsSubstringOf('bon')
        [1 NaN], HasNaN & HasMissing, HasInf | IsFinite
        [1 2], HasUniqueElements & IsReal & ~IsSparse, ~IsReal
        [1 2 2], IsSameSetAs([2 1]) & IsSubsetOf(1:4) & IsSupersetOf(2), HasUniqueElements
        struct('a', 1), HasField('a'), HasField("b")
        fichier, IsFile & ~IsFolder & IsAnything, IsFolder
        EveryElementOf([1 2 3]), IsLessThan(4), IsLessThan(3)
        AnyElementOf([1 2 3]), IsLessThan(2), IsLessThan(1)
        EveryCellOf({'a', 'bc'}), IsInstanceOf(?char), HasLength(1)
        AnyCellOf({'a', 2}), IsInstanceOf(?double), IsInstanceOf(?cell)
        @true, ReturnsTrue & Eventually(IsTrue), Eventually(IsFalse, WithTimeoutOf = 0.05)
        @() error('a:b', 'x'), Throws('a:b'), Throws('a:c')
        @selonSorties, Throws('n:trois', WhenNargoutIs = 3), Throws(?MException)
        @() throw(causee), Throws('a:b', CausedBy = "c:d"), Throws('a:b', CausedBy = {'c:d', 'x:y'})
        @() throw(causee), Throws('a:b', CausedBy = ["g:h" "c:d" "e:f"], RespectingSet = true), ...
            Throws('a:b', CausedBy = 'c:d', RespectingSet = true)
        @() error('a:b', 'x'), Throws('a:b', RespectingSet = true), ...
            Throws('a:b', CausedBy = ?MException)
        @() deux(), IssuesWarnings({'w:b', 'w:a'}), IssuesWarnings({'w:a', 'w:c'})
        @() deux(), IssuesWarnings({'w:a', 'w:b', 'w:a'}, Exactly = true), ...
            IssuesWarnings({'w:a', 'w:b'}, RespectingCount = true)
        @() deux(), ...
            IssuesWarnings({'w:a', 'w:b'}, RespectingSet = true, RespectingOrder = true), ...
            IssuesWarnings({'w:b', 'w:a'}, RespectingOrder = true)
        @() 1, IssuesNoWarnings, IssuesWarnings("w:a")
        };
    for k = 1:size(cas, 1)
        [valeur, bonne, mauvaise] = cas{k, :}; %#ok<ASGLU>
        assert(strcmp(strtrim(evalc('tc.verifyThat(valeur, bonne)')), 'Verification passed.'), ...
               sprintf('contrainte satisfaite, cas %d', k));
        lignes = strsplit(evalc('tc.verifyThat(valeur, mauvaise)'), newline);
        assert(strcmp(lignes{1}, 'Verification failed.') && endsWith(lignes{5}, ' failed.'), ...
               sprintf('contrainte qui ne l''est pas, cas %d', k));
    end
    lignes = strsplit(evalc('tc.verifyThat("Hello", IsEqualTo("hello"))'), newline, ...
                      'CollapseDelimiters', false);
    attendu = {'Verification failed.', '    ---------------------', '    Framework Diagnostic:', ...
               '    ---------------------', '    IsEqualTo failed.', ...
               '    --> StringComparator failed.', '        --> The strings are not equal.', ...
               '        ', '        Actual Value:', '            "Hello"', ...
               '        Expected Value:', '            "hello"'};
    assert(isequal(lignes(1:numel(attendu)), attendu), 'diagnostic de la page verifyThat');
    me = addCause(MException('TOP:id', 'Top-Level Error!'), ...
                  MException('CAUSE1:id1', 'First Cause of Error!'));
    me = addCause(me, MException('CAUSE2:id2', 'Second Cause of Error!')); %#ok<NASGU>
    lignes = strsplit(evalc(['tc.verifyThat(@() me.throw, Throws("TOP:id", ' ...
                             'CausedBy = "CAUSE1:id1", RespectingSet = true))']), newline, ...
                      'CollapseDelimiters', false);
    attendu = {'    Throws failed.', ...
               ['    --> The following causes were unexpectedly found in the ' ...
                'exception tree:'], ...
               '        --> ''CAUSE2:id2''', '    --> Actual Error Report:', ...
               '            Error using @()me.throw', '            Top-Level Error!', ...
               '            ', '            Caused by:', ...
               '                First Cause of Error!', ...
               '                Second Cause of Error!', '    ', ...
               '    Actual Error Structure:', '        ?MException ''TOP:id''', ...
               '        --> ?MException ''CAUSE1:id1''', ...
               '        --> ?MException ''CAUSE2:id2''', '    ', '    Evaluated Function:'};
    assert(isequal(lignes(5:4 + numel(attendu)), attendu), 'diagnostic de la page Throws');
    lignes = strsplit(evalc('tc.verifyThat([1 2 3], ~HasSize([1 3]))'), newline);
    assert(strcmp(lignes{5}, '    Negated HasSize failed.') && any(strcmp(lignes, ...
           '    --> The value must not have the size specified.')) && ...
           any(strcmp(lignes, '    Prohibited Size:')), 'diagnostic d''une negation');
    addpath(fullfile(fileparts(mfilename('fullpath')), 'unittest', 'contraintes'));
    nettoyage = onCleanup(@() rmpath(fullfile(fileparts(mfilename('fullpath')), ...
                                              'unittest', 'contraintes'))); %#ok<NASGU>
    assert(contains(evalc('tc.verifyThat(3, ~EstPairEssai & IsLessThan(9))'), 'passed'), ...
           'une contrainte a soi se nie et se combine');
    assert(contains(evalc('tc.verifyThat(3, EstPairEssai)'), 'EstPairEssai failed: 3.') && ...
           contains(evalc('tc.verifyThat(4, ~EstPairEssai)'), ...
                    'Negated EstPairEssai failed: 4.'), ...
           'diagnostics d''une contrainte a soi');
    identifiant = '';
    try
        ~IssuesNoWarnings; %#ok<VUNUS>
    catch err
        identifiant = err.identifier;
    end
    assert(~isempty(identifiant), 'IssuesNoWarnings ne se nie pas');
    identifiant = '';
    try
        evalc('tc.assertThat(1, IsEmpty)');
    catch err
        identifiant = err.identifier;
    end
    assert(strcmp(identifiant, 'MatLibre:unittest:assertion'), 'assertThat arrete');
    assert(contains(evalc('tc.verifySameHandle(carte, carte)'), 'passed'), 'verifySameHandle');
    assert(contains(evalc('tc.verifySameHandle(carte, containers.Map())'), ...
                    '--> Values do not refer to the same handle.'), 'poignees differentes');
    assert(contains(evalc('tc.verifySameHandle([tc tc], [tc tc])'), 'passed'), ...
           'tableau de poignees');
    assert(contains(evalc('tc.verifySameHandle(5, 5)'), 'Verification failed.'), ...
           'verifySameHandle veut une poignee');
    assert(contains(evalc('tc.verifyWarning(@() deux(), {''w:b'', ''w:a''})'), 'passed'), ...
           'verifyWarning voit tous les avertissements');
    assert(contains(evalc('tc.verifyWarning(@() deux(), {''w:b'', ''w:c''})'), 'failed'), ...
           'verifyWarning les veut tous');
    assert(isempty(evalc('tc.log(''niveau 2''); tc.log(''Detailed'', ''niveau 3'')')), ...
           'log au-dela du niveau 1');
    assert(contains(evalc('tc.log(matlab.unittest.Verbosity.Terse, "un message")'), ...
                    '): un message'), 'log de niveau 1');
    assert(isa(carte, 'handle'), 'une containers.Map est une poignee');
end

function verifierCasRares(tc)
% Des cas que la relecture a trouves en defaut.
    global journalTests
    import matlab.unittest.constraints.*
    d = tempname;
    mkdir(fullfile(d, '+pkgEssai'));
    nettoyage = onCleanup(@() rmdir(d, 's')); %#ok<NASGU>
    ecrire = @(nom, lignes) ecrireFichier(fullfile(d, nom), lignes);

    % Un script sans section tourne, et peut echouer.
    ecrire('scriptEntierTest.m', {'assert(false, ''echec voulu'')'});
    evalc('re = runtests(fullfile(d, ''scriptEntierTest.m''));');
    assert(isscalar(re) && re.Failed, 'un script sans section est execute');

    % Une section de commentaires n'appelle pas la premiere fonction locale.
    journalTests = {};
    ecrire('commentairesTest.m', {'%% Les tests de aide', '% rien a executer', '%% Un', ...
           'assert(aide(1) == 2)', 'function y = aide(x)', 'global journalTests', ...
           'journalTests{end + 1} = nargin;', 'y = 2 * x;', 'end'});
    evalc('re = runtests(fullfile(d, ''commentairesTest.m''));');
    assert(numel(re) == 2 && all([re.Passed]) && isequal(journalTests, {1}), ...
           'une section sans code ne fait rien');

    % Une methode redefinie dans un bloc « methods » nu garde son role.
    ecrire('ParentEssai.m', {'classdef ParentEssai < matlab.unittest.TestCase', ...
           'methods (TestMethodSetup), function preparer(~), end, end', ...
           'methods (Test), function un(tc), tc.verifyTrue(false), end, end', 'end'});
    ecrire('EnfantEssai.m', {'classdef EnfantEssai < ParentEssai', 'methods', ...
           'function preparer(~), end', 'function un(tc), tc.verifyTrue(true), end', 'end', 'end'});
    evalc('re = runtests(fullfile(d, ''EnfantEssai.m''));');
    assert(isscalar(re) && re.Passed, 'une methode redefinie sans attribut');

    % Une classe aux parametres mal ecrits n'arrete pas le dossier.
    ecrire('FautifEssai.m', {'classdef FautifEssai < matlab.unittest.TestCase', ...
           'properties (TestParameter), niveau = {1, 2}; end', ...
           'methods (Test), function un(~, nivau), end, end', 'end'});
    lastwarn('');
    sortie = evalc('re = runtests(d);');
    [message, identifiant] = lastwarn;
    assert(numel(re) == 5 && strcmp(identifiant, 'MatLibre:unittest:fichierInvalide') && ...
           contains(message, 'FautifEssai.m') && contains(sortie, 'Running EnfantEssai'), ...
           'une classe fautive est signalee, les autres tournent');
    delete(fullfile(d, 'FautifEssai.m'))

    % Des tests en fonctions dans un dossier d'espace de noms.
    ecrire('+pkgEssai/aide.m', {'function y = aide(x)', 'y = x + 1;', 'end'});
    ecrire('+pkgEssai/calculTest.m', {'function t = calculTest', ...
           't = functiontests(localfunctions);', 'end', 'function testUn(tc)', ...
           'tc.verifyEqual(pkgEssai.aide(1), 2)', 'end'});
    evalc('re = runtests(fullfile(d, ''+pkgEssai''));');
    assert(isscalar(re) && re.Passed && strcmp(re.Name, 'pkgEssai.calculTest/testUn'), ...
           'des tests en fonctions dans un paquet');

    % Les avertissements des fonctions natives.
    texte = evalc(['tc.verifyWarning(@() garder(fullfile(d, ''poignee.mat'')), ' ...
                   '''MatLibre:save:PoigneeNonEcrite'')']);
    assert(contains(texte, 'passed'), 'un avertissement leve par le coeur');

    % C1 & C2 : la seconde ne se lit pas quand la premiere a echoue.
    texte = evalc('tc.verifyThat({1}, IsInstanceOf(?double) & IsFinite)');
    assert(contains(texte, 'IsInstanceOf failed.') && ~contains(texte, 'IsFinite'), ...
           'C1 & C2 s''arrete a C1');
    texte = evalc('tc.verifyThat({1}, ~(IsInstanceOf(?cell) | IsFinite))');
    assert(contains(texte, 'Negated IsInstanceOf failed.'), '~(C1 | C2) s''arrete a C1');

    % La fonction n'est appelee qu'une fois.
    compteur = containers.Map({'n'}, {0});
    evalc('tc.verifyThat(@() compter(compteur), Throws(''a:b''))');
    assert(compteur('n') == 1, 'Throws n''appelle la fonction qu''une fois');
    evalc('tc.verifyThat(@() compter(compteur), IssuesWarnings({''a:b''}))');
    assert(compteur('n') == 2, 'IssuesWarnings aussi');
    evalc('tc.verifyThat(@() compter(compteur), Eventually(IsTrue, WithTimeoutOf = 0))');
    assert(compteur('n') == 3, 'Eventually n''attend qu''une fois');

    % Une tolerance par classe, jusque dans une structure.
    texte = evalc(['tc.verifyThat(struct(''a'', single(1.05), ''b'', {{2}}), ' ...
                   'IsEqualTo(struct(''a'', single(1), ''b'', {{2 + 1e-12}}), ' ...
                   'Within = AbsoluteTolerance(1e-9, single(0.1))))']);
    assert(contains(texte, 'passed'), 'une tolerance par classe dans une structure');

    % Une table est un ensemble de lignes.
    t = table([1; 1; 2], {'a'; 'b'; 'a'}, [1 2; 1 2; 1 2]);
    assert(HasUniqueElements().satisfiedBy(t) && ~HasUniqueElements().satisfiedBy([t; t(2, :)]), ...
           'HasUniqueElements sur une table');
end

function garder(fichier)
    h = @sin; %#ok<NASGU>
    save(fichier, 'h');
end

function r = compter(compteur)
    compteur('n') = compteur('n') + 1;
    r = false;
end

function ecrireFichier(chemin, lignes)
    fid = fopen(chemin, 'w');
    fprintf(fid, '%s\n', lignes{:});
    fclose(fid);
end

function varargout = selonSorties()
    if nargout == 3
        error('n:trois', 'trois sorties');
    end
    varargout = {1};
end

function deux()
    warning('w:a', 'premier');
    warning('w:b', 'second');
    warning('w:a', 'troisieme');
end

function lignes = sortieDe(tc, code) %#ok<INUSL>
% Ce qu'écrit CODE, ligne à ligne.
    lignes = strsplit(evalc(code), newline, 'CollapseDelimiters', false);
end

function nom = metaclasseMasquee()
    metaclass = 1:200; %#ok<NASGU>
    m = ?double;
    nom = m.Name;
end

function n = ligneCourante()
    s = dbstack();
    n = s(1).line;
end
