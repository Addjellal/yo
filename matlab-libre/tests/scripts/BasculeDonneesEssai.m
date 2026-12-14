classdef (ConstructOnLoad) BasculeDonneesEssai < event.EventData
%BASCULEDONNEESESSAI Des donnees d'evenement propres, pour test_classes.
    properties
        Valeur
    end
    methods
        function d = BasculeDonneesEssai(valeur)
            d.Valeur = valeur;
        end
    end
end
