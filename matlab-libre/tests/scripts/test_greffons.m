%% test_greffons : le lanceur de matlab.unittest, ses greffons, ses rapports (E71)
% matlab.unittest.TestRunner, testrunner, matlab.unittest.plugins, les
% enregistrements de diagnostics, JUnit, TAP et HTML. Les textes attendus
% viennent des pages des classes et de « Generate Custom Output Format ».
disp('--- greffons ---');
import matlab.unittest.TestRunner
import matlab.unittest.plugins.*
import matlab.automation.streams.ToFile
ici = fileparts(mfilename('fullpath'));
addpath(fullfile(ici, 'unittest', 'greffons'), fullfile(ici, 'unittest', 'fixations'));
global journalTests
bac = tempname;
mkdir(bac)
suite = testsuite('ExempleGreffonEssai');
assert(isequal({suite.ProcedureName}, {'testOne', 'testTwo', 'testThree', 'testFour', ...
                                       'testFive'}), 'la suite');
avertit = warning('off', 'essai:attention');

%% ------------------- lanceurs et niveaux
r = run(TestRunner.withNoPlugins, suite);
assert(isequal([r.Passed], [false false true false false]) && ...
       isequal([r.Failed], [true true false false true]) && ...
       isequal([r.Incomplete], [false true false true true]), 'withNoPlugins');
assert(isempty(evalc('run(TestRunner.withNoPlugins, suite);')), 'sans greffon, rien ne s''écrit');
assert(isempty(fieldnames(r(1).Details)), 'ni ne se garde');
r = run(testrunner("minimal"), suite(1));
assert(isempty(evalc('run(testrunner("minimal"), suite);')), 'minimal');
texte = evalc('run(testrunner("textoutput"), suite);');
assert(contains(texte, 'Running ExempleGreffonEssai') && contains(texte, 'Failure Summary:'), ...
       'textoutput');
texte = evalc('runtests(''ExempleGreffonEssai'', OutputDetail=0);');
assert(isempty(texte), 'OutputDetail=0');
lignes = lignesDe(evalc('runtests(''ExempleGreffonEssai'', OutputDetail=1);'));
assert(contains(lignes{1}, '[Terse] Diagnostic logged (') && endsWith(lignes{1}, '): coucou'), ...
       'message de niveau 1');
assert(startsWith(lignes{2}, ['FAIL: ExempleGreffonEssai/testOne in ' ...
                              'ExempleGreffonEssai.testOne at 6 ']) && ...
       endsWith(lignes{2}, ':: verifyEqual failed.'), 'une ligne par échec');
texte = evalc('runtests(''ExempleGreffonEssai'', LoggingLevel=3);');
assert(contains(texte, '[Detailed] Diagnostic logged (') && contains(texte, 'le detail'), ...
       'LoggingLevel');
texte = evalc('r = runtests(''ExempleGreffonEssai/testThree'', OutputDetail=4);');
for attendu = {' Running ExempleGreffonEssai', '  Setting up ExempleGreffonEssai', ...
               '   Running ExempleGreffonEssai/testThree', '    Evaluating Test: testThree', ...
               '  Tearing down ExempleGreffonEssai'}
    assert(any(strcmp(lignesDe(texte), attendu{1})), 'Verbose : %s', attendu{1});
end
assert(~isempty(regexp(texte, ' Done ExempleGreffonEssai in [\d.e-]+ seconds', 'once')), 'durée');
evalc('r = runtests(''ExempleGreffonEssai/testThree'', Strict=true);');
assert(r.Passed, 'Strict, sans avertissement');

%% ------------------- enregistrements de diagnostics
evalc('r = runtests(''ExempleGreffonEssai'');');
e = r(1).Details.DiagnosticRecord;
assert(isequal({e.Event}, {'DiagnosticLogged', 'VerificationFailed'}), 'par défaut');
assert(isa(e(1), 'matlab.unittest.plugins.diagnosticrecord.LoggedDiagnosticRecord') && ...
       isequal(e(1).LoggedDiagnosticResult, {'coucou'}) && ...
       e(1).Verbosity == matlab.automation.Verbosity.Terse && isdatetime(e(1).Timestamp), 'log');
