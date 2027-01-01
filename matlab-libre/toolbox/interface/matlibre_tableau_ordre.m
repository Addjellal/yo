function ordre = matlibre_tableau_ordre(D, j, descendant)
%MATLIBRE_TABLEAU_ORDRE L'ordre des lignes d'un UITABLE trié par une colonne.
%   ORDRE = MATLIBRE_TABLEAU_ORDRE(D,J,DESCENDANT) range les lignes de D selon
%   sa colonne J, comme SORT ; à égalité, elles gardent leur ordre.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_tableau_ordre([4 9; 7 1; 2 3], 1, false)    % [3 1 2]
%
%   Voir aussi UITABLE, SORT, MATLIBRE_TABLEAU_VUE.
    if istable(D)
        v = D.(D.Properties.VariableNames{j});
    else
        v = D(:, j);
    end
    if iscell(v) && ~isempty(v) && isnumeric(v{1})
        v(cellfun(@isempty, v)) = {NaN};
        v = cellfun(@double, v);
    elseif iscell(v)
        v = string(v);
    end
    sens = 'ascend';
    if descendant
        sens = 'descend';
    end
    [~, ordre] = sort(v, 1, sens);
    ordre = reshape(ordre, 1, []);
end
