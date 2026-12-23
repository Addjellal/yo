classdef AleaEssai < matlab.unittest.TestCase
%ALEAESSAI Parametres de classe et de methode, pour test_unittest.
%
%   Exemple :
%      % runtests('AleaEssai')
%
%   Voir aussi RUNTESTS.
    properties (ClassSetupParameter)
        generateur = {'g1', 'g2'}
    end
    properties (MethodSetupParameter)
        graine = {0, 123}
    end
    properties (TestParameter)
        dim = struct('petit', 1, 'grand', 3)
    end
    properties
        Etat = ''
    end
    methods (TestClassSetup)
        function classe(tc, generateur)
            global journalTests
            journalTests{end + 1} = ['classe ' generateur];
            tc.Etat = generateur;
        end
    end
    methods (TestMethodSetup)
        function methode(tc, graine)
            tc.Etat = sprintf('%s/%d', tc.Etat, graine);
        end
    end
    methods (Test)
        function simple(tc)
            tc.verifyMatches(tc.Etat, '^g\d/\d+$');
        end
        function etat(tc, dim, graine, generateur)
            tc.verifyEqual(tc.Etat, sprintf('%s/%d', generateur, graine));
            tc.verifyGreaterThan(dim, 0);
        end
    end
end
