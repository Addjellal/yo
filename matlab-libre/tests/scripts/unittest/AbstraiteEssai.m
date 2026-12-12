classdef (Abstract) AbstraiteEssai < matlab.unittest.TestCase
%ABSTRAITEESSAI Classe de test abstraite : runtests ne la lance pas.
%
%   Exemple :
%      % testsuite('AbstraiteEssai') est vide.
    methods (Test)
        function jamais(testCase)
            testCase.verifyFail();
        end
    end
end
