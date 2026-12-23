classdef IsFalse < matlab.unittest.internal.ContrainteSimple
%ISFALSE Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsFalse) :
%   La valeur est le logique scalaire false.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsFalse;
%      c.satisfiedBy(false)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
