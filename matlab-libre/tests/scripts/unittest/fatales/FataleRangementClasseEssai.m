classdef FataleRangementClasseEssai < matlab.unittest.TestCase
%FATALERANGEMENTCLASSEESSAI Classe de test : assertion fatale dans TestClassTeardown.
%   Pour test_unittest : les rangements d'addTeardown de la classe passent
%   quand meme, puis la session s'arrete. Chaque etape s'inscrit dans le
%   journal global journalTests.
%
%   Exemple :
%      % runtests('FataleRangementClasseEssai')   % s'arrete sur la fatale
    methods (TestClassSetup)
        function preparerClasse(testCase)
            testCase.addTeardown(@noterEtape, 'demontage de classe');
        end
    end
    methods (TestClassTeardown)
        function rangerClasse(testCase)
            noterEtape('rangement de classe');
            testCase.fatalAssertTrue(false, 'diagnostic du rangement de classe');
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
