classdef EveryElementOf < matlab.unittest.internal.ValeurParElement
%EVERYELEMENTOF Tous les éléments d'un tableau, pour verifyThat.
%   verifyThat(TC, matlab.unittest.constraints.EveryElementOf(V), C) passe quand
%   tous les éléments de V satisfont C.
%
%   Exemple :
%      v = matlab.unittest.constraints.EveryElementOf([1 2]);
%      isequal(v.ActualValue, [1 2])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (Constant, Hidden)
        Toutes = true
        Cellules = false
    end
    methods
        function v = EveryElementOf(valeur)
            v@matlab.unittest.internal.ValeurParElement(valeur);
        end
    end
end
