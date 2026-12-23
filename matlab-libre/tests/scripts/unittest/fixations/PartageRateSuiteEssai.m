classdef (SharedTestFixtures = {FixationRateeEssai}) PartageRateSuiteEssai < ...
        matlab.unittest.TestCase
% Reprend la fixation que PartageRateEssai n'a pu installer.
    methods (Test)
        function trois(tc), tc.verifyFail('ne tourne pas'); end
    end
end
