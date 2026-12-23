classdef HasInf < matlab.unittest.internal.ContrainteSimple
%HASINF Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasInf) :
%   Un élément au moins est infini.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasInf;
%      c.satisfiedBy([1 Inf])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
