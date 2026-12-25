function c = matlibre_sdi_couleur(rang)
%MATLIBRE_SDI_COULEUR La couleur du Ne signal d'un passage.
%   C = MATLIBRE_SDI_COULEUR(RANG) rend la couleur [r v b] du signal de
%   rang RANG, compté de 0 : les sept couleurs des courbes de MATLAB, tour
%   à tour.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      isequal(matlibre_sdi_couleur(0), matlibre_sdi_couleur(7))   % true
%
%   Voir aussi SIMULINK.SDI.SIGNAL.
    couleurs = [0 0.4470 0.7410; 0.8500 0.3250 0.0980; 0.9290 0.6940 0.1250; ...
                0.4940 0.1840 0.5560; 0.4660 0.6740 0.1880; 0.3010 0.7450 0.9330; ...
                0.6350 0.0780 0.1840];
    c = couleurs(mod(rang, 7) + 1, :);
end
