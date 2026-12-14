classdef (Abstract) TestCase < handle
%TESTCASE Classe de base des tests écrits en classes (matlab.unittest).
%   Une classe de test dérive de matlab.unittest.TestCase ; ses méthodes
%   des blocs « methods (Test) » sont les tests, celles de « methods
%   (TestMethodSetup) » et « (TestMethodTeardown) » encadrent chacun
%   d'eux, celles de « (TestClassSetup) » et « (TestClassTeardown) »
%   encadrent la classe entière. Chaque test reçoit sa copie de l'objet
%   tel que l'a laissé TestClassSetup.
%
%   Les qualifications vérifient : verifyX note l'échec et le test
%   continue ; assertX l'arrête (échec et test incomplet) ; assumeX le
%   filtre (incomplet) ; fatalAssertX abandonne toute la session. X est
%   True, False, Equal (AbsTol=, RelTol=), NotEqual, ReturnsTrue, Fail,
%   Error, Warning, WarningFree, GreaterThan, GreaterThanOrEqual, LessThan,
%   LessThanOrEqual, Empty, NotEmpty, Size, Length, NumElements, Class,
%   InstanceOf, Substring ou Matches ; un dernier argument facultatif est
%   le diagnostic du test.
%
%   TC.addTeardown(F, ARGS...) range F(ARGS...) pour la fin du test (ou de
%   la classe, appelé dans TestClassSetup) ; les rangements passent dans
%   l'ordre inverse. RESULTATS = TC.run lance les tests de la classe de TC,
%   RUN(TC, 'methode') un seul. Hors de runtests,
%   TC = matlab.unittest.TestCase.forInteractiveUse, ou un objet de la
%   classe de test construit à la main, écrit « Verification passed. » ou
%   le diagnostic de l'échec.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.verifyEqual(1 + 1, 2)            % Verification passed.
%
%   Voir aussi RUNTESTS, TESTSUITE, MATLAB.UNITTEST.TESTRESULT.
    properties (Hidden, Access = private)
        CadreInteractif = true
        CadreNomTest = ''
        CadreEchoue = false
        CadreIncomplet = false
        CadreRaisons = {}
        CadreBlocs = {}
        CadreDemontages = {}
    end
    methods (Static)
        function testCase = forInteractiveUse(classe)
            if nargin == 0
                testCase = matlab.unittest.internal.TestCaseInteractif();
                return;
            end
            if isstruct(classe) && isfield(classe, 'Name')
                classe = classe.Name;
            end
            testCase = feval(char(classe));
        end
    end
    methods (Sealed)
        function resultats = run(testCase, methode)
            suite = matlab.unittest.TestSuite.fromClass(class(testCase));
            if nargin > 1
                garder = false(1, numel(suite));
                for k = 1:numel(suite)
                    garder(k) = strcmp(suite(k).ProcedureName, char(methode));
                end
                if ~any(garder)
                    error('MatLibre:unittest:methodeInconnue', ...
                          'The class ''%s'' has no Test method named ''%s''.', ...
                          class(testCase), char(methode));
                end
                suite = suite(garder);
            end
            resultats = matlab.unittest.TestCase.executerSuite(suite);
        end
        function addTeardown(testCase, fonction, varargin)
            testCase.CadreDemontages{end + 1} = {fonction, varargin};
        end
        % --- verify
        function verifyTrue(testCase, varargin)
            qualifier(testCase, 'verifyTrue', varargin, 0);
        end
        function verifyFalse(testCase, varargin)
            qualifier(testCase, 'verifyFalse', varargin, 0);
        end
        function verifyEqual(testCase, varargin)
            qualifier(testCase, 'verifyEqual', varargin, 0);
        end
        function verifyNotEqual(testCase, varargin)
            qualifier(testCase, 'verifyNotEqual', varargin, 0);
        end
        function verifyReturnsTrue(testCase, varargin)
            qualifier(testCase, 'verifyReturnsTrue', varargin, 0);
        end
        function verifyFail(testCase, varargin)
            qualifier(testCase, 'verifyFail', varargin, 0);
        end
        function varargout = verifyError(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'verifyError', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'verifyError', ...
                                                   varargin, nargout);
            end
        end
        function varargout = verifyWarning(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'verifyWarning', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'verifyWarning', ...
                                                   varargin, nargout);
            end
        end
        function varargout = verifyWarningFree(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'verifyWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'verifyWarningFree', ...
                                                   varargin, nargout);
            end
        end
        function verifyGreaterThan(testCase, varargin)
            qualifier(testCase, 'verifyGreaterThan', varargin, 0);
        end
        function verifyGreaterThanOrEqual(testCase, varargin)
            qualifier(testCase, 'verifyGreaterThanOrEqual', varargin, 0);
        end
        function verifyLessThan(testCase, varargin)
            qualifier(testCase, 'verifyLessThan', varargin, 0);
        end
        function verifyLessThanOrEqual(testCase, varargin)
            qualifier(testCase, 'verifyLessThanOrEqual', varargin, 0);
        end
        function verifyEmpty(testCase, varargin)
            qualifier(testCase, 'verifyEmpty', varargin, 0);
        end
        function verifyNotEmpty(testCase, varargin)
            qualifier(testCase, 'verifyNotEmpty', varargin, 0);
        end
        function verifySize(testCase, varargin)
            qualifier(testCase, 'verifySize', varargin, 0);
        end
        function verifyLength(testCase, varargin)
            qualifier(testCase, 'verifyLength', varargin, 0);
        end
        function verifyNumElements(testCase, varargin)
            qualifier(testCase, 'verifyNumElements', varargin, 0);
        end
        function verifyClass(testCase, varargin)
            qualifier(testCase, 'verifyClass', varargin, 0);
        end
        function verifyInstanceOf(testCase, varargin)
            qualifier(testCase, 'verifyInstanceOf', varargin, 0);
        end
        function verifySubstring(testCase, varargin)
            qualifier(testCase, 'verifySubstring', varargin, 0);
        end
        function verifyMatches(testCase, varargin)
            qualifier(testCase, 'verifyMatches', varargin, 0);
        end
        % --- assert
        function assertTrue(testCase, varargin)
            qualifier(testCase, 'assertTrue', varargin, 0);
        end
        function assertFalse(testCase, varargin)
            qualifier(testCase, 'assertFalse', varargin, 0);
        end
        function assertEqual(testCase, varargin)
            qualifier(testCase, 'assertEqual', varargin, 0);
        end
        function assertNotEqual(testCase, varargin)
            qualifier(testCase, 'assertNotEqual', varargin, 0);
        end
        function assertReturnsTrue(testCase, varargin)
            qualifier(testCase, 'assertReturnsTrue', varargin, 0);
        end
        function assertFail(testCase, varargin)
            qualifier(testCase, 'assertFail', varargin, 0);
        end
        function varargout = assertError(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assertError', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assertError', ...
                                                   varargin, nargout);
            end
        end
        function varargout = assertWarning(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assertWarning', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assertWarning', ...
                                                   varargin, nargout);
            end
        end
        function varargout = assertWarningFree(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assertWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assertWarningFree', ...
                                                   varargin, nargout);
            end
        end
        function assertGreaterThan(testCase, varargin)
            qualifier(testCase, 'assertGreaterThan', varargin, 0);
        end
        function assertGreaterThanOrEqual(testCase, varargin)
            qualifier(testCase, 'assertGreaterThanOrEqual', varargin, 0);
        end
        function assertLessThan(testCase, varargin)
            qualifier(testCase, 'assertLessThan', varargin, 0);
        end
        function assertLessThanOrEqual(testCase, varargin)
            qualifier(testCase, 'assertLessThanOrEqual', varargin, 0);
        end
        function assertEmpty(testCase, varargin)
            qualifier(testCase, 'assertEmpty', varargin, 0);
        end
        function assertNotEmpty(testCase, varargin)
            qualifier(testCase, 'assertNotEmpty', varargin, 0);
        end
        function assertSize(testCase, varargin)
            qualifier(testCase, 'assertSize', varargin, 0);
        end
        function assertLength(testCase, varargin)
            qualifier(testCase, 'assertLength', varargin, 0);
        end
        function assertNumElements(testCase, varargin)
            qualifier(testCase, 'assertNumElements', varargin, 0);
        end
        function assertClass(testCase, varargin)
            qualifier(testCase, 'assertClass', varargin, 0);
        end
        function assertInstanceOf(testCase, varargin)
            qualifier(testCase, 'assertInstanceOf', varargin, 0);
        end
        function assertSubstring(testCase, varargin)
            qualifier(testCase, 'assertSubstring', varargin, 0);
        end
        function assertMatches(testCase, varargin)
            qualifier(testCase, 'assertMatches', varargin, 0);
        end
        % --- assume
        function assumeTrue(testCase, varargin)
            qualifier(testCase, 'assumeTrue', varargin, 0);
        end
        function assumeFalse(testCase, varargin)
            qualifier(testCase, 'assumeFalse', varargin, 0);
        end
        function assumeEqual(testCase, varargin)
            qualifier(testCase, 'assumeEqual', varargin, 0);
        end
        function assumeNotEqual(testCase, varargin)
            qualifier(testCase, 'assumeNotEqual', varargin, 0);
        end
        function assumeReturnsTrue(testCase, varargin)
            qualifier(testCase, 'assumeReturnsTrue', varargin, 0);
        end
        function assumeFail(testCase, varargin)
            qualifier(testCase, 'assumeFail', varargin, 0);
        end
        function varargout = assumeError(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assumeError', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assumeError', ...
                                                   varargin, nargout);
            end
        end
        function varargout = assumeWarning(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assumeWarning', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assumeWarning', ...
                                                   varargin, nargout);
            end
        end
        function varargout = assumeWarningFree(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'assumeWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'assumeWarningFree', ...
                                                   varargin, nargout);
            end
        end
        function assumeGreaterThan(testCase, varargin)
            qualifier(testCase, 'assumeGreaterThan', varargin, 0);
        end
        function assumeGreaterThanOrEqual(testCase, varargin)
            qualifier(testCase, 'assumeGreaterThanOrEqual', varargin, 0);
        end
        function assumeLessThan(testCase, varargin)
            qualifier(testCase, 'assumeLessThan', varargin, 0);
        end
        function assumeLessThanOrEqual(testCase, varargin)
            qualifier(testCase, 'assumeLessThanOrEqual', varargin, 0);
        end
        function assumeEmpty(testCase, varargin)
            qualifier(testCase, 'assumeEmpty', varargin, 0);
        end
        function assumeNotEmpty(testCase, varargin)
            qualifier(testCase, 'assumeNotEmpty', varargin, 0);
        end
        function assumeSize(testCase, varargin)
            qualifier(testCase, 'assumeSize', varargin, 0);
        end
        function assumeLength(testCase, varargin)
            qualifier(testCase, 'assumeLength', varargin, 0);
        end
        function assumeNumElements(testCase, varargin)
            qualifier(testCase, 'assumeNumElements', varargin, 0);
        end
        function assumeClass(testCase, varargin)
            qualifier(testCase, 'assumeClass', varargin, 0);
        end
        function assumeInstanceOf(testCase, varargin)
            qualifier(testCase, 'assumeInstanceOf', varargin, 0);
        end
        function assumeSubstring(testCase, varargin)
            qualifier(testCase, 'assumeSubstring', varargin, 0);
        end
        function assumeMatches(testCase, varargin)
            qualifier(testCase, 'assumeMatches', varargin, 0);
        end
        % --- fatalAssert
        function fatalAssertTrue(testCase, varargin)
            qualifier(testCase, 'fatalAssertTrue', varargin, 0);
        end
        function fatalAssertFalse(testCase, varargin)
            qualifier(testCase, 'fatalAssertFalse', varargin, 0);
        end
        function fatalAssertEqual(testCase, varargin)
            qualifier(testCase, 'fatalAssertEqual', varargin, 0);
        end
        function fatalAssertNotEqual(testCase, varargin)
            qualifier(testCase, 'fatalAssertNotEqual', varargin, 0);
        end
        function fatalAssertReturnsTrue(testCase, varargin)
            qualifier(testCase, 'fatalAssertReturnsTrue', varargin, 0);
        end
        function fatalAssertFail(testCase, varargin)
            qualifier(testCase, 'fatalAssertFail', varargin, 0);
        end
        function varargout = fatalAssertError(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'fatalAssertError', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'fatalAssertError', ...
                                                   varargin, nargout);
            end
        end
        function varargout = fatalAssertWarning(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'fatalAssertWarning', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'fatalAssertWarning', ...
                                                   varargin, nargout);
            end
        end
        function varargout = fatalAssertWarningFree(testCase, varargin)
            if nargout == 0
                qualifier(testCase, 'fatalAssertWarningFree', varargin, 0);
            else
                [varargout{1:nargout}] = qualifier(testCase, 'fatalAssertWarningFree', ...
                                                   varargin, nargout);
            end
        end
        function fatalAssertGreaterThan(testCase, varargin)
            qualifier(testCase, 'fatalAssertGreaterThan', varargin, 0);
        end
        function fatalAssertGreaterThanOrEqual(testCase, varargin)
            qualifier(testCase, 'fatalAssertGreaterThanOrEqual', varargin, 0);
        end
        function fatalAssertLessThan(testCase, varargin)
            qualifier(testCase, 'fatalAssertLessThan', varargin, 0);
        end
        function fatalAssertLessThanOrEqual(testCase, varargin)
            qualifier(testCase, 'fatalAssertLessThanOrEqual', varargin, 0);
        end
        function fatalAssertEmpty(testCase, varargin)
            qualifier(testCase, 'fatalAssertEmpty', varargin, 0);
        end
        function fatalAssertNotEmpty(testCase, varargin)
            qualifier(testCase, 'fatalAssertNotEmpty', varargin, 0);
        end
        function fatalAssertSize(testCase, varargin)
            qualifier(testCase, 'fatalAssertSize', varargin, 0);
        end
        function fatalAssertLength(testCase, varargin)
            qualifier(testCase, 'fatalAssertLength', varargin, 0);
        end
        function fatalAssertNumElements(testCase, varargin)
            qualifier(testCase, 'fatalAssertNumElements', varargin, 0);
        end
        function fatalAssertClass(testCase, varargin)
            qualifier(testCase, 'fatalAssertClass', varargin, 0);
        end
        function fatalAssertInstanceOf(testCase, varargin)
            qualifier(testCase, 'fatalAssertInstanceOf', varargin, 0);
        end
        function fatalAssertSubstring(testCase, varargin)
            qualifier(testCase, 'fatalAssertSubstring', varargin, 0);
        end
        function fatalAssertMatches(testCase, varargin)
            qualifier(testCase, 'fatalAssertMatches', varargin, 0);
        end
    end
    methods (Static, Hidden)
        function resultats = executerSuite(suite)
            % Le lanceur : les tests de la suite, groupés par classe (ou par
            % script), puis le résumé des échecs.
            resultats = matlab.unittest.TestResult.empty(1, 0);
            resume = cell(0, 4);
            n = numel(suite);
            k = 1;
            while k <= n
                j = k;
                while j < n && strcmp(cleDeGroupe(suite(j + 1)), cleDeGroupe(suite(k)))
                    j = j + 1;
                end
                [r, lignes] = executerGroupe(suite(k:j));
                resultats = [resultats, r]; %#ok<AGROW>
                resume = [resume; lignes]; %#ok<AGROW>
                k = j + 1;
            end
            if ~isempty(resume)
                afficherResume(resume);
            end
        end
    end
