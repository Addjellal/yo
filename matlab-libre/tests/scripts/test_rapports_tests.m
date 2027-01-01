%% test_rapports_tests : les rapports PDF et Word de matlab.unittest (E71)
% Les fichiers ont aussi été ouverts par poppler, pypdf, qpdf, python-docx et
% LibreOffice ; ici, MatLibre relit lui-même ce qui fait qu'ils s'ouvrent.
disp('--- rapports PDF et Word des tests ---');
import matlab.unittest.plugins.TestReportPlugin
ici = fileparts(mfilename('fullpath'));
greffons = fullfile(ici, 'unittest', 'greffons');
addpath(greffons);
bac = tempname;
mkdir(bac)
avertit = warning('off', 'essai:attention');
suite = testsuite('ExempleGreffonEssai');

%% ------------------- le greffon, en PDF
nom = fullfile(bac, 'sous', 'un.pdf');
l = testrunner('minimal');
p = TestReportPlugin.producingPDF(nom, Title="Essai (1) \ α ≤ 日 😀", ...
                                  IncludingCommandWindowText=true, LoggingLevel=3);
addPlugin(l, p)
addPlugin(l, matlab.unittest.plugins.LoggingPlugin.withVerbosity(1))
texte = evalc('r = run(l, suite);');
assert(isa(p, 'matlab.unittest.plugins.testreport.PDFTestReportPlugin') && ...
       strcmp(p.PageOrientation, 'portrait') && p.IncludeCommandWindowText && ...
       p.LoggingLevel == 3 && ~p.IncludePassingDiagnostics, 'les propriétés');
assert(contains(texte, sprintf(['Generating test report. Please wait.\n' ...
    '    Preparing content for the test report.\n' ...
    '    Adding content to the test report.\n    Writing test report to file.\n' ...
    'Test report has been saved to:\n %s\n'], nom)), 'ce que dit le rapport');
d = lireOctets(nom);
verifierPDF(d);
assert(contains(d, '/MediaBox [0 0 595.28 841.89]'), 'du A4');
assert(contains(d, '(Verification failed in ExempleGreffonEssai/testOne.)') && ...
       contains(d, '(Command Window Output)') && contains(d, '(3)') && ...
       contains(d, '(Failed)') && contains(d, '(Page 1 of '), 'le contenu');
assert(~contains(d, 'Verification passed'), 'ce qui passe ne se montre pas');
assert(contains(d, '(Essai \0501\051 \134 )') && contains(d, '( U+65E5 U+1F600)') && ...
       contains(d, '/F4 20 Tf'), 'parenthèses, Symbol, et un caractère sans police');
assert(contains(d, ['/Title <FEFF' sprintf('%04X', double('Essai (1) \ α ≤ 日 😀')) '>']), ...
       'le titre du document est en Unicode');
assert(contains(d, '/Subtype /Link') && contains(d, '/Outlines 8 0 R'), 'liens et plan');

%% ------------------- le greffon, pour Word
nom = fullfile(bac, 'un.docx');
l = testrunner('minimal');
p = TestReportPlugin.producingDOCX(nom, PageOrientation="landscape", Title="Essai <1> 日", ...
                                   IncludingPassingDiagnostics=true);
addPlugin(l, p)
evalc('r = run(l, suite);');
assert(isa(p, 'matlab.unittest.plugins.testreport.DOCXTestReportPlugin') && ...
       strcmp(p.PageOrientation, 'landscape'), 'les propriétés');
x = lireDocx(nom, bac);
assert(contains(x.document, 'w:w="16838" w:h="11906" w:orient="landscape"'), 'en largeur');
assert(contains(x.document, 'Essai &lt;1&gt; 日') && contains(x.core, 'Essai &lt;1&gt; 日'), ...
       'le titre');
assert(contains(x.document, 'Verification failed in ExempleGreffonEssai/testOne.') && ...
       contains(x.document, 'passed in ExempleGreffonEssai/testThree') && ...
       ~contains(x.document, 'Command Window Output'), 'le contenu');
assert(numel(strfind(x.document, '<w:pStyle w:val="Heading2"/>')) == numel(suite), ...
       'un titre par test');
assert(contains(x.document, '<w:hyperlink w:anchor="file1">') && ...
       contains(x.document, '<w:bookmarkStart w:id="1" w:name="file1"/>'), 'un lien');

%% ------------------- depuis des résultats
evalc('r = run(testrunner, suite);');
enPDF = @(r, varargin) generatePDFReport(r, varargin{:});
pourWord = @(r, varargin) generateDOCXReport(r, varargin{:});
for genre = {{'.pdf', enPDF, '/MediaBox [0 0 841.89 595.28]'}, ...
             {'.docx', pourWord, 'w:orient="landscape"'}}
    [extension, ecrire, large] = genre{1}{:};
    nom = fullfile(bac, ['deux' extension]);
    for passe = 1:2   % le second remplace le premier
        evalc('ecrire(r, nom, PageOrientation="landscape", Title="Mon titre")');
    end
    d = contenuDe(nom, bac);
    assert(contains(d, large) && contains(d, 'Mon titre') && ...
           contains(d, 'Error using ExempleGreffonEssai/testFive '), 'generate%sReport', extension);
    texte = evalc('ecrire(r)');
    temporaire = strtrim(extractAfter(texte, 'saved to:'));
    assert(endsWith(temporaire, extension) && isfile(temporaire), 'un fichier temporaire');
    delete(temporaire)
    evalc('ecrire(r([]), nom)');
    assert(contains(contenuDe(nom, bac), '0 tests'), 'aucun résultat');
    assertError(@() ecrire(r, fullfile(bac, 'x.txt')), 'MatLibre:unittest:extension');
    assertError(@() ecrire(r, 5), 'MatLibre:unittest:fichier');
    assertError(@() ecrire(r, PageOrientation="biais"), 'MatLibre:unittest:orientation');
