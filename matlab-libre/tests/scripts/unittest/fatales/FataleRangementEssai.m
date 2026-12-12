classdef FataleRangementEssai < matlab.unittest.TestCase
%FATALERANGEMENTESSAI Classe de test : assertion fatale dans TestMethodTeardown.
%   Pour test_unittest : le rangement ne passe qu'une fois, son diagnostic
%   ne s'ecrit qu'une fois, les rangements d'addTeardown et de la classe
%   passent. Chaque etape s'inscrit dans le journal global journalTests.
%
%   Exemple :
%      % runtests('FataleRangementEssai')   % s'arrete sur l'assertion fatale
    methods (TestClassSetup)
        function preparerClasse(testCase)
            testCase.addTeardown(@noterEtape, 'demontage de classe');
        end
    end
    methods (TestMethodSetup)
        function preparer(testCase)
            testCase.addTeardown(@noterEtape, 'demontage');
        end
    end
    methods (TestMethodTeardown)
        function ranger(testCase)
            noterEtape('rangement');
            testCase.fatalAssertTrue(false, 'diagnostic du rangement');
        end
        function rangerAussi(~)
            noterEtape('second rangement');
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
