classdef HasMissing < matlab.unittest.internal.ContrainteSimple
%HASMISSING Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasMissing) :
%   Un élément au moins manque (ismissing).
%
%   Exemple :
%      c = matlab.unittest.constraints.HasMissing;
%      c.satisfiedBy([1 NaN])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
