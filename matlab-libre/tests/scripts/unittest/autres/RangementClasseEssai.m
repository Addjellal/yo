classdef RangementClasseEssai < matlab.unittest.TestCase
%RANGEMENTCLASSEESSAI Classe de test dont le rangement de classe echoue.
%   Pour test_unittest : l'echec de TestClassTeardown fait echouer le
%   resultat du dernier test.
%
%   Exemple :
%      % r = runtests('RangementClasseEssai');
    methods (TestClassTeardown)
        function ranger(testCase)
            testCase.verifyEqual(1, 2);
        end
    end
    methods (Test)
        function unique(testCase)
            testCase.verifyTrue(true);
        end
    end
end
