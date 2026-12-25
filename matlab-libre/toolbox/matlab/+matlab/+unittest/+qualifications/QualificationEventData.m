classdef QualificationEventData < event.EventData
%QUALIFICATIONEVENTDATA Données d'un événement de qualification.
%   Ce que reçoit un écouteur de VerificationFailed, AssertionPassed... :
%   ActualValue, la valeur vérifiée ; Constraint, la contrainte de
%   verifyThat, vide pour les autres qualifications ; TestDiagnostic, le
%   diagnostic donné en argument ; TestDiagnosticResults et
%   FrameworkDiagnosticResults, le texte de ce diagnostic et de celui du
%   cadre (matlab.automation.diagnostics.DiagnosticResult) ; Stack, la
%   pile des appels (file, name, line).
%
%   Exemple :
%      tc = matlab.unittest.TestCase.forInteractiveUse;
%      e = addlistener(tc, 'VerificationPassed', @(~, d) disp(d.ActualValue));
%      verifyEqual(tc, 7, 7)    % 7, puis Verification passed.
%
%   Voir aussi MATLAB.UNITTEST.TESTCASE, ADDLISTENER, EVENT.EVENTDATA.
    properties (SetAccess = immutable)
        ActualValue = []
        Constraint = []
        TestDiagnostic = ''
        TestDiagnosticResults = matlab.automation.diagnostics.DiagnosticResult.empty(1, 0)
        FrameworkDiagnosticResults = matlab.automation.diagnostics.DiagnosticResult.empty(1, 0)
        Stack = struct('file', {}, 'name', {}, 'line', {})
    end
    methods
        function d = QualificationEventData(entree, args)
            if nargin == 0
                return;
            end
            if ~isempty(args) && ~endsWith(entree.CadreQualification, 'Fail')
                d.ActualValue = args{1};
            end
            if numel(args) > 1 && isa(args{2}, 'matlab.unittest.constraints.Constraint')
                d.Constraint = args{2};
            end
            for t = entree.TestDiagnosticResults
                d.TestDiagnostic = t{1};
                d.TestDiagnosticResults(end + 1) = ...
                    matlab.automation.diagnostics.DiagnosticResult(t{1});
            end
            for t = entree.FrameworkDiagnosticResults
                d.FrameworkDiagnosticResults(end + 1) = ...
                    matlab.automation.diagnostics.DiagnosticResult(t{1});
            end
            d.Stack = entree.Stack;
        end
    end
end
