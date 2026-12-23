classdef HasLength < matlab.unittest.internal.ContrainteSimple
%HASLENGTH Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasLength(N)) :
%   length(valeur) vaut N.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasLength(3);
%      c.satisfiedBy([1 2 3])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Length
    end
    methods
        function c = HasLength(valeur)
            c.Length = valeur;
        end
    end
end
