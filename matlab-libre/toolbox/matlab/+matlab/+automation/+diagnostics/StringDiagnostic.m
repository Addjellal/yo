classdef StringDiagnostic < matlab.automation.diagnostics.Diagnostic
%STRINGDIAGNOSTIC Diagnostic fait d'un texte.
%   D = matlab.automation.diagnostics.StringDiagnostic(TEXTE) : le
%   diagnostic que rend getDiagnosticFor dans une contrainte à soi, ou
%   qu'on donne à une qualification en dernier argument.
%
%   Exemple :
%      d = matlab.automation.diagnostics.StringDiagnostic('trop grand');
%      d.DiagnosticText    % 'trop grand'
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    methods
        function d = StringDiagnostic(texte)
            if nargin > 0
                if isstring(texte)
                    texte = strjoin(cellstr(texte), newline);
                end
                d.DiagnosticText = texte;
            end
        end
    end
end
