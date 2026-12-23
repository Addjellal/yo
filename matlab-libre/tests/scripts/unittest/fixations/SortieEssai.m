classdef (SharedTestFixtures = {matlab.unittest.fixtures.TemporaryFolderFixture}) ...
        SortieEssai < matlab.unittest.TestCase
% Laisse le dossier courant dans celui de la fixation, qui va disparaître.
    methods (Test)
        function sort(tc)
            f = tc.getSharedTestFixtures;
            cd(f.Folder)
            tc.verifyTrue(isfolder(pwd));
        end
    end
end
