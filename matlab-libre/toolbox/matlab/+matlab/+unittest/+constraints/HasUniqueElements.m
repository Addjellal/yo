classdef HasUniqueElements < matlab.unittest.internal.ContrainteSimple
%HASUNIQUEELEMENTS Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.HasUniqueElements) :
%   Aucun élément ne se répète.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasUniqueElements;
%      c.satisfiedBy([1 2 1])    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
