classdef FataleMiseEnPlaceEssai < matlab.unittest.TestCase
%FATALEMISEENPLACEESSAI Classe de test : assertion fatale dans TestClassSetup.
%   Pour test_unittest : le diagnostic s'ecrit, TestClassTeardown et les
%   rangements d'addTeardown passent, puis la session s'arrete. Chaque
%   etape s'inscrit dans le journal global journalTests.
%
%   Exemple :
%      % runtests('FataleMiseEnPlaceEssai')   % s'arrete sur l'assertion fatale
    methods (TestClassSetup)
        function preparerClasse(testCase)
            noterEtape('mise en place');
            testCase.addTeardown(@noterEtape, 'demontage de classe');
            testCase.fatalAssertTrue(false, 'diagnostic de la mise en place');
            noterEtape('apres la fatale');
        end
    end
    methods (TestClassTeardown)
        function rangerClasse(~)
            noterEtape('rangement de classe');
        end
    end
    methods (Test)
        function seul(~)
            noterEtape('test');
        end
    end
end

function noterEtape(etape)
    global journalTests %#ok<GVMIS>
    journalTests{end + 1} = etape;
end
