function bas = matlibre_borne_basse(ecart, bas)
%MATLIBRE_BORNE_BASSE La borne basse d'un taux, où l'écart reste fini.
%   BAS = MATLIBRE_BORNE_BASSE(ECART,BAS) relève BAS, un taux proche de -1,
%   jusqu'à ce que ECART(BAS) soit un nombre fini. Sur de longs flux,
%   1/(1+r)^k déborde près de -1, et FZERO refuse un encadrement dont une
%   borne donne l'infini.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_borne_basse(@(r) 1 / (1 + r) ^ 360, -0.9999)    % -0.8362
%
%   Voir aussi IRR, FZERO.
    while bas < 0 && ~isfinite(ecart(bas))
        bas = 2 * (1 + bas) - 1;
    end
end
