classdef Verbosity < double
%VERBOSITY Niveaux de détail d'un lanceur de tests.
%   matlab.automation.Verbosity.None (0), Terse (1), Concise (2), Detailed
%   (3) et Verbose (4) disent la quantité d'information d'un diagnostic, ou
%   de l'affichage d'un lanceur. Un membre se compare à un nombre ; son nom
%   ou son nombre peuvent s'écrire à sa place.
%
%   Exemple :
%      v = matlab.automation.Verbosity.Detailed;
%      v >= 2    % 1
%
%   Voir aussi RUNTESTS, TESTRUNNER, MATLAB.UNITTEST.TESTCASE.
    enumeration
        None (0)
        Terse (1)
        Concise (2)
        Detailed (3)
        Verbose (4)
    end
end
