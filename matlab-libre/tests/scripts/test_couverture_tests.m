%% test_couverture_tests : la couverture du code par les tests (E71)
% CodeCoveragePlugin, ses formats, matlab.coverage.Result et l'option
% ReportCoverageFor de runtests. L'exemple quadraticSolver et ses nombres
% (« 4 4 », « 3 1 2 2 ») sont ceux des pages CodeCoveragePlugin et
% coverageSummary ; les unités comptées, celles de « Types of Code Coverage
% for MATLAB Source Code ».
disp('--- couverture ---');
import matlab.unittest.plugins.CodeCoveragePlugin
import matlab.unittest.plugins.codecoverage.*
ici = fullfile(fileparts(mfilename('fullpath')), 'unittest', 'couverture');
source = fullfile(ici, 'source');
addpath(ici, source);
bac = tempname;
mkdir(bac)

%% ------------------- l'exemple des pages
solveur = fullfile(source, 'quadraticSolver.m');
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFile(solveur, Producing=format))
r = run(l, testsuite('SolverTest'));
assert(all([r.Passed]) && isscalar(format.Result), 'les tests passent, un fichier');
c = format.Result;
[resume, description] = coverageSummary(c, "statement");
assert(isequal(resume, [4 4]), 'coverageSummary');
assert(isequal([description.statement.ExecutionCount], [3 1 2 2]), 'ExecutionCount');
assert(isequal(description.statement(2), struct('StartLine', 6, 'StartColumn', 5, 'EndLine', 7, ...
                                                'EndColumn', 40, 'ExecutionCount', 1)), ...
       'la place d''une instruction sur deux lignes');
[resume, description] = coverageSummary(c, 'function');
assert(isequal(resume, [1 1]) && strcmp(description.function.Name, 'quadraticSolver') && ...
       description.function.ExecutionCount == 3, 'les fonctions');
assert(isstring(c.Filename) && endsWith(c.Filename, 'quadraticSolver.m') && ...
       isdatetime(c.CreationDate), 'les propriétés');
texte = evalc('disp(c)');
assert(contains(texte, 'Result with properties:') && ...
       contains(texte, ['Coverage summary (use generateHTMLReport to generate an HTML ' ...
                        'report):']) && ...
       contains(texte, 'Function: 1/1 (100%)') && contains(texte, 'Statement: 4/4 (100%)'), ...
       'l''affichage');
assert(contains(evalc('disp([c c])'), '1×2 Result array'), 'l''affichage d''un tableau');

%% ------------------- ce qui compte pour une instruction
m = matlibre_couverture('debut', {fullfile(source, 'cheminsEssai.m')});
for n = [-1 0 1 3 7]
    cheminsEssai(n);
end
mesure = matlibre_couverture('fin', m);
unites = mesure{1}.Statements;
lignes = regexp(fileread(mesure{1}.Fichier), '\r?\n', 'split');
ecrit = cell(1, size(unites, 1));
for k = 1:numel(ecrit)
    fin = unites(k, 4);
    if unites(k, 3) > unites(k, 1)
        fin = numel(lignes{unites(k, 1)});
    end
    ecrit{k} = lignes{unites(k, 1)}(unites(k, 2):fin);
end
attendu = {'persistent appels', 5; 'if isempty(appels)', 5; 'appels = 0', 1
           'appels = appels + 1', 5; 'r = 0', 5; 'if n < 0', 5; 'r = -1', 1
           'elseif n == 0', 4; 'r = 0', 1; 'r = 1', 3; 'switch n', 5; 'case {1, 2}', 5
           'r = r + 10', 1; 'case 3', 4; 'r = r + 20', 1; 'r = r + 30', 3; 'for k = 1:3', 5
           'if k == 2', 15; 'continue', 5; 'r = r + k', 10; 'while true', 5; 'break', 5
           'try', 5; 'if n == 7', 5; 'error(''essai:sept'', ''sept'')', 1
           'r = r + interne(n)', 4; 'catch err', 1; 'r = numel(err.message)', 1
           'texte = ''é😀''', 5; 'r = r + 0 * numel(texte)', 5
           'eval(''r = r + 1; r = r - 1;'')', 5; 'f = @(x) x + 1', 5; 'r = f(r) + jamais', 5
           'return', 5; 'v = x * ...', 4; 'v = 0', 5; 'v = 1', 0};
for k = 1:max(numel(ecrit), size(attendu, 1))
    assert(strcmp(ecrit{k}, attendu{k, 1}) && unites(k, 5) == attendu{k, 2}, ...
           'unité %d : « %s » %d fois, attendu « %s » %d fois', k, ecrit{k}, unites(k, 5), ...
           attendu{k, 1}, attendu{k, 2});
