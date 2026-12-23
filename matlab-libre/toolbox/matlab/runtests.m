function resultats = runtests(varargin)
%RUNTESTS Lance des tests et rend leurs résultats.
%   RESULTATS = RUNTESTS lance les tests du dossier courant ;
%   RUNTESTS(TESTS) ceux qu'on nomme : un dossier, un fichier, une classe
%   de test (dérivée de matlab.unittest.TestCase), « Classe/methode », ou
%   une cellule de ceux-là. Dans un dossier, une classe de test se prend
%   quel que soit son nom, un script ou un fichier de tests écrits en
%   fonctions (FUNCTIONTESTS) si son nom commence ou finit par « test ».
%   Chaque section « %% » d'un script est un test, qu'une erreur ou un
%   assert fait échouer ; ce qui précède la première prépare les variables
%   que tous reçoivent.
%   RUNTESTS(..., Name=N, ProcedureName=P, Tag=T, BaseFolder=D,
%   ParameterProperty=Q, ParameterName=V, Superclass=C) filtre (jokers * et
%   ?, sauf pour Superclass), IncludeSubfolders=true descend dans les
%   sous-dossiers. Un fichier de tests en fonctions dont la fonction
%   principale échoue vaut un avertissement ;
%   InvalidFileFoundAction="error" en fait une erreur. Un échec ne lève pas
%   d'erreur : ASSERTSUCCESS(RUNTESTS(...)) en lève une, pour une
%   intégration continue.
%
%   RUNTESTS(..., OutputDetail=N) règle le détail de l'affichage, de 0 à 4
%   ("None", "Terse", "Concise", "Detailed", "Verbose"), LoggingLevel=N le
%   niveau des messages de LOG à écrire (1). Strict=true fait échouer un
%   test qui émet un avertissement ; Debug=true s'arrête à chaque échec,
%   dans l'espace de travail du test, à l'invite « K>> » (DBCONT continue,
%   DBQUIT abandonne). TESTRUNNER fait un lanceur à soi, avec d'autres
%   greffons : rapports JUnit, TAP ou HTML.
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
%   Voir aussi TESTSUITE, TESTRUNNER, MATLAB.UNITTEST.TESTCASE, MATLAB.UNITTEST.TESTRESULT.
    [cibles, options] = separerArguments(varargin);
    [options, affichage, strict, pauses] = separerOptions(options);
    suite = matlab.unittest.internal.decouvrir('auto', cibles, options{:});
    lanceur = matlab.unittest.TestRunner.withDefaultPlugins(affichage{:});
    if strict
        addPlugin(lanceur, matlab.unittest.plugins.FailOnWarningsPlugin);
    end
    if pauses
        addPlugin(lanceur, matlab.unittest.plugins.StopOnFailuresPlugin);
    end
    resultats = run(lanceur, suite);
end

function [suite, affichage, strict, pauses] = separerOptions(options)
% Les options du lanceur ; les autres sont celles de la suite.
    suite = {};
    affichage = {};
    strict = false;
    pauses = false;
    if mod(numel(options), 2) ~= 0
        error('MATLAB:InputParser:ParamMissingValue', 'Name-value arguments must come in pairs.');
    end
    for k = 1:2:numel(options)
        switch lower(char(options{k}))
            case {'outputdetail', 'logginglevel'}
                affichage = [affichage, options(k:k + 1)]; %#ok<AGROW>
            case 'strict'
                strict = logical(options{k + 1});
            case 'debug'
                pauses = logical(options{k + 1});
            otherwise
                suite = [suite, options(k:k + 1)]; %#ok<AGROW>
        end
    end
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
