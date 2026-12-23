classdef FunctionHandleDiagnostic < matlab.automation.diagnostics.Diagnostic
%FUNCTIONHANDLEDIAGNOSTIC Diagnostic fait de ce qu'écrit une fonction.
%   D = matlab.automation.diagnostics.FunctionHandleDiagnostic(FONCTION) :
%   DIAGNOSE(D) lance FONCTION, sans argument, et met dans D.DiagnosticText
%   ce qu'elle écrit. D.Fcn est la fonction.
%
%   Exemple :
%      d = matlab.automation.diagnostics.FunctionHandleDiagnostic(@() disp('vu'));
%      diagnose(d);
%      strtrim(d.DiagnosticText)    % 'vu'
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.DIAGNOSTIC, FUNCTION_HANDLE.
    properties (SetAccess = private)
        Fcn
    end
    methods
        function d = FunctionHandleDiagnostic(fonction)
            if ~isa(fonction, 'function_handle')
                error('MatLibre:unittest:diagnostic', 'The input must be a function handle.');
            end
            d.Fcn = fonction;
        end
        function diagnose(d)
            f = d.Fcn; %#ok<NASGU>
            d.DiagnosticText = evalc('f()');
        end
    end
end
