classdef (SharedTestFixtures = {matlab.unittest.fixtures.PathFixture('voisin')}) ...
        PartageRelatifEssai < matlab.unittest.TestCase
% Le dossier relatif se lit depuis celui qui porte « +partages ».
    methods (Test)
        function chemin(tc), tc.verifyTrue(contains(path, 'voisin')); end
    end
end
