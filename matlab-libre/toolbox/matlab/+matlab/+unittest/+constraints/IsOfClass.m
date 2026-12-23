classdef IsOfClass < matlab.unittest.internal.ContrainteSimple
%ISOFCLASS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsOfClass(C)) :
%   La classe de la valeur est exactement C (un nom ou ?C).
%
%   Exemple :
%      c = matlab.unittest.constraints.IsOfClass('single');
%      c.satisfiedBy(5)    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Class
    end
    methods
        function c = IsOfClass(valeur)
            c.Class = valeur;
        end
    end
end
