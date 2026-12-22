function [modele, valeur] = matlibre_sl_modeleValeur(modele)
%MATLIBRE_SL_MODELEVALEUR Un modèle, et ce qu'il faut en garder.
%   [M,V] = MATLIBRE_SL_MODELEVALEUR(MODELE) rend le modèle M que désigne un
%   nom, et V : vide pour un modèle de la session, qui se relit par son nom,
%   ou le modèle lui-même s'il a été donné par valeur.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      [m, v] = matlibre_sl_modeleValeur(new_system('m'));
%      isempty(v)                        % 0
%
%   Voir aussi OPERPOINT, MATLIBRE_SL_MODELE.
    valeur = [];
    if isstruct(modele)
        valeur = modele;
    end
    modele = matlibre_sl_modele(modele);
end
