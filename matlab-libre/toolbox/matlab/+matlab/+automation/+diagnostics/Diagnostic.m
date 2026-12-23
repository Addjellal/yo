classdef (Abstract) Diagnostic < handle & matlab.mixin.Heterogeneous
%DIAGNOSTIC Classe de base des diagnostics de test.
%   Une contrainte de matlab.unittest.constraints rend un Diagnostic par
%   getDiagnosticFor, et une qualification, LOG ou onFailure en prennent un
%   en argument. DiagnosticText est le texte qu'écrit le lanceur. Le sien
%   dérive de cette classe et définit DIAGNOSE(D), qui pose
%   D.DiagnosticText ; le lanceur l'appelle quand il a besoin du texte.
%   STRINGDIAGNOSTIC et FUNCTIONHANDLEDIAGNOSTIC en sont les formes
%   courantes ; matlab.automation.diagnostics.Diagnostic.join(A, B...) fait
%   un tableau de diagnostics de textes, de fonctions et d'autres valeurs.
%
%   Exemple :
%      d = matlab.automation.diagnostics.StringDiagnostic('trop grand');
%      isa(d, 'matlab.automation.diagnostics.Diagnostic')    % 1
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.STRINGDIAGNOSTIC, MATLAB.UNITTEST.TESTCASE.
    properties (SetAccess = protected)
        DiagnosticText = ''
    end
    methods
        function diagnose(diagnostic) %#ok<MANU>
            % Rien par défaut : le texte est déjà là.
        end
    end
    methods (Static, Sealed)
        function diagnostics = join(varargin)
            diagnostics = matlab.automation.diagnostics.Diagnostic.empty(1, 0);
            for k = 1:numel(varargin)
                v = varargin{k};
                if isa(v, 'matlab.automation.diagnostics.Diagnostic')
                    v = reshape(v, 1, []);
                elseif ischar(v) || isstring(v)
                    v = matlab.automation.diagnostics.StringDiagnostic(v);
                elseif isa(v, 'function_handle')
                    v = matlab.automation.diagnostics.FunctionHandleDiagnostic(v);
                else
                    v = matlab.automation.diagnostics.DisplayDiagnostic(v);
                end
                diagnostics = [diagnostics, v]; %#ok<AGROW>
            end
        end
    end
end