end

% ------------------------------------------------------------ le lanceur

function [resultats, resume] = executerGroupe(suite)
% Le temps d'un groupe, son dossier est le dossier courant et figure au
% chemin (« changes the current folder to the folder that defines the test
% content and adds it to the path ») ; l'un et l'autre sont rétablis après.
    dossier = suite(1).BaseFolder;
    avant = pwd;
    ajoute = false;
    if ~isempty(dossier) && isfolder(dossier)
        ajoute = ~any(strcmp(strsplit(path, pathsep), dossier));
        if ajoute
            addpath(dossier);
        end
        cd(dossier);
    end
    retablir = onCleanup(@() retablirDossier(avant, dossier, ajoute)); %#ok<NASGU>
    if isempty(suite(1).TestClass)
        [resultats, resume] = executerScript(suite);
    else
        [resultats, resume] = executerClasse(suite);
    end
end

function retablirDossier(avant, dossier, ajoute)
    cd(avant);
    if ajoute
        rmpath(dossier);
    end
end

function cle = cleDeGroupe(t)
    if isempty(t.TestClass)
        cle = ['script:' t.Fichier];
    else
        cle = t.TestClass;
    end
end

function [resultats, resume] = executerClasse(suite)
    nomClasse = suite(1).TestClass;
    info = matlibre_methodesTest(nomClasse);
    fprintf('Running %s\n', nomClasse);
    resultats = matlab.unittest.TestResult.empty(1, 0);
    resume = cell(0, 4);
    ouverte = false;
    % L'objet de la classe, et sa mise en place : chaque test en reçoit une
    % copie.
    modele = [];
    arret = false;
    try
        modele = feval(nomClasse);
    catch err
        arret = true;
        erreurConstruction = err;
    end
    if ~arret
        modele.CadreInteractif = false;
        modele.CadreNomTest = nomClasse;
        try
            arret = ~executerMethodes(modele, info.TestClassSetup, false);
        catch err
            % Une assertion fatale dans la mise en place de la classe : son
            % diagnostic s'écrit, la classe se range, puis la session
            % s'arrête.
            abandonnerClasse(err, modele, info, ouverte, 0);
        end
        ouverte = imprimerBlocs(modele.CadreBlocs, ouverte);
        modele.CadreBlocs = {};
    end
    for i = 1:numel(suite)
        t = suite(i);
        debut = tic;
        if isempty(modele)
            echoue = true;
            incomplet = true;
            raisons = {'Errored.'};
            blocs = blocErreur(t.Name, erreurConstruction);
        elseif arret
            echoue = modele.CadreEchoue;
            incomplet = true;
            raisons = modele.CadreRaisons;
            blocs = {};
        else
            tc = matlibre_copierObjet(modele);
            tc.CadreNomTest = t.Name;
            tc.CadreBlocs = {};
            tc.CadreDemontages = {};
            % L'étape atteinte : une assertion fatale ne refait pas un
            % rangement déjà passé.
            etape = 0;
            try
                if executerMethodes(tc, info.TestMethodSetup, false)
                    executerMethodes(tc, {t.ProcedureName}, false);
                end
                etape = 1;
                executerMethodes(tc, fliplr(info.TestMethodTeardown), true);
                etape = 2;
                demonter(tc);
            catch err
                % Une assertion fatale abandonne la session ; on range tout de
                % même ce qui peut l'être et l'on écrit les diagnostics notés.
                abandonner(err, tc, modele, info, etape);
            end
            echoue = tc.CadreEchoue;
            incomplet = tc.CadreIncomplet;
            raisons = tc.CadreRaisons;
            blocs = tc.CadreBlocs;
        end
        duree = toc(debut);
        ouverte = imprimerBlocs(blocs, ouverte);
        fprintf('.');
        ouverte = true;
        resultats(end + 1) = matlab.unittest.TestResult(t.Name, echoue, incomplet, ...
                                                        duree); %#ok<AGROW>
        if echoue || incomplet
            resume(end + 1, :) = {t.Name, echoue, incomplet, raisons}; %#ok<AGROW>
        end
    end
    if ~isempty(modele)
        % Les rangements de la classe : un échec y fait échouer le résultat
        % du dernier test (« a failure condition either in a test or in
        % setting up and tearing down test fixtures »).
        modele.CadreNomTest = nomClasse;
        modele.CadreEchoue = false;
        modele.CadreIncomplet = false;
        modele.CadreRaisons = {};
        etape = 0;
        try
            executerMethodes(modele, fliplr(info.TestClassTeardown), true);
            etape = 1;
            demonter(modele);
        catch err
            abandonnerClasse(err, modele, info, ouverte, etape + 1);
        end
        ouverte = imprimerBlocs(modele.CadreBlocs, ouverte);
        if modele.CadreEchoue || modele.CadreIncomplet
            dernier = resultats(end);
            echoue = dernier.Failed || modele.CadreEchoue;
            incomplet = dernier.Incomplete || modele.CadreIncomplet;
            resultats(end) = matlab.unittest.TestResult(dernier.Name, echoue, incomplet, ...
                                                        dernier.Duration);
            raisons = modele.CadreRaisons;
            if ~isempty(resume) && strcmp(resume{end, 1}, dernier.Name)
                raisons = [resume{end, 4}, raisons];
                resume(end, :) = [];
            end
            resume(end + 1, :) = {dernier.Name, echoue, incomplet, raisons};
        end
    end
    if ouverte
        fprintf('\n');
    end
    fprintf('Done %s\n__________\n\n', nomClasse);
