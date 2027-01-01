classdef SolverTest < matlab.unittest.TestCase
    methods(Test)
        function testRealSolution(testCase)
            actSolution = quadraticSolver(1,-3,2);
            testCase.verifyEqual(actSolution,[2 1])
        end
        function testImaginarySolution(testCase)
            actSolution = quadraticSolver(1,2,10);
            testCase.verifyEqual(actSolution,[-1+3i -1-3i])
        end
        function nonnumericInput(testCase)
            testCase.verifyError(@() quadraticSolver(1,"-3",2), ...
                "quadraticSolver:InputMustBeNumeric")
        end
    end
end
