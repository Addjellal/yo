classdef IsSameSetAs < matlab.unittest.internal.ContrainteSimple
%ISSAMESETAS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSameSetAs(E)) :
%   La valeur a les mêmes éléments que E, sans égard à l'ordre ni
%   aux répétitions.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSameSetAs([1 2]);
%      c.satisfiedBy([2 1 1])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        ExpectedSet
    end
    methods
        function c = IsSameSetAs(valeur)
            c.ExpectedSet = valeur;
        end
    end
end
