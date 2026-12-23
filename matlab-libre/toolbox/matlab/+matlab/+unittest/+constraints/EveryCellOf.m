classdef EveryCellOf < matlab.unittest.internal.ValeurParElement
%EVERYCELLOF Toutes les cases d'une cellule, pour verifyThat.
%   verifyThat(TC, matlab.unittest.constraints.EveryCellOf(V), C) passe quand
%   toutes les cases de V satisfont C.
%
%   Exemple :
%      v = matlab.unittest.constraints.EveryCellOf({1, 2});
%      isequal(v.ActualValue, {1, 2})    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (Constant, Hidden)
        Toutes = true
        Cellules = true
    end
    methods
        function v = EveryCellOf(valeur)
            v@matlab.unittest.internal.ValeurParElement(valeur);
        end
    end
end
