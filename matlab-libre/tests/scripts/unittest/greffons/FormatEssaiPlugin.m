classdef FormatEssaiPlugin < matlab.unittest.plugins.TestRunnerPlugin
% L'exemple de la page « Generate Custom Output Format ».
    properties (Access = private)
        Stream
    end
    methods
        function p = FormatEssaiPlugin(stream)
            if ~nargin
                stream = matlab.automation.streams.ToStandardOutput;
            end
            validateattributes(stream, {'matlab.automation.streams.OutputStream'}, {})
            p.Stream = stream;
        end
    end
    methods (Access = protected)
        function runTestSuite(plugin, pluginData)
            plugin.Stream.print('--- NEW TEST SESSION\n');
            runTestSuite@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
        function reportFinalizedResult(plugin, pluginData)
            r = pluginData.TestResult;
            if r.Passed
                etat = 'PASSED';
            elseif r.Failed
                etat = 'FAILED';
            elseif r.Incomplete
                etat = 'SKIPPED';
            end
            plugin.Stream.print('### %s ### - %s %d\n', etat, r.Name, pluginData.Index);
            reportFinalizedResult@matlab.unittest.plugins.TestRunnerPlugin(plugin, pluginData);
        end
    end
end
