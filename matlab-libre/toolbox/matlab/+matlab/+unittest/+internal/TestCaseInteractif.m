classdef TestCaseInteractif < matlab.unittest.TestCase
%TESTCASEINTERACTIF Le TestCase que rend forInteractiveUse sans argument.
%   matlab.unittest.TestCase est abstraite : forInteractiveUse rend un
%   objet de cette sous-classe, sans test, dont les qualifications
%   écrivent leur résultat.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      isa(tc, 'matlab.unittest.TestCase')    % 1
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE.
end
