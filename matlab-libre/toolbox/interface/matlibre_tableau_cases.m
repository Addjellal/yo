function [cases, genres, noms, lignes, choix] = matlibre_tableau_cases(T)
%MATLIBRE_TABLEAU_CASES Ce qu'un UITABLE montre d'une table.
%   [CASES,GENRES,NOMS,LIGNES,CHOIX] = MATLIBRE_TABLEAU_CASES(T) rend les
%   cases de la table T, une colonne par variable : un nombre ou un logique
%   tel quel, le texte du reste. GENRES a une lettre par case : 'v' pour une
%   valeur, 't' pour un texte qui se corrige, 'f' pour un texte figé (une
%   durée, une variable à plusieurs colonnes). NOMS et LIGNES sont les noms
%   des variables et des lignes ; CHOIX{K} les catégories de la variable K,
%   ou {} si elle n'est pas catégorielle.
%
%   Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      T = table([1; 2], {'a'; 'b'}, 'VariableNames', {'N', 'Nom'});
%      [c, g] = matlibre_tableau_cases(T);
%      c{2, 2}                         % 'b'
%      g                               % ['vt'; 'vt']
%
%   Voir aussi UITABLE, TABLE.
    noms = T.Properties.VariableNames;
    lignes = T.Properties.RowNames;
    m = height(T);
    n = numel(noms);
    cases = cell(m, n);
    genres = repmat('t', m, n);
    choix = cell(1, n);
    for j = 1:n
        v = T.(noms{j});
        choix{j} = {};
        if size(v, 2) ~= 1 || ndims(v) > 2
            genres(:, j) = 'f';
            for i = 1:m
                cases{i, j} = plusieurs(v(i, :));
            end
        elseif iscell(v)
            for i = 1:m
                [cases{i, j}, genres(i, j)] = seule(v{i});
            end
        elseif isnumeric(v) || islogical(v)
            genres(:, j) = 'v';
            for i = 1:m
                cases{i, j} = v(i);
            end
        else
            if iscategorical(v)
                choix{j} = reshape(categories(v), 1, []);
            elseif ~(isstring(v) || isdatetime(v))
                genres(:, j) = 'f';
            end
            for i = 1:m
                cases{i, j} = texte(v(i));
            end
        end
    end
end

function [c, g] = seule(x)
    g = 't';
    if (isnumeric(x) || islogical(x)) && isscalar(x)
        c = x;
        g = 'v';
    elseif ischar(x) || (isscalar(x) && (isstring(x) || iscategorical(x) || isdatetime(x)))
        c = texte(x);
    elseif isempty(x) && isnumeric(x)
        c = '';
    else
        c = texte(x);
        g = 'f';
    end
end

function t = texte(x)
    if ischar(x) && size(x, 1) <= 1
        t = x;
    elseif isscalar(x) && isstring(x)
        if ismissing(x), t = '<missing>'; else, t = char(x); end
    elseif isscalar(x) && iscategorical(x)
        t = char(cellstr(x));
    elseif isscalar(x) && (isdatetime(x) || isduration(x) || iscalendarduration(x))
        t = char(x);
    else
        t = [strjoin(string(size(x)), char(215)) ' ' class(x)];
        t = char(strjoin(t, ''));
    end
end

function t = plusieurs(x)
    if (isnumeric(x) || islogical(x)) && ~isempty(x)
        t = char(strjoin(string(x), '    '));
    else
        t = texte(x);
    end
end
