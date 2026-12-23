classdef IsFolder < matlab.unittest.internal.ContrainteSimple
%ISFOLDER Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsFolder) :
%   La valeur est le chemin d'un dossier.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsFolder;
%      c.satisfiedBy(pwd)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
