function t = matlibre_tableau_triables(D)
%MATLIBRE_TABLEAU_TRIABLES Les colonnes d'un UITABLE qui peuvent se trier.
%   T = MATLIBRE_TABLEAU_TRIABLES(D) a un logique par colonne de D, une
%   matrice, une cellule ou une table. Une colonne en cellule ne se trie que
%   si elle n'a que des nombres, ou que des textes ; une variable de table à
%   plusieurs colonnes ne se trie pas.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_tableau_triables({1, 'a', 2; 3, 'b', 'c'})   % [1 1 0]
%
%   Voir aussi UITABLE, MATLIBRE_TABLEAU_ORDRE.
    t = true(1, size(D, 2));
    for j = 1:numel(t)
        if istable(D)
            v = D.(D.Properties.VariableNames{j});
        elseif iscell(D)
            v = D(:, j);
        else
            continue
        end
        if size(v, 2) ~= 1 || ndims(v) > 2
            t(j) = false;
        elseif iscell(v)
            t(j) = all(cellfun(@(x) isnumeric(x) && numel(x) <= 1, v)) || ...
                   all(cellfun(@(x) ischar(x) || (isstring(x) && isscalar(x)), v));
        else
            t(j) = isnumeric(v) || islogical(v) || isstring(v) || iscategorical(v) || ...
                   isdatetime(v) || isduration(v);
        end
    end
end
