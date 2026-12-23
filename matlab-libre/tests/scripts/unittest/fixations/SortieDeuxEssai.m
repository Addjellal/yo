classdef (SharedTestFixtures = {matlab.unittest.fixtures.TemporaryFolderFixture}) ...
        SortieDeuxEssai < matlab.unittest.TestCase
% Garde la fixation de SortieEssai, mais non son dossier courant.
    methods (Test)
        function chezSoi(tc)
            tc.verifyEqual(pwd, fileparts(which('SortieDeuxEssai')));
        end
    end
end
