classdef IsFinite < matlab.unittest.internal.ContrainteSimple
%ISFINITE Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsFinite) :
%   Tous les éléments de la valeur sont finis.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsFinite;
%      c.satisfiedBy([1 Inf])    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
