classdef ExempleGreffonEssai < matlab.unittest.TestCase
    methods (Test)
        function testOne(testCase)
            testCase.log(1, 'coucou');
            testCase.log(3, 'le detail');
            testCase.verifyEqual(5, 4, 'Values must be equal.')
            testCase.verifyTrue(true)
        end
        function testTwo(testCase)
            testCase.assertTrue(false)
        end
        function testThree(testCase)
            testCase.verifyEqual(7, 7)
        end
        function testFour(testCase)
            testCase.assumeTrue(false, 'pas ici')
        end
        function testFive(~)
            warning('essai:attention', 'attention');
            error('essai:casse', 'c''est <casse>');
        end
    end
end
