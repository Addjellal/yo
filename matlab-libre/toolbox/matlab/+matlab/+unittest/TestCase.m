classdef (Abstract) TestCase < matlab.unittest.qualifications.Verifiable & ...
        matlab.unittest.qualifications.Assertable & ...
        matlab.unittest.qualifications.Assumable & ...
        matlab.unittest.qualifications.FatalAssertable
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
%   InstanceOf, Substring, Matches, SameHandle ou That (une valeur et une
%   contrainte de matlab.unittest.constraints) ; un dernier argument
%   facultatif est le diagnostic du test.
%
%   Un test à paramètres reçoit, après TC, les propriétés d'un bloc
%   « properties (TestParameter) » que ses entrées nomment, une cellule ou
%   une structure de valeurs : il tourne une fois par combinaison.
%   MethodSetupParameter et ClassSetupParameter servent de même
%   TestMethodSetup et TestClassSetup.
%
%   LOG(TC, DIAGNOSTIC) ou LOG(TC, NIVEAU, DIAGNOSTIC) écrit un diagnostic
%   si son niveau (1 à 4 ; 2 sans NIVEAU) ne dépasse pas celui du lanceur,
%   1 par défaut : voir LoggingLevel dans RUNTESTS et TESTRUNNER.
%   onFailure(TC, DIAGNOSTIC) ajoute DIAGNOSTIC, un texte ou une fonction, à
%   celui de chaque échec qui suit, aux tests filtrés aussi avec
%   IncludingAssumptionFailures=true.
%
%   F = applyFixture(TC, FIXATION) installe une fixation de
%   matlab.unittest.fixtures, démontée après le test (ou après la classe,
%   dans TestClassSetup) ; DOSSIER = createTemporaryFolder(TC) crée un
%   dossier le temps du test. Une classe « classdef (SharedTestFixtures =
%   {FIXATION, ...}) » en demande qui servent à plusieurs classes ; un test
%   les lit par getSharedTestFixtures(TC), ou (TC, 'nom de classe').
%
%   TC.addTeardown(F, ARGS...) range F(ARGS...) pour la fin du test (ou de
%   la classe, appelé dans TestClassSetup) ; les rangements passent dans
%   l'ordre inverse. RESULTATS = TC.run lance les tests de la classe de TC,
%   RUN(TC, 'methode') un seul. Hors de runtests,
%   TC = matlab.unittest.TestCase.forInteractiveUse, ou un objet de la
%   classe de test construit à la main, écrit « Verification passed. » ou
%   le diagnostic de l'échec ; ses rangements se font quand TC disparaît.
%   forInteractiveUse(?MaClasse) rend un objet de MaClasse, et
%   ApplySharedTestFixtures=true y installe ses fixations partagées.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      tc.verifyEqual(1 + 1, 2)            % Verification passed.
%
%   Voir aussi RUNTESTS, TESTSUITE, MATLAB.UNITTEST.FIXTURES.FIXTURE, MATLAB.UNITTEST.TESTRESULT.
    methods (Static)
        function testCase = forInteractiveUse(classe, varargin)
            o = matlab.unittest.internal.optionsNommees(varargin, ...
                    {'ApplySharedTestFixtures', false});
            if nargin == 0
                testCase = matlab.unittest.internal.TestCaseInteractif();
                return;
            end
            if isstruct(classe) && isfield(classe, 'Name')
                classe = classe.Name;
            end
            classe = char(classe);
            testCase = feval(classe);
            if o.ApplySharedTestFixtures
                dossier = matlab.unittest.internal.espaceDeNoms(fileparts(which(classe)));
                fixations = matlab.unittest.internal.fixationsDe(classe, dossier);
                for k = 1:numel(fixations)
                    cadreAppliquer(testCase, fixations(k));
                    testCase.CadrePartagees{end + 1} = fixations(k);
                end
            end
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
            resultats = run(suite);
        end
        function log(testCase, varargin)
            cadreJournal(testCase, varargin);
        end
        function onFailure(testCase, diagnostic, varargin)
            cadreAjouter(testCase, diagnostic, varargin);
        end
        function fixation = applyFixture(testCase, fixation)
            cadreAppliquer(testCase, fixation);
        end
        function dossier = createTemporaryFolder(testCase)
            fixation = matlab.unittest.fixtures.TemporaryFolderFixture;
            cadreAppliquer(testCase, fixation);
            dossier = fixation.Folder;
        end
        function fixations = getSharedTestFixtures(testCase, classe)
            % Les fixations partagées installées pour la classe du test ;
            % CLASSE, un nom de classe, n'en garde que celles-là.
            fixations = matlab.unittest.fixtures.Fixture.empty(1, 0);
            for f = testCase.CadrePartagees
                if nargin < 2 || strcmp(class(f{1}), char(classe))
                    fixations = [fixations, f{1}]; %#ok<AGROW>
                end
            end
        end
    end
end
