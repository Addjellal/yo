classdef (TestTags = {'Classe'}) MiseEnPlaceEssai < ParentMiseEnPlaceEssai
%MISEENPLACEESSAI Classe de test : l'ordre des mises en place et rangements.
%   Pour test_unittest : chaque etape s'inscrit dans le journal global
%   journalTests. TestClassSetup range une tache par addTeardown, que le
%   lanceur passe apres le dernier test.
%
%   Exemple :
%      % r = runtests('MiseEnPlaceEssai');
    properties
        Compteur = 0
    end
    methods (TestClassSetup)
        function preparerClasse(testCase)
            noterEtape('classe');
            testCase.Compteur = 10;
            testCase.addTeardown(@noterEtape, 'fin de classe');
        end
    end
    methods (TestMethodSetup)
        function preparer(testCase)
            noterEtape('mise en place');
            testCase.addTeardown(@noterEtape, 'rangement 1');
            testCase.addTeardown(@noterEtape, 'rangement 2');
        end
    end
    methods (TestMethodTeardown)
        function ranger(~)
            noterEtape('teardown');
        end
    end
    methods (Test)
        function premier(testCase)
            noterEtape('premier');
            testCase.Compteur = testCase.Compteur + 1;
            testCase.verifyEqual(testCase.Compteur, 11);
        end
    end
    methods (Test, TestTags = {'Rapide'})
        function second(testCase)
            noterEtape('second');
            % Chaque test a sa copie de l'objet : premier n'a rien change.
            testCase.verifyEqual(testCase.Compteur, 10);
        end
    end
end

function noterEtape(etape)
    global journalTests
    journalTests{end + 1} = etape;
end
