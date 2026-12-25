classdef EtapesEssaiPlugin < matlab.unittest.plugins.TestRunnerPlugin
% Note l'entrée et la sortie de chaque étape, et le contenu qu'elle nomme.
    properties
        Marque
    end
    methods
        function p = EtapesEssaiPlugin(marque), p.Marque = marque; end
        function noter(p, etape, d)
            global journalTests
            journalTests{end + 1} = [p.Marque etape ' ' d.Name];
        end
    end
    methods (Access = protected)
        function runSession(p, d)
            p.noter('>runSession', d);
            d.ResultDetails.append(['Session' p.Marque], numel(d.TestSuite));
            runSession@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            p.noter('<runSession', d);
        end
        function runTestSuite(p, d)
            p.noter(sprintf('>runTestSuite%d/%d', d.Group, d.NumGroups), d);
            runTestSuite@matlab.unittest.plugins.TestRunnerPlugin(p, d);
        end
        function runTestClass(p, d)
            p.noter('>runTestClass', d);
            runTestClass@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            p.noter('<runTestClass', d);
        end
        function setupSharedTestFixture(p, d)
            setupSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            p.noter(['setupShared ' d.Description], d);
        end
        function teardownSharedTestFixture(p, d)
            teardownSharedTestFixture@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            p.noter(['teardownShared ' d.Description], d);
        end
        function tc = createTestMethodInstance(p, d)
            tc = createTestMethodInstance@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            addlistener(tc, 'VerificationPassed', @(~, e) p.passe(e));
        end
        function setupTestMethod(p, d)
            p.noter('setupTestMethod', d);
            setupTestMethod@matlab.unittest.plugins.TestRunnerPlugin(p, d);
        end
        function runTest(p, d)
            p.noter('>runTest', d);
            runTest@matlab.unittest.plugins.TestRunnerPlugin(p, d);
            d.ResultDetails.append('Tests', {d.TestResult.Passed});
        end
        function runTestMethod(p, d)
            p.noter('runTestMethod', d);
            runTestMethod@matlab.unittest.plugins.TestRunnerPlugin(p, d);
        end
        function reportFinalizedSuite(p, d)
            p.noter(sprintf('fini %d', numel(d.TestResult)), d);
            reportFinalizedSuite@matlab.unittest.plugins.TestRunnerPlugin(p, d);
        end
    end
    methods (Access = private)
        function passe(p, e)
            global journalTests
            journalTests{end + 1} = [p.Marque 'passe ' class(e.ActualValue)];
        end
    end
end
