classdef (Abstract) ContrainteSimple < matlab.unittest.constraints.BooleanConstraint
%CONTRAINTESIMPLE Base des contraintes que fournit MatLibre.
%   Les contraintes de matlab.unittest.constraints qui se combinent par
%   &, | et ~ en dérivent : evaluerContrainte les évalue et en écrit le
%   diagnostic, d'après leur nom et leurs propriétés.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsReal;
%      isa(c, 'matlab.unittest.internal.ContrainteSimple')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.BOOLEANCONSTRAINT.
    methods
        function tf = satisfiedBy(contrainte, valeur)
            tf = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, false);
        end
        function diagnostic = getDiagnosticFor(contrainte, valeur)
            [~, lignes] = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, false);
            diagnostic = matlab.automation.diagnostics.StringDiagnostic(strjoin(lignes, newline));
        end
    end
    methods (Access = protected)
        function diagnostic = getNegativeDiagnosticFor(contrainte, valeur)
            [~, lignes] = matlab.unittest.internal.evaluerContrainte(contrainte, valeur, true);
            diagnostic = matlab.automation.diagnostics.StringDiagnostic(strjoin(lignes, newline));
        end
    end
end
