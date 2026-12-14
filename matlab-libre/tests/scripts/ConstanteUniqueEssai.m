classdef ConstanteUniqueEssai
%CONSTANTEUNIQUEESSAI Constantes evaluees une fois par classe.
%   Une constante poignee est la meme a chaque lecture ; une constante
%   tiree au hasard garde sa valeur.
%
%   Exemple :
%      ConstanteUniqueEssai.R == ConstanteUniqueEssai.R    % 1
    properties (Constant)
        H = containers.Map()
        R = rand
    end
    properties
        P = pi
    end
end
