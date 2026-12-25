classdef TestCaseScript < matlab.unittest.TestCase
%TESTCASESCRIPT Le TestCase d'un test écrit en script (interne).
%   Un script de test ne reçoit pas d'objet ; le lanceur en tient un de
%   cette classe pour noter ce qu'il en advient.
%
%   Exemple :
%      tc = matlab.unittest.internal.TestCaseScript;
%      isa(tc, 'matlab.unittest.TestCase')    % 1
%
%   Voir aussi RUNTESTS, MATLAB.UNITTEST.TESTCASE.
end
