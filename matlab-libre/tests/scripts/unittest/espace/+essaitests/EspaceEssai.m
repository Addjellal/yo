classdef EspaceEssai < matlab.unittest.TestCase
%ESPACEESSAI Classe de test d'un dossier d'espace de noms.
%   Pour test_unittest : designee par son fichier, elle se nomme
%   essaitests.EspaceEssai, et son dossier de base est celui qui contient
%   +essaitests.
%
%   Exemple :
%      % r = runtests('unittest/espace/+essaitests/EspaceEssai.m');
    methods (Test)
        function premier(testCase)
            testCase.verifyEqual(1 + 1, 2);
        end
    end
end
