function b = matlibre_accumuler(rangs, donnees, taille, f, remplissage, creux)
%MATLIBRE_ACCUMULER Le travail d'ACCUMARRAY quand ce n'est pas une somme de doubles.
%   B = MATLIBRE_ACCUMULER(RANGS,DONNEES,TAILLE,F,REMPLISSAGE,CREUX) applique F
%   (la somme si F est vide) aux données de même rang, une colonne dans leur
%   ordre, et range chaque résultat à ce rang dans un tableau de cette TAILLE.
%   Les rangs sans donnée valent REMPLISSAGE (0 s'il est vide).
%
%   Exemple :
%      matlibre_accumuler([1; 3; 1], [5; 6; 7], [3 1], @max, NaN, false)   % [7; NaN; 6]
%
%   Voir aussi ACCUMARRAY.
    if isempty(f)
        f = @sum;
    end
    donnees = donnees(:);
    if isscalar(donnees)
        donnees = repmat(donnees, numel(rangs), 1);
    end
    [tries, ordre] = sort(rangs);
    debuts = find([true; diff(tries) ~= 0]);
    debuts = debuts(debuts <= numel(tries));
    fins = [debuts(2:end) - 1; numel(tries)];
    resultats = cell(numel(debuts), 1);
    for k = 1:numel(debuts)
        r = f(donnees(ordre(debuts(k):fins(k))));
        if ~isscalar(r) || ~(isnumeric(r) || islogical(r) || ischar(r) || iscell(r))
            error('MATLAB:accumarray:fcnReturnsNonScalar', ...
                  'The function must return a numeric, logical, char, or cell scalar.');
        end
        resultats{k} = r;
    end
    if isempty(resultats)
        resultats = {zeros(1, 1, 'like', donnees([]))};
        debuts = [];
    end
    modele = resultats{1};
    if iscell(modele)
        b = cell(taille);
        if ~isempty(remplissage)
            b(:) = remplissage;
        end
    else
        if isempty(remplissage)
            remplissage = 0;
        elseif ~isscalar(remplissage) || ~strcmp(class(remplissage), class(modele))
            error('MATLAB:accumarray:fillValClassMismatch', ...
                  'The fill value must be a scalar of the class the function returns.');
        end
        if creux
            if remplissage ~= 0 || ~isa(donnees, 'double') || ~isa(modele, 'double')
                error('MATLAB:accumarray:sparseInputs', ...
                      ['A sparse output needs a zero fill value, and double data and ' ...
                       'function results.']);
            end
            [i, j] = ind2sub(taille, tries(debuts));
            b = sparse(i, j, vertcat(resultats{1:numel(debuts)}), taille(1), taille(2));
            return;
        end
        b = repmat(modele, taille);
        b(:) = remplissage;
    end
    for k = 1:numel(debuts)
        b(tries(debuts(k))) = resultats{k};
    end
end