end

function abandonner(err, tc, modele, info, etape)
% Après une erreur qui n'est pas d'un test (l'assertion fatale) : les
% rangements du test que l'ETAPE atteinte n'a pas encore passés (0 : aucun,
% 1 : TestMethodTeardown commencé, 2 : addTeardown commencé), puis ceux de
% la classe ; les diagnostics notés s'écrivent, puis l'erreur remonte.
    if ~strcmp(err.identifier, 'MatLibre:unittest:fatale')
        rethrow(err);
    end
    if etape < 1
        try
            executerMethodes(tc, fliplr(info.TestMethodTeardown), true);
        catch
        end
    end
    if etape < 2
        try
            demonter(tc);
        catch
        end
    end
    imprimerBlocs(tc.CadreBlocs, true);
    abandonnerClasse(err, modele, info, true, 0);
end

function abandonnerClasse(err, modele, info, ouverte, etape)
% L'assertion fatale vue au niveau de la classe : ses diagnostics notés
% s'écrivent, les rangements de la classe que l'ETAPE n'a pas encore
% passés (0 : aucun, 1 : TestClassTeardown commencé, 2 : addTeardown
% commencé) passent, puis l'erreur remonte.
    if ~strcmp(err.identifier, 'MatLibre:unittest:fatale')
        imprimerBlocs(modele.CadreBlocs, ouverte);
        rethrow(err);
    end
    ouverte = imprimerBlocs(modele.CadreBlocs, ouverte);
    modele.CadreBlocs = {};
    if etape < 1
        try
            executerMethodes(modele, fliplr(info.TestClassTeardown), true);
        catch
        end
    end
    if etape < 2
        try
            demonter(modele);
        catch
        end
    end
    ouverte = imprimerBlocs(modele.CadreBlocs, ouverte);
    if ouverte
        fprintf('\n');
    end
    rethrow(err);
end

function [resultats, resume] = executerScript(suite)
% Un script de test : un test, qu'une erreur fait échouer. Il tourne dans
% son propre espace de travail, sous son nom.
    t = suite(1);
    fprintf('Running %s\n', t.Name);
    debut = tic;
    blocs = {};
    echoue = false;
    try
        matlibre_lancerScript(t.Fichier);
    catch err
        echoue = true;
        blocs = blocErreur(t.Name, err);
    end
    duree = toc(debut);
    imprimerBlocs(blocs, false);
    fprintf('.\nDone %s\n__________\n\n', t.Name);
    resultats = matlab.unittest.TestResult(t.Name, echoue, echoue, duree);
    resume = cell(0, 4);
    if echoue
        resume(1, :) = {t.Name, true, true, {'Errored.'}};
    end
end

function ok = executerMethodes(tc, noms, toutes)
% Appelle les méthodes NOMS de TC ; la première qui s'arrête (assertion,
% hypothèse, erreur) arrête les suivantes, sauf si TOUTES (les rangements).
    ok = true;
    fatale = [];
    for k = 1:numel(noms)
        try
            tc.(noms{k})();
        catch err
            ok = false;
            switch err.identifier
                case {'MatLibre:unittest:assertion', 'MatLibre:unittest:hypothese'}
                    % déjà noté par la qualification
                case 'MatLibre:unittest:fatale'
                    % Des rangements : les suivants passent quand même,
                    % puis l'assertion fatale remonte.
                    if ~toutes
                        rethrow(err);
                    end
                    if isempty(fatale)
                        fatale = err;
                    end
                otherwise
                    noterErreur(tc, err);
            end
            if ~toutes
                return;
            end
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end

