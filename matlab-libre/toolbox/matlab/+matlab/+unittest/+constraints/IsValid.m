classdef IsValid < matlab.unittest.internal.ContrainteSimple
%ISVALID Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsValid) :
%   La valeur est un objet poignée valide.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsValid;
%      c.satisfiedBy(containers.Map())    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
