classdef (Abstract) Constraint
%CONSTRAINT Classe de base des contraintes de matlab.unittest.
%   verifyThat(TC, VALEUR, C) et ses formes assert, assume et fatalAssert
%   demandent à la contrainte C si VALEUR la satisfait. Une contrainte à
%   soi dérive de cette classe et écrit satisfiedBy(C, VALEUR), qui rend
%   un logique, et getDiagnosticFor(C, VALEUR), qui rend un
%   matlab.automation.diagnostics.Diagnostic. BOOLEANCONSTRAINT y ajoute
%   les opérateurs &, | et ~.
%
%   Exemple :
%      c = matlab.unittest.constraints.IsTrue;
%      isa(c, 'matlab.unittest.constraints.Constraint')    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.BOOLEANCONSTRAINT.
    methods (Abstract)
        tf = satisfiedBy(contrainte, valeur)
        diagnostic = getDiagnosticFor(contrainte, valeur)
    end
end
