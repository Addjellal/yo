classdef DisplayDiagnostic < matlab.automation.diagnostics.Diagnostic
%DISPLAYDIAGNOSTIC Diagnostic fait d'une valeur affichée.
%   D = matlab.automation.diagnostics.DisplayDiagnostic(VALEUR) :
%   DIAGNOSE(D) met dans D.DiagnosticText la valeur telle que l'affiche
%   MatLibre. D.Value est la valeur.
%
%   Exemple :
%      d = matlab.automation.diagnostics.DisplayDiagnostic([1 2 3]);
%      diagnose(d);
%      strtrim(d.DiagnosticText)    % '1     2     3'
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.DIAGNOSTIC, DISP.
    properties (SetAccess = private)
        Value = []
    end
    methods
        function d = DisplayDiagnostic(valeur)
            d.Value = valeur;
        end
        function diagnose(d)
            v = d.Value; %#ok<NASGU>
            d.DiagnosticText = regexprep(evalc('disp(v)'), '\n$', '');
        end
    end
end
