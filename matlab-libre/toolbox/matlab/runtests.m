function resultats = runtests(varargin)
%RUNTESTS Lance des tests et rend leurs résultats.
%   RESULTATS = RUNTESTS lance les tests du dossier courant ;
%   RUNTESTS(TESTS) ceux qu'on nomme : un dossier, un fichier, une classe
%   de test (dérivée de matlab.unittest.TestCase), « Classe/methode », ou
%   une cellule de ceux-là. Dans un dossier, une classe de test se prend
%   quel que soit son nom, un script si son nom commence ou finit par
%   « test » ; un script est un test, qu'une erreur ou un assert fait
%   échouer.
%   RUNTESTS(..., Name=N, ProcedureName=P, Tag=T, BaseFolder=D) filtre
%   (jokers * et ?), IncludeSubfolders=true descend dans les sous-dossiers.
%   Un fichier de tests écrits en fonctions (functiontests), que MatLibre
%   ne sait pas lancer, vaut un avertissement par fichier ;
%   InvalidFileFoundAction="error" en fait une erreur. Un échec ne lève
%   pas d'erreur : ASSERTSUCCESS(RUNTESTS(...)) en lève une, pour une
%   intégration continue.
%
%   L'exécution s'écrit comme dans MATLAB (« Running Classe », un point par
%   test, « Done Classe »), avec le diagnostic de chaque échec et le
%   résumé « Failure Summary » ; RESULTATS est un tableau de
%   matlab.unittest.TestResult, qui s'affiche avec ses totaux.
%
%   Exemple :
%      r = runtests('matlab.unittest.TestCase');
%      isempty(r)    % 1
%
%   Voir aussi TESTSUITE, MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.TESTRESULT.
    [cibles, options] = separerArguments(varargin);
    suite = matlab.unittest.internal.decouvrir('auto', cibles, options{:});
    resultats = matlab.unittest.TestCase.executerSuite(suite);
end

function [cibles, options] = separerArguments(arguments)
    if isempty(arguments)
        cibles = {pwd};
        options = {};
        return;
    end
    cibles = arguments{1};
    options = arguments(2:end);
    if (ischar(cibles) || (isstring(cibles) && isscalar(cibles))) && ...
            mod(numel(arguments), 2) == 0
        % runtests(Name=...) : pas de cible, le dossier courant.
        cibles = {pwd};
        options = arguments;
    end
end
