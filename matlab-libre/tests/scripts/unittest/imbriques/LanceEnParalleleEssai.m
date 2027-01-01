classdef LanceEnParalleleEssai < matlab.unittest.TestCase
% Des tests qui lancent eux-mêmes des tests en parallèle, dans un autre
% dossier que le leur.
    properties (TestParameter)
        fois = {1, 2, 3, 4}
    end
    methods (Test)
        function dAutresTests(testCase, fois) %#ok<INUSD>
            ici = pwd;
            ailleurs = fullfile(fileparts(ici), 'parallele');
            l = testrunner("minimal");
            evalc('r = runInParallel(l, testsuite(ailleurs, IncludeSubfolders=true));');
            testCase.verifyTrue(~isempty(r) && all([r.Passed]));
            testCase.verifyEqual(pwd, ici);
        end
    end
end
