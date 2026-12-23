classdef SortieSuiteEssai < matlab.unittest.TestCase
    methods (Test)
        function chezSoi(tc)
            tc.verifyEqual(pwd, fileparts(which('SortieSuiteEssai')));
        end
    end
end
