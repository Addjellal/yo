function V = matlibre_tableau_vue(D, lignes, colonnes)
%MATLIBRE_TABLEAU_VUE Les données d'un UITABLE, dans l'ordre de l'écran.
%   V = MATLIBRE_TABLEAU_VUE(D,LIGNES,COLONNES) rend D, une matrice, une
%   cellule ou une table, ses lignes et ses colonnes rangées dans cet ordre.
%   Un ordre vide laisse celui de D ; une colonne qui n'a qu'un nom, et pas
%   de données, n'y est pas.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_tableau_vue([4 9; 7 1; 2 3], [3 1 2], [])   % [2 3; 4 9; 7 1]
%
%   Voir aussi UITABLE, MATLIBRE_TABLEAU_ORDRE.
    V = D;
    if ~isempty(lignes)
        V = V(lignes, :);
    end
    if ~isempty(colonnes)
        V = V(:, colonnes(colonnes <= size(V, 2)));
    end
end
