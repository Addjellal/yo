classdef CompteurEssai < handle
% Une classe mesuree par test_couverture_tests.
    properties
        Valeur = 0
    end
    properties (Dependent)
        Double
    end
    methods
        function c = CompteurEssai(depart)
            if nargin > 0
                c.Valeur = depart;
            end
        end
        function avancer(c)
            c.Valeur = c.Valeur + 1;
        end
        function d = get.Double(c)
            d = 2 * c.Valeur;
        end
        function reculer(c)
            c.Valeur = c.Valeur - 1;
        end
    end
    methods (Static)
        function c = neuf()
            c = CompteurEssai(5);
        end
    end
end
