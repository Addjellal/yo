classdef AnyElementOf < matlab.unittest.internal.ValeurParElement
%ANYELEMENTOF Au moins un élément d'un tableau, pour verifyThat.
%   verifyThat(TC, matlab.unittest.constraints.AnyElementOf(V), C) passe quand
%   l'un au moins des éléments de V satisfait C.
%
%   Exemple :
%      v = matlab.unittest.constraints.AnyElementOf([1 2]);
%      isequal(v.ActualValue, [1 2])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (Constant, Hidden)
        Toutes = false
        Cellules = false
    end
    methods
        function v = AnyElementOf(valeur)
            v@matlab.unittest.internal.ValeurParElement(valeur);
        end
    end
end
