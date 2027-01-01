classdef FichierOuvrier < handle
    %FICHIEROUVRIER Un objet « handle » qui tient un fichier ouvert.
    %   Détruit, il le ferme : la copie qu'en reçoit un ouvrier ne doit pas
    %   fermer celui de l'appelant.
    properties
        fid
        voisin
    end
    methods
        function o = FichierOuvrier(nom, voisin)
            o.fid = fopen(nom, 'w');
            if nargin > 1
                o.voisin = voisin;
            end
        end
        function delete(o)
            fclose(o.fid);
        end
    end
end
