classdef AbstraiteMethodeEssai < matlab.unittest.TestCase
%ABSTRAITEMETHODEESSAI Classe de test abstraite par une methode abstraite.
%   Sans l'attribut Abstract, elle l'est par sa methode : runtests ne la
%   lance pas.
%
%   Exemple :
%      % testsuite('AbstraiteMethodeEssai') est vide.
    methods (Abstract)
        r = aImplementer(testCase)
    end
    methods (Test)
        function jamais(testCase)
            testCase.verifyFail();
        end
    end
end
