function [haut, bas] = matlibre_cases_bode()
%MATLIBRE_CASES_BODE Coupe la case courante en deux, pour un Bode.
%   [HAUT,BAS] = MATLIBRE_CASES_BODE() remplace l'axe courant par deux
%   axes qui se partagent sa place : le gain en haut, la phase en bas.
%   C'est ainsi que MATLAB dessine un diagramme de Bode dans une case de
%   SUBPLOT ou une tuile de TILEDLAYOUT sans déranger les autres.
%
%   Cette fonction est un utilitaire interne de la boîte à outils
%   Automatique : elle n'existe pas dans MATLAB.
%
%   Voir aussi BODE, MARGIN, SUBPLOT, AXES.
    remplace = gca;
    place = get(remplace, 'OuterPosition');
    parent = get(remplace, 'Parent');
    % Dans une disposition en tuiles, ils se partagent sa tuile.
    tuile = matlibre_tuile_partagee(remplace, 2, 1);
    delete(remplace);
    if ~isempty(tuile)
        haut = nexttile(tuile);
        bas = nexttile(tuile);
        return;
    end
    haut = axes('Parent', parent, 'OuterPosition', ...
                [place(1), place(2) + place(4) / 2, place(3), place(4) / 2]);
    bas = axes('Parent', parent, 'OuterPosition', ...
               [place(1), place(2), place(3), place(4) / 2]);
end
