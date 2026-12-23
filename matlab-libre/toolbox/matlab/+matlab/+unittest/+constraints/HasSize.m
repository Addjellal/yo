classdef HasSize < matlab.unittest.internal.ContrainteSimple
%HASSIZE Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasSize(T)) :
%   size(valeur) vaut T.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasSize([1 3]);
%      c.satisfiedBy([1 2 3])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Size
    end
    methods
        function c = HasSize(valeur)
            c.Size = valeur;
        end
    end
end
