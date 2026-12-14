classdef (Abstract) BaseAideEssai < matlab.unittest.TestCase
%BASEAIDEESSAI Superclasse de test qui porte une methode d'aide.
%   Pour test_unittest : la pile d'un echec dans verifierPositif nomme ce
%   fichier-ci, non celui de la sous-classe.
%
%   Exemple :
%      % r = runtests('HeriteeEssai');
    methods
        function verifierPositif(testCase, x)
            testCase.verifyGreaterThan(x, 0);
        end
    end
end
