classdef CompteurOuvrier < handle
    %COMPTEUROUVRIER Un objet « handle » que test_parallele envoie aux ouvriers.
    %   Détruit, il compte sa mort dans TEMOIN : celle d'une copie, chez un
    %   ouvrier, n'atteint que la copie du témoin.
    properties
        n = 0
        voisin = []
        temoin = []
    end
    methods
        function incrementer(o)
            o.n = o.n + 1;
        end
        function delete(o)
            if ~isempty(o.temoin)
                o.temoin.n = o.temoin.n + 1;
            end
        end
    end
end
