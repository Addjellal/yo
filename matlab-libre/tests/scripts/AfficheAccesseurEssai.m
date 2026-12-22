classdef AfficheAccesseurEssai
%AFFICHEACCESSEURESSAI Des proprietes que leurs accesseurs calculent.
%   Pour les tests : l'affichage d'un objet appelle les accesseurs get, et
%   passe sous silence la propriete dont l'accesseur echoue.
%
%   Exemple :
%      a = AfficheAccesseurEssai()      % cote, aire et texte
    properties
        cote = 2
    end
    properties (Dependent)
        aire
        perdue
    end
    properties
        texte = 'a'
    end
    methods
        function v = get.aire(o), v = o.cote ^ 2; end
        function v = get.perdue(~), error('Essai:perdue', 'rien'); end
        function v = get.texte(o), v = ['[' o.texte ']']; end
    end
end
