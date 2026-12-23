classdef DestructeurFilleEssai < DestructeurEssai
    % Son delete s'ajoute à celui de sa superclasse. EXPLICITE appelle le
    % second lui-même, qui ne passe pourtant qu'une fois.
    properties
        Explicite = false
    end
    methods
        function o = DestructeurFilleEssai(nom, explicite)
            o@DestructeurEssai(nom);
            if nargin > 1
                o.Explicite = explicite;
            end
            if strcmp(nom, 'rate')
                error('essai:construction', 'construction en erreur');
            end
        end
    end
    methods (Access = protected)
        function delete(o)
            global journalDestructeur
            journalDestructeur{end + 1} = ['fille ' o.Nom];
            if o.Explicite
                delete@DestructeurEssai(o);
                journalDestructeur{end + 1} = 'suite';
            end
        end
    end
end
