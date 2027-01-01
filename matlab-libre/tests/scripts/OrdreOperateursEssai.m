classdef OrdreOperateursEssai
%ORDREOPERATEURSESSAI  Des operateurs qui ecrivent leur ordre, pour test_recursion.
%   C = ORDREOPERATEURSESSAI(NOM) porte un nom ; « a + b » rend '(a+b)', « a' » rend
%   « a' » : le nom du resultat dit dans quel ordre on les a appeles.
%
%   Exemple :
%      c = OrdreOperateursEssai('a') + OrdreOperateursEssai('b');
%      c.nom    % '(a+b)'
%
%   Voir aussi TEST_RECURSION.

    properties
        nom
    end
    methods
        function c = OrdreOperateursEssai(nom)
            c.nom = nom;
        end
        function r = plus(a, b)
            r = OrdreOperateursEssai(['(' a.nom '+' b.nom ')']);
        end
        function r = ctranspose(a)
            r = OrdreOperateursEssai([a.nom '''']);
        end
    end
end
