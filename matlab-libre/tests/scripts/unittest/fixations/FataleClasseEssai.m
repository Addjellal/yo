classdef FataleClasseEssai < matlab.unittest.TestCase
    methods (TestClassSetup)
        function poser(tc), tc.fatalAssertFail('fini'); end
    end
    methods (Test)
        function un(tc), tc.verifyTrue(true); end
    end
end
