classdef TestSuite
%TESTSUITE Suite de tests de matlab.unittest.
%   SUITE = matlab.unittest.TestSuite.fromClass(?Classe) rend les tests
%   d'une classe de test ; fromFile(FICHIER), fromFolder(DOSSIER),
%   fromName('Classe/methode') et fromMethod(?Classe, 'methode') ceux d'un
%   fichier, d'un dossier, d'un test nommé. Les options Name=,
%   ProcedureName=, Tag=, BaseFolder=, ParameterProperty= et
%   ParameterName= filtrent (jokers * et ?), comme SELECTIF(SUITE, ...).
%   fromFolder prend aussi IncludingSubfolders= et InvalidFileFoundAction=
%   ('warn' ou 'error', pour un fichier de tests écrits en fonctions dont
%   la fonction principale échoue). [S1 S2] réunit deux suites ;
%   RUN(SUITE) lance les tests et rend leurs TestResult.
%
%   Exemple :
%      classe = ?matlab.unittest.internal.TestCaseInteractif;
%      numel(matlab.unittest.TestSuite.fromClass(classe))    % 0
%
%   Voir aussi TESTSUITE, RUNTESTS, MATLAB.UNITTEST.TEST.
    methods (Static)
        function suite = fromClass(classe, varargin)
            suite = matlab.unittest.internal.decouvrir('classe', classe, varargin{:});
        end
        function suite = fromFile(fichier, varargin)
            suite = matlab.unittest.internal.decouvrir('fichier', fichier, varargin{:});
        end
        function suite = fromFolder(dossier, varargin)
            suite = matlab.unittest.internal.decouvrir('dossier', dossier, varargin{:});
        end
        function suite = fromName(nom, varargin)
            suite = matlab.unittest.internal.decouvrir('nom', nom, varargin{:});
        end
        function suite = fromMethod(classe, methode, varargin)
            if isstruct(classe) && isfield(classe, 'Name')
                classe = classe.Name;
            end
            suite = matlab.unittest.internal.decouvrir('nom', ...
                                                       [char(classe) '/' char(methode)], ...
                                                       varargin{:});
        end
    end
    methods
        function resultats = run(suite)
            resultats = run(matlab.unittest.TestRunner.withDefaultPlugins, suite);
        end
        function suite = selectIf(suite, varargin)
            suite = matlab.unittest.internal.filtrer(suite, varargin);
        end
    end
end
