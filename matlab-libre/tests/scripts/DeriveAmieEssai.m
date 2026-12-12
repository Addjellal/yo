classdef DeriveAmieEssai
%DERIVEAMIEESSAI Valeur par defaut qui lit une constante d'une classe amie.
%   La valeur par defaut s'evalue avec les droits de la classe, non avec
%   ceux de qui la construit.
%
%   Exemple :
%      DeriveAmieEssai().x    % 5
    properties
        x = ConstanteAmieEssai.K
    end
end
