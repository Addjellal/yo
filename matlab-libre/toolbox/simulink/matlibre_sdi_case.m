function place = matlibre_sdi_case(r, c)
%MATLIBRE_SDI_CASE Une case de la grille des tracés de l'inspecteur.
%   P = MATLIBRE_SDI_CASE(R,C) vérifie que la ligne R et la colonne C sont
%   des entiers de 1 à 8 et rend [R C].
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_sdi_case(2, 1)       % [2 1]
%
%   Voir aussi SIMULINK.SDI.SETSUBPLOTLAYOUT.
    for v = {r, c}
        if ~(isnumeric(v{1}) && isscalar(v{1}) && any(v{1} == 1:8))
            error('MatLibre:sdi:Valeur', ...
                  'Subplot rows and columns must be integers between 1 and 8.');
        end
    end
    place = [double(r), double(c)];
end
