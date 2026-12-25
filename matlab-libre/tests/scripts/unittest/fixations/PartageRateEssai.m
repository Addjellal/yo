classdef (SharedTestFixtures = {FixationEssai('d'), FixationRateeEssai}) PartageRateEssai < ...
        matlab.unittest.TestCase
    methods (Test)
        function un(tc), tc.verifyFail('ne tourne pas'); end
        function deux(tc), tc.verifyFail('ne tourne pas'); end
    end
end