end
assertError(@() TestReportPlugin.producingPDF('x.docx'), 'MatLibre:unittest:extension');
assertError(@() TestReportPlugin.producingDOCX('x.pdf'), 'MatLibre:unittest:extension');

%% ------------------- beaucoup de tests, des noms et des lignes longs
long = repmat('UnNomDeClasseVraimentTresLong_', 1, 12);
trace = [repmat('m', 1, 700) newline char([9 7 127 55357]) 'fin'];
details = struct('DiagnosticRecord', struct('Report', trace));
grand = repmat(matlab.unittest.TestResult([long '/' long], true, false, 1, details), 1, 40);
nom = fullfile(bac, 'grand.pdf');
evalc('generatePDFReport(grand, nom)');
d = lireOctets(nom);
verifierPDF(d);
assert(sum(d == 'm') > 40 * 700, 'rien ne se perd');
cadres = regexp(d, '1 0 0 1 (\S+) (\S+) Tm', 'tokens');
places = cellfun(@str2double, vertcat(cadres{:}));
assert(all(places(:, 1) >= 49.9 & places(:, 1) < 545.3) && ...
       all(places(:, 2) > 20 & places(:, 2) < 800), 'tout est dans la page');
nom = fullfile(bac, 'grand.docx');
evalc('generateDOCXReport(grand, nom)');
x = lireDocx(nom, bac);
assert(~any(ismember(double(x.document), [0:8 11 12 14:31])), 'un XML valide');
m = matlab.unittest.internal.metriquesPDF;
assert(m.Largeurs(1, 'A' + 1) == 667 && m.Largeurs(2, 'A' + 1) == 722 && ...
       m.Code(8364 + 1) == 128, 'les métriques d''Adobe');

%% ------------------- en parallèle, et après une assertion fatale
if ~isempty(gcp('nocreate')), delete(gcp), end
parpool(2);
nom = fullfile(bac, 'parallele.pdf');
l = testrunner('minimal');
addPlugin(l, TestReportPlugin.producingPDF(nom))
evalc('runInParallel(l, suite);');
d = lireOctets(nom);
verifierPDF(d);
assert(contains(d, 'Values must be equal.'), 'les diagnostics des ouvriers');
delete(gcp)
nom = fullfile(bac, 'fatal.docx');
l = testrunner('minimal');
addPlugin(l, TestReportPlugin.producingDOCX(nom))
fatale = testsuite(fullfile(ici, 'unittest', 'fixations', 'FataleClasseEssai.m'));
arrete = false;
try
    evalc('run(l, fatale);');
catch e
    arrete = strcmp(e.identifier, 'MatLibre:unittest:fatale');
end
assert(arrete, 'l''assertion fatale remonte');
assert(isfile(nom), 'le rapport s''écrit quand même');

warning(avertit)
rmpath(greffons);
rmdir(bac, 's')
disp('test_rapports_tests : tout est bon');

function d = contenuDe(nom, bac)
    if endsWith(nom, '.pdf')
        d = lireOctets(nom);
        verifierPDF(d);
    else
        x = lireDocx(nom, bac);
        d = [x.document x.core];
    end
end

function d = lireOctets(nom)
    f = fopen(nom, 'r');
    d = char(reshape(fread(f, Inf, 'uint8'), 1, []));
    fclose(f);
end

function verifierPDF(d)
% La table des objets mène à chacun d'eux, et la page à son contenu.
    assert(startsWith(d, '%PDF-1.4') && endsWith(d, sprintf('%%%%EOF\n')), 'un PDF');
    table = str2double(regexp(d, 'startxref\n(\d+)\n', 'tokens', 'once'));
    assert(startsWith(d(table + 1:end), 'xref'), 'startxref');
    places = cellfun(@(c) str2double(c{1}), ...
                     regexp(d(table + 1:end), '(\d{10}) 00000 n', 'tokens'));
    for k = 1:numel(places)
        assert(startsWith(d(places(k) + 1:end), sprintf('%d 0 obj', k)), 'l''objet %d', k);
    end
    [debuts, longueurs] = regexp(d, '/Length (\d+) >>\nstream\n', 'end', 'tokens');
    for k = 1:numel(debuts)
        fin = debuts(k) + str2double(longueurs{k}{1});
        assert(startsWith(d(fin + 1:end), sprintf('\nendstream')), 'la longueur d''une page');
    end
    nombre = str2double(regexp(d, '/Count (\d+) /Kids', 'tokens', 'once'));
    assert(nombre == numel(debuts) && nombre > 0, 'le nombre de pages');
end

function x = lireDocx(nom, bac)
    dossier = fullfile(bac, 'deplie');
    if isfolder(dossier), rmdir(dossier, 's'), end
    unzip(nom, dossier);
    assert(isfile(fullfile(dossier, '[Content_Types].xml')) && ...
           isfile(fullfile(dossier, '_rels', '.rels')) && ...
           isfile(fullfile(dossier, 'word', '_rels', 'document.xml.rels')), 'les parties');
    x = struct('document', fileread(fullfile(dossier, 'word', 'document.xml')), ...
               'core', fileread(fullfile(dossier, 'docProps', 'core.xml')));
    for partie = {'document', 'styles', 'settings', 'footer1'}
        xmlread(fullfile(dossier, 'word', [partie{1} '.xml']));
    end
end
