classdef AutreLieuEssai < matlab.unittest.TestCase
% La meme chose depuis un autre dossier que LieuEssai.
    properties (TestParameter)
        rang = num2cell(1:12)
    end
    methods (Test)
        function dossier(testCase, rang)
            for k = 1:5
                testCase.verifyTrue(isfile('AutreLieuEssai.m'));
                pause(0.0005 * mod(rang, 2))
                testCase.verifyFalse(isfile('LieuEssai.m'));
            end
        end
    end
end