end
assert(isequal(mesure{1}.Names, {'cheminsEssai', 'interne', 'jamais', 'oubliee'}) && ...
       isequal(mesure{1}.Functions(:, 5)', [5 4 5 0]), 'ses fonctions');

%% ------------------- classes, parfor, fonctions imbriquées
fichiers = cellfun(@(n) fullfile(source, [n '.m']), ...
                   {'CompteurEssai', 'boucleEssai', 'fabriqueEssai', 'appelantEssai'}, ...
                   'UniformOutput', false);
m = matlibre_couverture('debut', fichiers);
c = CompteurEssai(2);
c.avancer;
assert(c.Double == 6);
CompteurEssai.neuf;
assert(isequal(boucleEssai(6), (1:6) .^ 2));
assert(strcmp(appelantEssai(fabriqueEssai), 'fabriqueEssai'), 'mfilename d''une imbriquée');
mesure = matlibre_couverture('fin', m);
assert(isequal(mesure{1}.Names, {'CompteurEssai', 'avancer', 'get.Double', 'reculer', 'neuf'}) ...
       && isequal(mesure{1}.Functions(:, 5)', [2 1 1 0 1]), 'les méthodes');
assert(isequal(mesure{1}.Statements(:, 5)', [2 2 1 1 0 1]), 'leurs instructions');
assert(isequal(mesure{2}.Statements(:, 5)', [1 1 6 6 6]), 'le corps d''un parfor');
assert(isequal(mesure{3}.Statements(:, 5)', [1 1]) && ...
       isequal(mesure{4}.Statements(:, 5)', 1), 'une imbriquée appelée d''ailleurs');

%% ------------------- deux mesures emboîtées ; le profileur à part
m1 = matlibre_couverture('debut', {solveur});
quadraticSolver(1, -3, 2);
m2 = matlibre_couverture('debut', {solveur});
quadraticSolver(1, -3, 2);
x2 = matlibre_couverture('fin', m2);
quadraticSolver(1, -3, 2);
s = profile('status');
assert(strcmp(s.ProfilerStatus, 'off'), 'la couverture n''allume pas le profileur');
profile on
quadraticSolver(1, -3, 2);
profile off
quadraticSolver(1, -3, 2);
x1 = matlibre_couverture('fin', m1);
assert(isequal(x2{1}.Statements(:, 5)', [1 0 1 1]), 'la mesure intérieure');
assert(isequal(x1{1}.Statements(:, 5)', [5 0 5 5]), 'l''extérieure, profileur compris');
assert(isequal(matlibre_profil_lignes('quadraticSolver'), [5 1; 10 1; 11 1]), ...
       'le profileur n''a compté que son passage');
assert(isempty(matlibre_couverture('fin', m1)), 'une mesure finie ne se rend qu''une fois');

%% ------------------- dossiers, espaces de noms, scripts à sections
noms = @(r) regexprep(cellstr([r.Filename]), '^.*[\\/]', '');
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFolder(source, Producing=format))
run(l, testsuite('SolverTest'));
assert(isequal(noms(format.Result), {'CompteurEssai.m', 'appelantEssai.m', 'boucleEssai.m', ...
                                     'cheminsEssai.m', 'fabriqueEssai.m', 'quadraticSolver.m'}), ...
       'forFolder s''arrête au dossier');
s = coverageSummary(format.Result, "statement");
assert(isequal(size(s), [6 2]) && s(6, 1) == 4 && ~any(s(1:5, 1)), 'une ligne par fichier');
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFolder(source, IncludingSubfolders=true, Producing=format))
run(l, testsuite('SolverTest'));
assert(isequal(setdiff(noms(format.Result), {'CompteurEssai.m'}), ...
               {'appelantEssai.m', 'boucleEssai.m', 'cheminsEssai.m', 'dehors.m', ...
                'fabriqueEssai.m', 'fond.m', 'loinEssai.m', 'quadraticSolver.m'}), ...
       'IncludingSubfolders');
for cas = {{}, {'dehors.m'}; {'IncludingInnerNamespaces', true}, {'dehors.m', 'fond.m'}
           {'IncludingSubpackages', true}, {'dehors.m', 'fond.m'}}'
    format = CoverageResult;
    l = testrunner("minimal");
    addPlugin(l, CodeCoveragePlugin.forNamespace('mesure', cas{1}{:}, 'Producing', format))
    run(l, testsuite('matlab.unittest.TestCase'));
    assert(isequal(noms(format.Result), cas{2}), 'forNamespace');
end
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forPackage("mesure.dedans", Producing=CoverageResult))
addPlugin(l, CodeCoveragePlugin.forFile('sectionsMesureTest', Producing=format))
run(l, testsuite('sectionsMesureTest'));
[s, d] = coverageSummary(format.Result, 'statement');
assert(isequal(s, [4 4]) && isequal([d.statement.ExecutionCount], [2 1 1 1]), ...
       'les sections d''un script');
assert(isequal(coverageSummary(format.Result, 'function'), [0 0]), 'un script sans fonction');

%% ------------------- l'union de deux mesures
mesures = cell(1, 2);
for k = 1:2
    format = CoverageResult;
    l = testrunner("minimal");
    addPlugin(l, CodeCoveragePlugin.forFile(solveur, Producing=format))
    suite = testsuite('SolverTest');
    run(l, suite(2 * k - 1));
    mesures{k} = format.Result;
end
[s, d] = coverageSummary(mesures{1} + mesures{2}, 'statement');
assert(isequal(s, [4 4]) && isequal([d.statement.ExecutionCount], [2 1 1 1]), 'r1 + r2');
assert(numel(mesures{1} + matlab.coverage.Result.empty(1, 0)) == 1, 'avec rien');

%% ------------------- Cobertura
nom = fullfile(bac, 'dans', 'couverture.xml');
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFolder({source}, IncludingSubfolders=true, ...
                                          Producing=CoberturaFormat(nom)))
run(l, testsuite('SolverTest'));
x = fileread(nom);
lu = xmlread(nom);
assert(strcmp(lu.Name, 'coverage') && strcmp(lu.Attributes.lines_covered, '4'), ...
       'un XML qui se relit');
assert(contains(x, 'filename="+mesure/+dedans/fond.m"') && ...
       contains(x, '<package name="+mesure.+dedans"'), 'les chemins partent de la source');
assert(contains(x, ['<class name="quadraticSolver" filename="quadraticSolver.m" ' ...
                    'line-rate="1"']) && ...
       contains(x, '<line number="5" hits="3" branch="false"/>') && ...
       contains(x, '<method name="get.Double" signature="()" line-rate="0"'), 'les passages');

% Une ligne va à la fonction la plus intérieure qui la contient : celles qui
% suivent une imbriquée sont à son hôte.
milieu = fullfile(bac, 'milieuEssai.m');
f = fopen(milieu, 'w');
fprintf(f, '%s\n', 'function r = milieuEssai()', 'r = 1;', '    function dedans()', ...
        '        r = 2;', '    end', 'r = 3;', 'end', '', 'function autre()', 'disp(1)', 'end');
fclose(f);
m = matlibre_couverture('debut', {milieu, fullfile(bac, '..', depuis(bac), 'milieuEssai.m')});
lu = matlibre_couverture('fin', m);
assert(isscalar(lu), 'un fichier sous deux noms ne compte qu''une fois');
x = matlab.unittest.internal.cobertura(matlab.coverage.Result(lu{1}));
methodes = regexp(x, '<method name="(\w+)".*?</method>', 'match');
numeros = cellfun(@(t) strjoin(regexp(t, '(?<=number=")\d+', 'match'), ' '), methodes, ...
                  'UniformOutput', false);
assert(isequal(numeros, {'2 6', '4', '10'}), 'à sa fonction : %s', strjoin(numeros, ', '));

%% ------------------- un fichier sans fonction
script = fullfile(bac, 'scriptEssai.m');
f = fopen(script, 'w');
fprintf(f, 'x = 1;\n');
fclose(f);
lu = matlibre_couverture('fin', matlibre_couverture('debut', {script}));
[t, d] = coverageSummary(matlab.coverage.Result(lu{1}), "function");
assert(isequal(t, [0 0]) && isempty(d.function) && isfield(d.function, 'Name'), 'rien à décrire');

%% ------------------- le rapport HTML, et plusieurs formats
dossier = fullfile(bac, 'rapport');
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFile({solveur, fullfile(source, 'cheminsEssai.m')}, ...
    Producing=[CoverageReport(dossier, MainFile="main.html"), format]))
texte = evalc('run(l, testsuite(''SolverTest''));');
page = fullfile(dossier, 'main.html');
assert(contains(texte, 'MATLAB code coverage report has been saved to:') && ...
       contains(texte, page), 'où il s''écrit');
x = fileread(page);
assert(contains(x, '<td><a href="files/file1.html">quadraticSolver.m</a></td><td>100%</td>') && ...
       contains(x, 'cheminsEssai.m</a></td><td>0%</td>'), 'le tableau');
x = fileread(fullfile(dossier, 'files', 'file1.html'));
assert(contains(x, ['<tr id="L7"><td></td><td>7</td><td>        <span class="hit">' ...
                    '&quot;Coefficients must be numeric.&quot;)</span></td></tr>']) && ...
       contains(x, '<tr id="L5"><td>3</td>'), 'la source');
x = fileread(fullfile(dossier, 'files', 'file2.html'));
assert(contains(x, '<li><a href="#L53">oubliee</a></li>') && ...
       contains(x, ['<td>    <span class="miss">texte = ''é😀''</span>; ' ...
                    '<span class="miss">r = r + 0 * numel(texte)</span>;</td>']), ...
       'ce qui manque, accents compris');
assert(isequal(coverageSummary(format.Result, 'statement'), [4 4; 0 37]), 'deux formats');
evalc('generateHTMLReport(format.Result(1), fullfile(bac, ''autre''))');
generateCoberturaReport(format.Result(1), fullfile(bac, 'autre.xml'))
assert(isfile(fullfile(bac, 'autre', 'index.html')) && isfile(fullfile(bac, 'autre.xml')), ...
       'les rapports d''un résultat');

%% ------------------- runtests
texte = evalc('[r, c] = runtests("SolverTest", ReportCoverageFor=[string(solveur) source]);');
assert(numel(r) == 3 && numel(c) == 6 && ...
       isequal(coverageSummary(c(1), "statement"), [4 4]), 'ReportCoverageFor');
page = strtrim(extractAfter(texte, 'MATLAB code coverage report has been saved to:'));
assert(isfile(page), 'et son rapport');
rmdir(fileparts(page), 's')
evalc('[~, c] = runtests("SolverTest");');
assert(isempty(c) && isa(c, 'matlab.coverage.Result'), 'sans couverture');

%% ------------------- un arrêt, un fichier abîmé, les erreurs
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFile(solveur, Producing=format))
try
    run(l, testsuite('FataleMesureEssai'));
    error('essai:rien', 'une assertion fatale doit remonter');
catch err
    assert(strcmp(err.identifier, 'MatLibre:unittest:fatale'), err.message);
end
assert(isequal(coverageSummary(format.Result, 'statement'), [3 4]), 'malgré l''arrêt');
abime = fullfile(bac, 'abimeEssai.m');
fid = fopen(abime, 'w');
fprintf(fid, 'function r = abimeEssai()\nr = (1;\nend\n');
fclose(fid);
format = CoverageResult;
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFile({abime, solveur}, Producing=format))
lastwarn('');
evalc('run(l, testsuite(''SolverTest''));');
[~, id] = lastwarn;
assert(strcmp(id, 'MatLibre:unittest:couverture') && isscalar(format.Result), ...
       'un fichier qui ne s''analyse pas');
l = testrunner("minimal");
addPlugin(l, CodeCoveragePlugin.forFile(solveur, Producing=CoverageResult))
addPlugin(l, CodeCoveragePlugin.forFolder(source, Producing=CoverageResult))
fautes = {@() run(l, testsuite('SolverTest')), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile('nullePart.m'), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile({}), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile(nom), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFolder('nullePart'), 'MatLibre:unittest:dossierAbsent'
          @() CodeCoveragePlugin.forNamespace('nulle.part'), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile(solveur, MetricLevel="mcdc"), ...
              'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile(solveur, Producing=3), 'MatLibre:unittest:couverture'
          @() CodeCoveragePlugin.forFile(solveur, IncludingSubfolders=true), ...
              'MATLAB:InputParser:UnmatchedParameter'
          @() coverageSummary(format.Result, 'decision'), 'MatLibre:coverage:type'
          @() coverageSummary(format.Result, 3), 'MatLibre:coverage:type'
          @() CoberturaFormat(''), 'MatLibre:unittest:fichier'};
for k = 1:size(fautes, 1)
    id = '';
    try
        fautes{k, 1}();
    catch err
        id = err.identifier;
    end
    assert(strcmp(id, fautes{k, 2}), 'faute %d : « %s »', k, id);
end

rmdir(bac, 's')
rmpath(ici, source)
disp('test_couverture_tests : tout est bon');

function nom = depuis(dossier)
    [~, nom, suite] = fileparts(dossier);
    nom = [nom, suite];
end
