classdef StringDiagnostic < matlab.automation.diagnostics.StringDiagnostic
%STRINGDIAGNOSTIC Diagnostic fait d'un texte, sous son ancien nom.
%   matlab.unittest.diagnostics.StringDiagnostic(TEXTE) vaut
%   matlab.automation.diagnostics.StringDiagnostic(TEXTE).
%
%   Exemple :
%      d = matlab.unittest.diagnostics.StringDiagnostic('trop grand');
%      d.DiagnosticText    % 'trop grand'
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.STRINGDIAGNOSTIC.
    methods
        function d = StringDiagnostic(varargin)
            d@matlab.automation.diagnostics.StringDiagnostic(varargin{:});
        end
    end
end
