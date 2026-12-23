classdef GardeeEssai < matlab.unittest.TestCase
% Garde sa fixation dans une propriété, et compte ses objets détruits.
    properties
        Fixation
    end
    methods (TestClassSetup)
        function poser(tc), tc.Fixation = tc.applyFixture(FixationEssai('gardee')); end
    end
    methods (Test)
        function un(tc), tc.verifyClass(tc.Fixation, 'FixationEssai'); end
    end
    methods
        function delete(~)
            global journalTests
            journalTests{end + 1} = 'delete';
        end
    end
end