assert(strcmp(e(2).EventLocation, 'ExempleGreffonEssai/testOne') && ...
       e(2).EventScope == matlab.unittest.Scope.TestMethod && e(2).Stack(1).line == 6 && ...
       isequal(e(2).TestDiagnosticResults, {'Values must be equal.'}) && ...
       contains(e(2).Report, 'Verification failed in ExempleGreffonEssai/testOne.'), ...
       'une vérification');
e = r(5).Details.DiagnosticRecord;
assert(isscalar(e) && strcmp(e.Event, 'ExceptionThrown') && ...
       strcmp(e.Exception.identifier, 'essai:casse') && ...
       contains(e.Report, 'Error using ExempleGreffonEssai/testFive (line 20)'), 'une erreur');
l = TestRunner.withNoPlugins;
l.addPlugin(DiagnosticsRecordingPlugin(IncludingPassingDiagnostics=true, LoggingLevel=4))
r = run(l, suite(1:4));
e = r(1).Details.DiagnosticRecord;
assert(isequal({e.Event}, {'DiagnosticLogged', 'DiagnosticLogged', 'VerificationFailed', ...
                           'VerificationPassed'}), 'tout garder');
assert(isequal({e.selectFailed.Event}, {'VerificationFailed'}) && ...
       isequal({e.selectPassed.Event}, {'VerificationPassed'}) && ...
       numel(e.selectLogged) == 2 && isempty(e.selectIncomplete), 'select...');
assert(strcmp(r(4).Details.DiagnosticRecord.selectIncomplete.Event, 'AssumptionFailed'), ...
       'selectIncomplete');

%% ------------------- LoggingPlugin et les flux
nom = fullfile(bac, 'journal.txt');
l = TestRunner.withNoPlugins;
l.addPlugin(LoggingPlugin.withVerbosity("Concise", ToFile(nom)))
l.addPlugin(LoggingPlugin.withVerbosity(3, ToFile(nom), HideLevel=true, HideTimestamp=true, ...
                                        ExcludingLowerLevels=true))
run(l, suite(1));
lignes = lignesDe(fileread(nom));
assert(~isempty(regexp(lignes{1}, ['^   \[Terse\] Diagnostic logged ' ...
                                   '\(\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\): coucou$'], 'once')), ...
       'LoggingPlugin');
assert(strcmp(lignes{2}, 'Diagnostic logged: le detail'), 'HideLevel, HideTimestamp');
f = matlab.automation.streams.ToUniqueFile(bac, WithPrefix='a_', WithExtension='.log');
print(f, '%s %d\n', 'essai', 3)
[~, base, ext] = fileparts(f.Filename);
assert(startsWith(base, 'a_') && strcmp(ext, '.log') && ...
       strcmp(fileread(f.Filename), sprintf('essai 3\n')), 'ToUniqueFile');
assert(isa(matlab.unittest.plugins.ToFile(nom), 'matlab.automation.streams.ToFile'), ...
       'ancien nom de ToFile');

%% ------------------- greffons à soi
nom = fullfile(bac, 'format.txt');
l = TestRunner.withNoPlugins;
l.addPlugin(FormatEssaiPlugin(ToFile(nom)))
r = l.run(suite(1:4));
l.run(suite([r.Incomplete]));
assert(isequal(lignesDe(fileread(nom)), { ...
    '--- NEW TEST SESSION', '### FAILED ### - ExempleGreffonEssai/testOne 1', ...
    '### FAILED ### - ExempleGreffonEssai/testTwo 2', ...
    '### PASSED ### - ExempleGreffonEssai/testThree 3', ...
    '### SKIPPED ### - ExempleGreffonEssai/testFour 4', '--- NEW TEST SESSION', ...
    '### FAILED ### - ExempleGreffonEssai/testTwo 1', ...
    '### SKIPPED ### - ExempleGreffonEssai/testFour 2', ''}), 'la page du format personnalisé');
