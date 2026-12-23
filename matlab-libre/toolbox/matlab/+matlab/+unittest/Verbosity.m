classdef Verbosity
%VERBOSITY Ancien nom de matlab.automation.Verbosity.
%   matlab.unittest.Verbosity.None, Terse, Concise, Detailed et Verbose
%   valent les membres de même nom de matlab.automation.Verbosity, que
%   MATLAB nomme ainsi depuis R2023a.
%
%   Exemple :
%      double(matlab.unittest.Verbosity.Detailed)    % 3
%
%   Voir aussi MATLAB.AUTOMATION.VERBOSITY, MATLAB.UNITTEST.TESTCASE.
    properties (Constant)
        None = matlab.automation.Verbosity.None
        Terse = matlab.automation.Verbosity.Terse
        Concise = matlab.automation.Verbosity.Concise
        Detailed = matlab.automation.Verbosity.Detailed
        Verbose = matlab.automation.Verbosity.Verbose
    end
end
