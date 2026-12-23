classdef FunctionTestCase < matlab.unittest.TestCase
%FUNCTIONTESTCASE Le TestCase que reçoit un test écrit en fonctions.
%   Chaque fonction d'un fichier de tests (functiontests) reçoit un objet
%   de cette classe : ses qualifications sont celles de TestCase, et
%   TestData, une structure sans champ au départ, porte ce que setupOnce
%   ou setup préparent pour les tests.
%
%   Exemple :
%      tc = matlab.unittest.FunctionTestCase;
%      isempty(fieldnames(tc.TestData))    % 1
%
%   Voir aussi FUNCTIONTESTS, MATLAB.UNITTEST.TESTCASE.
    properties
        TestData = struct()
    end
end
