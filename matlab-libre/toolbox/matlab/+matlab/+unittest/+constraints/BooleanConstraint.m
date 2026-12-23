classdef (Abstract) BooleanConstraint < matlab.unittest.constraints.Constraint
%BOOLEANCONSTRAINT Contrainte qui se combine par &, | et ~.
%   C1 & C2 veut les deux contraintes, C1 | C2 l'une ou l'autre, ~C le
%   contraire de C. Une contrainte à soi dérive de cette classe et écrit,
%   outre satisfiedBy et getDiagnosticFor, la méthode protégée
%   getNegativeDiagnosticFor(C, VALEUR), le diagnostic de ~C.
%
%   Exemple :
%      c = matlab.unittest.constraints.HasLength(2) | matlab.unittest.constraints.IsEmpty;
%      c.satisfiedBy([1 2])    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.CONSTRAINT.
    methods (Abstract, Access = protected)
        diagnostic = getNegativeDiagnosticFor(contrainte, valeur)
    end
    methods (Sealed)
        function c = and(c1, c2)
            c = matlab.unittest.internal.ContrainteComposee('and', {c1, c2});
        end
        function c = or(c1, c2)
            c = matlab.unittest.internal.ContrainteComposee('or', {c1, c2});
        end
        function c = not(c1)
            c = matlab.unittest.internal.ContrainteComposee('not', {c1});
        end
    end
    methods (Sealed, Hidden)
        function diagnostic = diagnosticNie(contrainte, valeur)
            diagnostic = contrainte.getNegativeDiagnosticFor(valeur);
        end
    end
end
