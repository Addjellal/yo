classdef EchecsEssai < matlab.unittest.TestCase
%ECHECSESSAI Classe de test dont les tests echouent de toutes les facons.
%   Pour test_unittest : une verification qui echoue laisse le test
%   continuer, une assertion l'arrete, une hypothese le filtre, une
%   erreur le fait echouer.
%
%   Exemple :
%      % r = runtests('EchecsEssai');
    methods (Test)
        function passe(testCase)
            testCase.verifyTrue(true);
        end
        function verification(testCase)
            testCase.verifyEqual(1.5, 2);
            testCase.verifyEqual([1 2], [1 2], 'apres');
            global journalTests
            journalTests{end + 1} = 'apres la verification';
        end
        function assertion(testCase)
            testCase.assertEqual(1, 2);
            global journalTests
            journalTests{end + 1} = 'apres l''assertion';
        end
        function hypothese(testCase)
            testCase.assumeTrue(false, 'Pas sur ce systeme.');
        end
        function erreur(~)
            error('essai:panne', 'Une panne.');
        end
    end
end
