classdef FixationRateeEssai < matlab.unittest.fixtures.Fixture
% Son installation échoue après avoir posé un rangement.
    methods
        function setup(f)
            global journalTests
            journalTests{end + 1} = 'setup ratee';
            addTeardown(f, @() noter('rangement ratee'));
            error('essai:fixation', 'installation ratée');
        end
        function teardown(~)
            noter('teardown ratee');
        end
    end
end

function noter(texte)
global journalTests
journalTests{end + 1} = texte;
end
