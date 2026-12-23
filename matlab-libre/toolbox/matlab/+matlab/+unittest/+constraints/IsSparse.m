classdef IsSparse < matlab.unittest.internal.ContrainteSimple
%ISSPARSE Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsSparse) :
%   La valeur est un tableau creux.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsSparse;
%      c.satisfiedBy(sparse(1))    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
