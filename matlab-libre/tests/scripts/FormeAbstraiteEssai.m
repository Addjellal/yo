classdef (Abstract) FormeAbstraiteEssai
%FORMEABSTRAITEESSAI Une classe abstraite, pour test_classes : une
%   propriete et trois methodes abstraites, declarees par leur seule
%   signature, sans corps ni « end ».
    properties (Abstract)
        Nom
    end
    properties
        Couleur = 'rouge'
    end
    methods (Abstract)
        a = aire(obj)
        [p, n] = mesures(obj, echelle)   % deux sorties
        dessinerEssai(obj)
    end
    methods
        function t = decrire(obj)
            t = sprintf('%s de surface %g', obj.Nom, aire(obj));
        end
    end
end
