classdef IsFile < matlab.unittest.internal.ContrainteSimple
%ISFILE Contrainte de verifyThat.
%   verifyThat(TC, VALEUR, matlab.unittest.constraints.IsFile) :
%   La valeur est le chemin d'un fichier.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsFile;
%      c.satisfiedBy('/inconnu')    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT, MATLAB.UNITTEST.TESTCASE.
end
