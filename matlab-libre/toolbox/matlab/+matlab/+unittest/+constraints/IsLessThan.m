classdef IsLessThan < matlab.unittest.internal.ContrainteSimple
%ISLESSTHAN Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsLessThan(BORNE)) :
%   Tous les éléments sont sous la borne.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsLessThan(2);
%      c.satisfiedBy(3)    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        CeilingValue
    end
    methods
        function c = IsLessThan(valeur)
            c.CeilingValue = valeur;
        end
    end
end
