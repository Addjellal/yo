classdef (SharedTestFixtures = {FixationEssai('c'), FixationEssai('b')}) ...
        PartageTroisEssai < matlab.unittest.TestCase
    methods (Test)
        function noms(tc)
            global journalTests
            f = tc.getSharedTestFixtures('FixationEssai');
            journalTests{end + 1} = ['PartageTroisEssai ' strjoin(sort({f.Nom}), '')];
            % Avec 'refaire' en tête du journal, needsReset répond oui.
            for k = 1:numel(f), changer(f(k), strcmp(journalTests{1}, 'refaire')); end
            tc.verifyClass(tc.getSharedTestFixtures, 'FixationEssai');
        end
    end
end
