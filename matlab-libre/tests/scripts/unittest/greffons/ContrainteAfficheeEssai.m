classdef ContrainteAfficheeEssai < matlab.unittest.constraints.Constraint
% Une contrainte à soi, dont le diagnostic ne se calcule qu'à la demande.
    methods
        function oui = satisfiedBy(~, valeur), oui = valeur > 10; end
        function d = getDiagnosticFor(~, valeur)
            d = matlab.automation.diagnostics.DisplayDiagnostic(valeur);
        end
    end
end
