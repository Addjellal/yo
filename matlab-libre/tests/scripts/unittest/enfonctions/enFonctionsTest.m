function tests = enFonctionsTest
%ENFONCTIONSTEST Fichier de tests ecrits en fonctions (functiontests).
%   Pour test_unittest : setupOnce, setup, teardown et teardownOnce, et
%   TestData, qu'ils preparent.
%
%   Exemple :
%      % runtests('enfonctions')
%
%   Voir aussi FUNCTIONTESTS, LOCALFUNCTIONS.
tests = functiontests(localfunctions);
end

function setupOnce(testCase)
noter('setupOnce');
verifyEmpty(testCase, fieldnames(testCase.TestData));
testCase.TestData.base = 10;
end

function setup(testCase)
noter('setup');
testCase.TestData.base = testCase.TestData.base + 1;
end

function testZebre(testCase)
noter('testZebre');
verifyEqual(testCase, testCase.TestData.base, 11);
end

function aide = autreFonction(testCase) %#ok<DEFNU>
aide = testCase;
end

function additionTest(testCase)
noter('additionTest');
verifyEqual(testCase, testCase.TestData.base, 11);
end

function teardown(~)
noter('teardown');
end

function teardownOnce(~)
noter('teardownOnce');
end

function noter(texte)
global journalTests
journalTests{end + 1} = texte;
end
