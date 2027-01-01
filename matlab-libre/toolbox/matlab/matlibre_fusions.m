function [g, lignes, variables] = matlibre_fusions(g, regleColonnes, regleLignes)
%MATLIBRE_FUSIONS Applique les règles des cases fusionnées à une grille.
%   [G,L,V] = MATLIBRE_FUSIONS(G,RC,RL) déplace, recopie ou refuse la valeur
%   des cases fusionnées sur plusieurs colonnes (RC : 'placeleft',
%   'placeright', 'duplicate', 'omitrow', 'error') et sur plusieurs lignes
%   (RL : 'placetop', 'placebottom', 'duplicate', 'omitvar', 'error'). L et V
%   sont les rangées et les variables à omettre.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      g = struct('Genre', [1 0], 'Nombre', [5 0], 'Ligne', 1, 'Colonne', 1, ...
%                 'Lignes', 1, 'Fusions', [1 1 1 2]);
%      g = matlibre_fusions(g, 'duplicate', 'placetop');
%      g.Nombre          % [5 5]
%
%   Voir aussi READTABLE, READMATRIX, READCELL.
    lignes = false(size(g.Genre, 1), 1);
    variables = false(1, size(g.Genre, 2));
    for k = 1:size(g.Fusions, 1)
        f = g.Fusions(k, :);
        i = find(g.Lignes >= f(1) & g.Lignes <= f(3));
        j = (max(f(2), g.Colonne):min(f(4), g.Colonne + size(g.Genre, 2) - 1)) - g.Colonne + 1;
        if isempty(i) || isempty(j), continue, end
        if f(4) > f(2)
            switch regleColonnes
                case 'error'
                    error('MATLAB:spreadsheet:sheet:mergedCells', ...
                          'The data has cells merged across columns in row %d.', f(1));
                case 'omitrow'
                    lignes(i) = true;
                case 'duplicate'
                    g = poser(g, i(1), j(1), i(1), j);
                case 'placeright'
                    g = deplacer(g, i(1), j(1), i(1), j(end));
            end
        end
        if f(3) > f(1)
            switch regleLignes
                case 'error'
                    error('MATLAB:spreadsheet:sheet:mergedCells', ...
                          'The data has cells merged across rows in row %d.', f(1));
                case 'omitvar'
                    variables(j) = true;
                case 'duplicate'
                    for c = j, g = poser(g, i(1), c, i, c); end
                case 'placebottom'
                    for c = j, g = deplacer(g, i(1), c, i(end), c); end
            end
        end
    end
end

function g = poser(g, i0, j0, i, j)
    g.Genre(i, j) = g.Genre(i0, j0);
    g.Nombre(i, j) = g.Nombre(i0, j0);
end

function g = deplacer(g, i0, j0, i, j)
    if i0 == i && j0 == j, return, end
    g = poser(g, i0, j0, i, j);
    g.Genre(i0, j0) = 0;
    g.Nombre(i0, j0) = 0;
end
