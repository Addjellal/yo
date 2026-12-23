classdef EstPairEssai < matlab.unittest.constraints.BooleanConstraint
%ESTPAIRESSAI Contrainte écrite par un utilisateur, pour test_unittest.
    methods
        function r = satisfiedBy(~, a), r = mod(a, 2) == 0; end
        function d = getDiagnosticFor(c, a)
            import matlab.unittest.diagnostics.StringDiagnostic
            if c.satisfiedBy(a), d = StringDiagnostic('EstPairEssai passed.');
            else, d = StringDiagnostic(sprintf('EstPairEssai failed: %d.', a)); end
        end
    end
    methods (Access = protected)
        function d = getNegativeDiagnosticFor(~, a)
            texte = sprintf('Negated EstPairEssai failed: %d.', a);
            d = matlab.unittest.diagnostics.StringDiagnostic(texte);
        end
    end
end
