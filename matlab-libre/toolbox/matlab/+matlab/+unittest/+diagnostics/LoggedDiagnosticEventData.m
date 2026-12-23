classdef LoggedDiagnosticEventData < event.EventData
%LOGGEDDIAGNOSTICEVENTDATA Données de l'événement DiagnosticLogged d'un test.
%   Ce que reçoit un écouteur de DiagnosticLogged, que déclenche LOG :
%   Verbosity, le niveau ; Timestamp, la date ; Diagnostic, ce qui a été
%   donné à LOG ; DiagnosticResults, son texte
%   (matlab.automation.diagnostics.DiagnosticResult) ; Stack, la pile des
%   appels.
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      e = addlistener(tc, 'DiagnosticLogged', @(~, d) disp(d.Diagnostic));
%      log(tc, 3, 'vu')    % vu
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, ADDLISTENER, MATLAB.AUTOMATION.VERBOSITY.
    properties (SetAccess = immutable)
        Verbosity = []
        Timestamp = []
        Diagnostic = ''
        Stack = struct('file', {}, 'name', {}, 'line', {})
        DiagnosticResults = matlab.automation.diagnostics.DiagnosticResult.empty(1, 0)
    end
    methods
        function d = LoggedDiagnosticEventData(entree, diagnostic)
            if nargin == 0
                return;
            end
            d.Verbosity = entree.Verbosity;
            d.Timestamp = entree.Timestamp;
            d.Diagnostic = diagnostic;
            d.Stack = entree.Stack;
            d.DiagnosticResults = matlab.automation.diagnostics.DiagnosticResult( ...
                entree.LoggedDiagnosticResult{1});
        end
    end
end
