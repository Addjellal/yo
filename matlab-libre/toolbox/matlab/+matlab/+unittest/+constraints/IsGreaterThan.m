classdef IsGreaterThan < matlab.unittest.internal.ContrainteSimple
%ISGREATERTHAN Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsGreaterThan(BORNE)) :
%   Tous les éléments dépassent la borne.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsGreaterThan(2);
%      c.satisfiedBy(3)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        FloorValue
    end
    methods
        function c = IsGreaterThan(valeur)
            c.FloorValue = valeur;
        end
    end
end
