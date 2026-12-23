classdef HasNaN < matlab.unittest.internal.ContrainteSimple
%HASNAN Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasNaN) :
%   Un élément au moins est NaN.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasNaN;
%      c.satisfiedBy([1 NaN])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