function demonter(tc)
% Les rangements d'addTeardown, du dernier au premier.
    taches = tc.CadreDemontages;
    tc.CadreDemontages = {};
    fatale = [];
    for k = numel(taches):-1:1
        try
            taches{k}{1}(taches{k}{2}{:});
        catch err
            if strcmp(err.identifier, 'MatLibre:unittest:fatale')
                % Les rangements suivants passent, puis elle remonte.
                if isempty(fatale)
                    fatale = err;
                end
            elseif ~any(strcmp(err.identifier, {'MatLibre:unittest:assertion', ...
                                                 'MatLibre:unittest:hypothese'}))
                noterErreur(tc, err);
            end
        end
    end
    if ~isempty(fatale)
        rethrow(fatale);
    end
end

function noterErreur(tc, err)
    tc.CadreEchoue = true;
    tc.CadreIncomplet = true;
    noterRaison(tc, 'Errored.');
    tc.CadreBlocs = [tc.CadreBlocs, blocErreur(tc.CadreNomTest, err, class(tc))];
end

function noterRaison(tc, raison)
    if ~any(strcmp(tc.CadreRaisons, raison))
        tc.CadreRaisons{end + 1} = raison;
    end
end

function lignes = blocErreur(nom, err, classe)
% « Error occurred in ... » : l'identifiant et le rapport de l'erreur. Une
% méthode, sans fichier dans la pile, se nomme « Classe/methode » d'après
% la classe qui la définit.
    details = {};
    if ~isempty(err.stack)
        lieu = err.stack(1).name;
        if nargin > 2 && isempty(err.stack(1).file)
            trouve = matlibre_lieuMethode(classe, lieu);
            lieu = strrep(trouve{2}, '.', '/');
        end
        details{end + 1} = sprintf('Error using %s (line %d)', lieu, err.stack(1).line);
    end
    details = [details, strsplit(err.message, newline, 'CollapseDelimiters', false)];
    lignes = [{separateur(), ...
               sprintf('Error occurred in %s and it did not run to completion.', nom), ...
               '    ---------', '    Error ID:', '    ---------', ...
               ['    ''' err.identifier ''''], '    --------------', '    Error Details:', ...
               '    --------------'}, prefixer(details, '    '), {separateur()}];
end

function ouverte = imprimerBlocs(blocs, ouverte)
% Les diagnostics d'un test s'écrivent avant son point : on termine la
% ligne des points (ou l'on laisse une ligne vide sous « Running »).
    if isempty(blocs)
        return;
    end
    fprintf('\n');
    fprintf('%s\n', blocs{:});
    ouverte = false;
end

function afficherResume(resume)
% « Failure Summary » : une ligne par test en échec ou incomplet.
    largeurNom = max(cellfun(@numel, resume(:, 1))) + 2;
    largeurRaison = 0;
    for k = 1:size(resume, 1)
        largeurRaison = max([largeurRaison, cellfun(@numel, resume{k, 4})]);
    end
    largeur = largeurNom + largeurRaison + 22;
    fprintf('Failure Summary:\n\n');
    fprintf('     %s%s\n', completer('Name', largeurNom), 'Failed  Incomplete  Reason(s)');
    fprintf('    %s\n', repmat('=', 1, largeur));
    for k = 1:size(resume, 1)
        if k > 1
            fprintf('    %s\n', repmat('-', 1, largeur));
        end
        marques = {'      ', '          '};
        if resume{k, 2}
            marques{1} = '  X   ';
        end
        if resume{k, 3}
            marques{2} = '    X     ';
        end
        raisons = resume{k, 4};
        if isempty(raisons)
            raisons = {''};
        end
        fprintf('     %s%s  %s  %s\n', completer(resume{k, 1}, largeurNom), marques{1}, ...
                marques{2}, raisons{1});
        for r = 2:numel(raisons)
            fprintf('     %s%s\n', blanks(largeurNom + 20), raisons{r});
        end
    end
    fprintf('\n');
end

% ------------------------------------------------------------ diagnostics

function varargout = qualifier(testCase, nom, args, n)
% Évalue la qualification NOM et en tire la suite : passage écrit en
% interactif ; échec écrit (interactif) ou noté pour le lanceur ; arrêt du
% test (assert), filtre (assume), abandon (fatalAssert). Une fonction
% locale, non une méthode : une méthode de même nom dans une classe de
% test ne la masque pas.
    [reussi, cadre, test, sorties] = matlab.unittest.internal.verifier(nom, args, n);
    varargout = sorties;
    if strncmp(nom, 'verify', 6)
        mot = 'Verification';
    elseif strncmp(nom, 'assume', 6)
        mot = 'Assumption';
    elseif strncmp(nom, 'fatalAssert', 11)
        mot = 'Fatal assertion';
    else
        mot = 'Assertion';
    end
    if reussi
        if testCase.CadreInteractif
            fprintf('%s passed.\n', mot);
        end
        return;
    end
    lignes = blocDiagnostic(nom, cadre, test, pileDAppel(nom, class(testCase)));
    if testCase.CadreInteractif
        fprintf('%s failed.\n', mot);
        fprintf('%s\n', lignes{:});
    else
        testCase.CadreBlocs = [testCase.CadreBlocs, ...
                               {separateur(), sprintf('%s failed in %s.', mot, ...
                                                      testCase.CadreNomTest)}, ...
                               lignes, {separateur()}];
    end
    switch mot
        case 'Verification'
            testCase.CadreEchoue = true;
            noterRaison(testCase, 'Failed by verification.');
        case 'Assertion'
            testCase.CadreEchoue = true;
            testCase.CadreIncomplet = true;
            noterRaison(testCase, 'Failed by assertion.');
            throw(MException('MatLibre:unittest:assertion', 'Assertion failed.'));
        case 'Assumption'
            testCase.CadreIncomplet = true;
            noterRaison(testCase, 'Filtered by assumption.');
            throw(MException('MatLibre:unittest:hypothese', 'Assumption failed.'));
        otherwise
            testCase.CadreEchoue = true;
            testCase.CadreIncomplet = true;
            throw(MException('MatLibre:unittest:fatale', 'Fatal assertion failed.'));
    end
end

function lignes = blocDiagnostic(nom, cadre, test, pile)
    lignes = {};
    if ~isempty(test)
        lignes = [lignes, {'----------------', 'Test Diagnostic:', '----------------'}, test];
    end
    if ~isempty(cadre)
        lignes = [lignes, {'---------------------', 'Framework Diagnostic:', ...
                           '---------------------', [nom ' failed.']}, cadre];
    end
    if ~isempty(pile)
        lignes = [lignes, {'------------------', 'Stack Information:', ...
                           '------------------'}, pile];
    end
    lignes = prefixer(lignes, '    ');
end

function pile = pileDAppel(nomQualification, classeTest)
% « Stack Information » : les cadres du code de test, depuis l'appel de la
% qualification jusqu'au lanceur de matlab.unittest, exclus l'un et
% l'autre. Une méthode de classe n'a pas de fichier dans la pile : on la
% rapporte au fichier de la classe de test.
    % Le dossier du cadre, lu dans la définition de TestCase : dans une
    % méthode, mfilename rend le fichier de l'appelant.
    cadre = fileparts(matlibre_methodesTest('matlab.unittest.TestCase').Fichier);
    lanceur = {'executerMethodes', 'demonter', 'executerClasse', 'executerScript', ...
               'executerGroupe', 'abandonner', ...
               'executerSuite'};
    s = dbstack('-completenames');
    debut = 0;
    for k = 1:numel(s)
        if strcmp(s(k).name, nomQualification)
            debut = k + 1;
            break;
        end
    end
    pile = {};
    if debut == 0
        return;
    end
    info = matlibre_methodesTest(classeTest);
    for k = debut:numel(s)
        if any(strcmp(s(k).name, lanceur)) || ...
                (~isempty(s(k).file) && strncmp(s(k).file, cadre, numel(cadre)))
            break;
        end
        fichier = s(k).file;
        nom = s(k).name;
        if isempty(fichier) && ~isempty(info)
            % Une méthode ou une fonction locale : la classe qui la définit.
            trouve = matlibre_lieuMethode(classeTest, nom);
            [fichier, nom] = trouve{:};
        end
        [~, base] = fileparts(fichier);
        if strncmp(nom, [base '>'], numel(base) + 1) && ~isempty(meta(base))
            nom = [base '.' nom(numel(base) + 2:end)];
        end
        if isempty(fichier)
            pile{end + 1} = sprintf('In %s at %d', nom, s(k).line); %#ok<AGROW>
        else
            pile{end + 1} = sprintf('In %s (%s) at %d', fichier, nom, s(k).line); %#ok<AGROW>
        end
    end
end

function m = meta(nom)
% Non vide si NOM est une classe.
    m = matlibre_methodesTest(nom);
end

function c = prefixer(c, marge)
    for k = 1:numel(c)
        c{k} = [marge c{k}];
    end
end

function s = completer(texte, largeur)
    s = [texte blanks(max(0, largeur - numel(texte)))];
end

function s = separateur()
    s = repmat('=', 1, 80);
end
