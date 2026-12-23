classdef (Abstract) ContrainteSeule < matlab.unittest.constraints.Constraint
%CONTRAINTESEULE Base des contraintes qui ne se combinent pas.
%   Throws, IssuesWarnings et IssuesNoWarnings lancent une fonction : elles
%   dérivent de Constraint seul, sans &, | ni ~.
%
%   Exemple :
%      c = matlab.unittest.constraints.Throws('a:b');
%      isa(c, 'matlab.unittest.constraints.BooleanConstraint')    % 0
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    methods
        function tf = satisfiedBy(contrainte, valeur)
            tf = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, false);
        end
        function diagnostic = getDiagnosticFor(contrainte, valeur)
            [~, lignes] = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, false);
            diagnostic = matlab.automation.diagnostics.StringDiagnostic(strjoin(lignes, newline));
        end
    end
end
