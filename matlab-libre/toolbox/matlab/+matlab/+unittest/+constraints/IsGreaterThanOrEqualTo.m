classdef IsGreaterThanOrEqualTo < matlab.unittest.internal.ContrainteSimple
%ISGREATERTHANOREQUALTO Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsGreaterThanOrEqualTo(BORNE)) :
%   Tous les éléments valent au moins la borne.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsGreaterThanOrEqualTo(2);
%      c.satisfiedBy(2)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        FloorValue
    end
    methods
        function c = IsGreaterThanOrEqualTo(valeur)
            c.FloorValue = valeur;
        end
    end
end
