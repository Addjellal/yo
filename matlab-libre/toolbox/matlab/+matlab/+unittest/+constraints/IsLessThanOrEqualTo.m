classdef IsLessThanOrEqualTo < matlab.unittest.internal.ContrainteSimple
%ISLESSTHANOREQUALTO Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsLessThanOrEqualTo(BORNE)) :
%   Tous les éléments valent au plus la borne.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsLessThanOrEqualTo(2);
%      c.satisfiedBy(2)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        CeilingValue
    end
    methods
        function c = IsLessThanOrEqualTo(valeur)
            c.CeilingValue = valeur;
        end
    end
end
