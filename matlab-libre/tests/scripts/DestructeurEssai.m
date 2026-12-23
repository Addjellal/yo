classdef DestructeurEssai < handle
    % Un objet qui note sa fin dans la variable globale journalDestructeur.
    properties
        Nom = '?'
        Contenu = []
    end
    methods
        function o = DestructeurEssai(nom)
            if nargin > 0
                o.Nom = nom;
            end
        end
        function delete(o)
            global journalDestructeur
            journalDestructeur{end + 1} = [o.Nom sprintf('%d', isvalid(o))];
            if strcmp(o.Nom, 'fautif')
                error('essai:delete', 'delete en erreur');
            end
        end
    end
end
