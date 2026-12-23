classdef IsInstanceOf < matlab.unittest.internal.ContrainteSimple
%ISINSTANCEOF Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsInstanceOf(C)) :
%   La valeur est de la classe C (un nom ou ?C), ou d'une classe
%   qui en dérive.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsInstanceOf('double');
%      c.satisfiedBy(5)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Class
    end
    methods
        function c = IsInstanceOf(valeur)
            c.Class = valeur;
        end
    end
end
