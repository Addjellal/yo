classdef (Abstract) Diagnostic
%DIAGNOSTIC Classe de base des diagnostics de test.
%   Une contrainte de matlab.unittest.constraints rend un Diagnostic par
%   getDiagnosticFor ; DiagnosticText est le texte qu'écrit le lanceur.
%   STRINGDIAGNOSTIC en est la forme courante.
%
%   Exemple :
%      d = matlab.automation.diagnostics.StringDiagnostic('trop grand');
%      isa(d, 'matlab.automation.diagnostics.Diagnostic')    % 1
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.STRINGDIAGNOSTIC.
    properties (SetAccess = protected)
        DiagnosticText = ''
    end
end
