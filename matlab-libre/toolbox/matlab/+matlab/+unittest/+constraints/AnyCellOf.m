classdef AnyCellOf < matlab.unittest.internal.ValeurParElement
%ANYCELLOF Au moins une case d'une cellule, pour verifyThat.
%   verifyThat(TC, matlab.unittest.constraints.AnyCellOf(V), C) passe quand
%   l'une au moins des cases de V satisfait C.
%
%   Exemple :
%      v = matlab.unittest.constraints.AnyCellOf({1, 'a'});
%      isequal(v.ActualValue, {1, 'a'})    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (Constant, Hidden)
        Toutes = false
        Cellules = true
    end
    methods
        function v = AnyCellOf(valeur)
            v@matlab.unittest.internal.ValeurParElement(valeur);
        end
    end
end