l = TestRunner.withNoPlugins;
l.addPlugin(EtapesEssaiPlugin('1'))
l.addPlugin(EtapesEssaiPlugin('2'))
journalTests = {};
r = run(l, testsuite('PartageDeuxEssai'));
assert(isequal(journalTests, { ...
    '1>runSession ', '2>runSession ', '1>runTestSuite1/1 ', '2>runTestSuite1/1 ', 'setup b', ...
    '2setupShared Pose b FixationEssai', '1setupShared Pose b FixationEssai', ...
    '1>runTestClass PartageDeuxEssai', '2>runTestClass PartageDeuxEssai', ...
    '1>runTest PartageDeuxEssai/noms', '2>runTest PartageDeuxEssai/noms', ...
    '1setupTestMethod PartageDeuxEssai/noms', '2setupTestMethod PartageDeuxEssai/noms', ...
    '1runTestMethod PartageDeuxEssai/noms', '2runTestMethod PartageDeuxEssai/noms', ...
    'PartageDeuxEssai b', '2passe FixationEssai', '1passe FixationEssai', ...
    '2<runTestClass PartageDeuxEssai', '1<runTestClass PartageDeuxEssai', 'teardown b', ...
    'second b', 'premier b', '2teardownShared Ote b FixationEssai', ...
    '1teardownShared Ote b FixationEssai', '1fini 1 ', '2fini 1 ', '2<runSession ', ...
    '1<runSession '}), 'l''emboîtement des étapes');
assert(r.Details.Session1 == 1 && r.Details.Session2 == 1 && ...
       isequal(r.Details.Tests, {true, true}), 'ResultDetails.append');

%% ------------------- avertissements
warning('on', 'essai:attention');
l = testrunner('minimal');
l.addPlugin(FailOnWarningsPlugin)
l.addPlugin(DiagnosticsRecordingPlugin)
evalc('r = run(l, suite(5));');
e = r.Details.DiagnosticRecord;
assert(isequal({e.Event}, {'ExceptionThrown', 'VerificationFailed'}), 'FailOnWarningsPlugin');
assert(contains(e(2).Report, sprintf(['    ExempleGreffonEssai/testFive issued warnings:\n' ...
    '        ---------------\n        essai:attention\n        ---------------\n' ...
    '        attention\n            In '])), 'l''avertissement est décrit');
l = testrunner('minimal');
l.addPlugin(FailOnWarningsPlugin(Ignoring="essai:attention"))
l.addPlugin(DiagnosticsRecordingPlugin)
evalc('r = run(l, suite(5));');
assert(isscalar(r.Details.DiagnosticRecord), 'Ignoring');
warning('off', 'essai:attention');
% L'arrêt lui-même : tests/console/debogueur.
p = StopOnFailuresPlugin("IncludingAssumptionFailures", true);
assert(p.IncludeAssumptionFailures, 'StopOnFailuresPlugin');

%% ------------------- JUnit
nom = fullfile(bac, 'junit.xml');
l = testrunner('minimal');
l.addPlugin(XMLPlugin.producingJUnitFormat(nom))
run(l, suite);
texte = fileread(nom);
lignes = lignesDe(texte);
assert(strcmp(lignes{1}, '<?xml version="1.0" encoding="UTF-8" standalone="no" ?>') && ...
       strcmp(lignes{2}, '<testsuites>'), 'en-tête JUnit');
assert(startsWith(lignes{3}, ['  <testsuite errors="1" failures="2" ' ...
                              'name="ExempleGreffonEssai" skipped="1" tests="5" time="']), ...
       'testsuite');
assert(startsWith(lignes{4}, ['    <testcase classname="ExempleGreffonEssai" name="testOne" ' ...
                              'time="']), 'testcase');
