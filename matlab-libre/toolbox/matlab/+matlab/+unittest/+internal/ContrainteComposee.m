classdef ContrainteComposee < matlab.unittest.constraints.BooleanConstraint
%CONTRAINTECOMPOSEE Ce que rendent C1 & C2, C1 | C2 et ~C.
%   Genre vaut 'and', 'or' ou 'not', Conditions les contraintes reliées.
%   ~(C1 & C2) se lit ~C1 | ~C2, et de même pour |.
%
%   Exemple :
%      c = ~matlab.unittest.constraints.IsEmpty;
%      c.satisfiedBy(5)    % 1
%
%   Voir aussi MATLAB.UNITTEST.CONSTRAINTS.BOOLEANCONSTRAINT.
    properties (SetAccess = immutable)
        Genre
        Conditions
    end
    methods
        function c = ContrainteComposee(genre, conditions)
            for k = 1:numel(conditions)
                if ~isa(conditions{k}, 'matlab.unittest.constraints.BooleanConstraint')
                    error('MatLibre:unittest:contrainte', ...
                          'The operators &, | and ~ combine BooleanConstraint objects.');
                end
            end
            c.Genre = genre;
            c.Conditions = conditions;
        end
        function tf = satisfiedBy(c, valeur)
            tf = matlab.unittest.internal.evaluer(c, valeur, false);
        end
        function diagnostic = getDiagnosticFor(c, valeur)
            diagnostic = texteDe(c, valeur, false);
        end
    end
    methods (Access = protected)
        function diagnostic = getNegativeDiagnosticFor(c, valeur)
            diagnostic = texteDe(c, valeur, true);
        end
    end
end

function d = texteDe(c, valeur, nie)
    [ok, lignes] = matlab.unittest.internal.evaluer(c, valeur, nie);
    if ok
        lignes = {'The value satisfies the constraint.'};
    end
    d = matlab.automation.diagnostics.StringDiagnostic(strjoin(lignes, newline));
end
