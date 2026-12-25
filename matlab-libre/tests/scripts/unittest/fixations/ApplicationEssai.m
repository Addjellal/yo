classdef ApplicationEssai < matlab.unittest.TestCase
% applyFixture dans une classe et dans un test, et ses rangements.
    methods (TestClassSetup)
        function classe(tc), tc.applyFixture(FixationEssai('classe')); end
    end
    methods (Test)
        function passe(tc)
            tc.addTeardown(@() tc.applyFixture(FixationEssai('tard')));
            f = tc.applyFixture(FixationEssai('test'));
            tc.verifyEqual(f.Nom, 'test');
        end
        function rate(tc)
            tc.applyFixture(FixationRateeEssai);
            tc.verifyFail('on ne vient pas ici');
        end
        function dossier(tc)
            f = tc.applyFixture(matlab.unittest.fixtures.WorkingFolderFixture);
            tc.verifyEqual(pwd, f.Folder);
            tc.verifyTrue(isfolder(tc.createTemporaryFolder));
        end
    end
end
