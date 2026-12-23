classdef IsSubsetOf < matlab.unittest.internal.ContrainteSimple
%ISSUBSETOF Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSubsetOf(E)) :
%   Tous les éléments de la valeur sont dans E.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSubsetOf([1 2 3]);
%      c.satisfiedBy([2 1])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Superset
    end
    methods
        function c = IsSubsetOf(valeur)
            c.Superset = valeur;
        end
    end
end
