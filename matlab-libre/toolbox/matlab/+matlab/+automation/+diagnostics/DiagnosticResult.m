classdef DiagnosticResult
%DIAGNOSTICRESULT Ce qu'a donné un diagnostic.
%   Le lanceur en range dans les données des événements d'un test et dans
%   les enregistrements de Details.DiagnosticRecord : DiagnosticText est le
%   texte du diagnostic ; Artifacts, vide, les fichiers qui l'accompagnent.
%
%   Exemple :
%      r = matlab.automation.diagnostics.DiagnosticResult('trop grand');
%      r.DiagnosticText    % 'trop grand'
%
%   Voir aussi MATLAB.AUTOMATION.DIAGNOSTICS.DIAGNOSTIC.
    properties (SetAccess = private)
        Artifacts = []
        DiagnosticText = ''
    end
    methods
        function r = DiagnosticResult(texte)
            if nargin > 0
                r.DiagnosticText = char(texte);
            end
        end
    end
end