assert(strcmp(lignes{5}, ['      <failure type="VerificationFailure">Verification failed in ' ...
                          'ExempleGreffonEssai/testOne.']), 'failure');
assert(contains(texte, '    --&gt; The numeric values are not equal using &quot;isequaln'), ...
       'entités');
assert(contains(texte, '(ExempleGreffonEssai.testOne) at 6</failure>') && ...
       contains(texte, 'type="AssertionFailure"') && contains(texte, '<skipped>') && ...
       contains(texte, '<error type="essai:casse">') && ...
       contains(texte, 'c''est &lt;casse&gt;'), 'les autres éléments');
s = readstruct(nom);
noms = cellfun(@(c) string(c.nameAttribute), s.testsuite.testcase);
assert(isequal(noms(:)', ["testOne" "testTwo" "testThree" "testFour" "testFive"]), ...
       'XML lisible');

% Des tests qui échouent sans rien dire : la fixation partagée est tombée
% devant une autre classe.
l = testrunner('minimal');
l.addPlugin(XMLPlugin.producingJUnitFormat(nom))
run(l, testsuite({'PartageRateEssai', 'PartageRateSuiteEssai'}));
lignes = lignesDe(fileread(nom));
k = find(contains(lignes, 'name="trois"'));
assert(isscalar(k) && endsWith(lignes{k}, '>') && ~endsWith(lignes{k}, '/>') && ...
       startsWith(lignes{k + 1}, '      <failure'), 'un échec se voit toujours');

%% ------------------- TAP
nom = fullfile(bac, 'sortie.tap');
l = testrunner('minimal');
l.addPlugin(TAPPlugin.producingVersion13(ToFile(nom), LoggingLevel=0))
run(l, suite(1:4));
lignes = lignesDe(fileread(nom));
debut = {'TAP version 13', '1..4', 'not ok 1 - ExempleGreffonEssai/testOne', '    ---', ...
         '    Event:', '        Event Name: ''VerificationFailed''', ...
         '        Event Location: ''ExempleGreffonEssai/testOne''', ...
         '        Test Diagnostic: |', '            Values must be equal.', ...
         '        Framework Diagnostic: |', '            verifyEqual failed.'};
assert(isequal(lignes(1:numel(debut)), debut), 'TAP version 13');
assert(any(strcmp(lignes, 'ok 3 - ExempleGreffonEssai/testThree')) && ...
       any(startsWith(lignes, 'ok 4 - ExempleGreffonEssai/testFour # SKIP')), ...
       'réussite, test sauté');
l = testrunner('minimal');
l.addPlugin(TAPPlugin.producingOriginalFormat(LoggingLevel=0))
lignes = lignesDe(evalc('run(l, suite(1));'));
assert(isequal(lignes(1:4), {'1..1', 'not ok 1 - ExempleGreffonEssai/testOne', ...
                             ['# ' repmat('=', 1, 80)], ...
                             '# Verification failed in ExempleGreffonEssai/testOne.'}), ...
       'format d''origine');

%% ------------------- HTML
nom = fullfile(bac, 'un.html');
l = testrunner('minimal');
l.addPlugin(TestReportPlugin.producingHTML(nom, Title="Essai <1>", ...
                                           IncludingCommandWindowText=true))
l.addPlugin(LoggingPlugin.withVerbosity(1))
texte = evalc('r = run(l, suite);');
assert(contains(texte, sprintf(['Generating test report. Please wait.\n' ...
    '    Preparing content for the test report.\n' ...
    '    Adding content to the test report.\n    Writing test report to file.\n' ...
    'Test report has been saved to:\n %s\n'], nom)), 'ce que dit le rapport');
page = fileread(nom);
assert(contains(page, '<title>Essai &lt;1&gt;</title>') && contains(page, '<style>') && ...
       contains(page, 'Verification failed in ExempleGreffonEssai/testOne.') && ...
       contains(page, '<b>3</b> Failed') && contains(page, 'Command Window Output'), ...
       'un seul fichier');
evalc('r = runtests(''ExempleGreffonEssai'');');
evalc('generateHTMLReport(r, fullfile(bac, ''rapport''), MainFile="tests.html")');
page = fileread(fullfile(bac, 'rapport', 'tests.html'));
assert(contains(page, '<title>MATLAB® Test Report</title>') && ~contains(page, '<style>') && ...
       isfile(fullfile(bac, 'rapport', 'report.css')), 'generateHTMLReport dans un dossier');
assert(contains(page, 'Error using ExempleGreffonEssai/testFive (line 20)'), 'ses diagnostics');

%% ------------------- une assertion fatale ne laisse rien derrière elle
avant = pwd;
l = testrunner('minimal');
l.addPlugin(FailOnWarningsPlugin)
l.addPlugin(TestReportPlugin.producingHTML(fullfile(bac, 'fatal.html'), ...
                                           IncludingCommandWindowText=true))
fatale = false;
try
    evalc('run(l, testsuite(''FataleClasseEssai''));');
catch e
    fatale = strcmp(e.identifier, 'MatLibre:unittest:fatale');
end
assert(fatale && strcmp(pwd, avant) && isfile(fullfile(bac, 'fatal.html')), 'fatalAssert');
evalc('warning(''essai:apres'', ''noté si quelque chose écoute'')');
assert(matlibre_avertissements('debut') == 0, 'plus rien n''écoute les avertissements');
matlibre_avertissements('fin', 0);

%% ------------------- événements et diagnostics
tc = matlab.unittest.TestCase.forInteractiveUse;
texte = evalc('tc.verifyThat(7.5, ContrainteAfficheeEssai)');
assert(contains(texte, '7.5000'), 'le diagnostic d''une contrainte à soi');
import matlab.unittest.constraints.Eventually
texte = evalc('tc.verifyThat(@() 7.5, Eventually(ContrainteAfficheeEssai, WithTimeoutOf=0.02))');
assert(contains(texte, '7.5000'), 'et dans Eventually');
assert(~event.hasListener(tc, 'VerificationFailed'), 'hasListener : aucun');
vus = {};
el = addlistener(tc, 'VerificationFailed', @(~, e) assignin('base', 'evenementVu', e));
assert(event.hasListener(tc, 'VerificationFailed'), 'hasListener');
el.Enabled = false;
assert(~event.hasListener(tc, 'VerificationFailed'), 'hasListener respecte Enabled');
el.Enabled = true;
evalc('tc.verifyEqual(3, 4, ''faux'')');
assert(evenementVu.ActualValue == 3 && strcmp(evenementVu.TestDiagnostic, 'faux') && ...
       strcmp(evenementVu.TestDiagnosticResults.DiagnosticText, 'faux') && ...
       contains(evenementVu.FrameworkDiagnosticResults.DiagnosticText, 'verifyEqual failed.'), ...
       'QualificationEventData');
d = matlab.automation.diagnostics.Diagnostic.join('un', @() disp('deux'), 3);
assert(isa(d(1), 'matlab.automation.diagnostics.StringDiagnostic') && ...
       isa(d(2), 'matlab.automation.diagnostics.FunctionHandleDiagnostic') && ...
       isa(d(3), 'matlab.automation.diagnostics.DisplayDiagnostic'), 'Diagnostic.join');
diagnose(d(2))
assert(strcmp(strtrim(d(2).DiagnosticText), 'deux'), 'DiagnosticText');

warning(avertit);
rmdir(bac, 's')
rmpath(fullfile(ici, 'unittest', 'greffons'), fullfile(ici, 'unittest', 'fixations'));
disp('greffons : toutes les verifications passent');

function lignes = lignesDe(texte)
lignes = strsplit(texte, newline, 'CollapseDelimiters', false);
end
