classdef HasElementCount < matlab.unittest.internal.ContrainteSimple
%HASELEMENTCOUNT Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasElementCount(N)) :
%   numel(valeur) vaut N.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasElementCount(4);
%      c.satisfiedBy(eye(2))    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Count
    end
    methods
        function c = HasElementCount(valeur)
            c.Count = valeur;
        end
    end
end
