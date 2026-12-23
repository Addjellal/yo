classdef IsSupersetOf < matlab.unittest.internal.ContrainteSimple
%ISSUPERSETOF Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSupersetOf(E)) :
%   La valeur contient tous les éléments de E.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSupersetOf([1 2]);
%      c.satisfiedBy([2 1 3])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Subset
    end
    methods
        function c = IsSupersetOf(valeur)
            c.Subset = valeur;
        end
    end
end
