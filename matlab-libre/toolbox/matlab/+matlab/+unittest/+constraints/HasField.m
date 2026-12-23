classdef HasField < matlab.unittest.internal.ContrainteSimple
%HASFIELD Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasField(F)) :
%   La valeur est une structure qui a le champ F.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasField('a');
%      c.satisfiedBy(struct('a', 1))    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = private)
        Field
    end
    methods
        function c = HasField(valeur)
            c.Field = valeur;
        end
    end
end
