classdef FataleMesureEssai < matlab.unittest.TestCase
    methods (Test)
        function arrete(testCase)
            quadraticSolver(1, -3, 2);
            testCase.fatalAssertTrue(false)
        end
    end
end
