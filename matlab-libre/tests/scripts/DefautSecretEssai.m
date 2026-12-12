classdef DefautSecretEssai
%DEFAUTSECRETESSAI Valeur par defaut qui lit une constante privee d'autrui.
%   Refusee d'ou qu'on construise l'objet, meme d'une methode de la classe
%   proprietaire de la constante.
%
%   Exemple :
%      SecretConstanteEssai.lire()    % 7
    properties
        x = SecretConstanteEssai.K
    end
end
