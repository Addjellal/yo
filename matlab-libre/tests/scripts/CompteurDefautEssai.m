classdef CompteurDefautEssai < handle
%COMPTEURDEFAUTESSAI Objet poignee pris comme valeur par defaut.
%   Pour DefautUniqueEssai : un seul objet, partage par toutes les
%   instances de la classe qui le prend par defaut.
%
%   Exemple :
%      c = CompteurDefautEssai();
%      c.N    % 0
    properties
        N = 0
    end
end
