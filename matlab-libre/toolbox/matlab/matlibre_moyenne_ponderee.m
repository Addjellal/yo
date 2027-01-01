function m = matlibre_moyenne_ponderee(e, arguments)
%MATLIBRE_MOYENNE_PONDEREE La moyenne que calculent RMSE et MAPE.
%   M = MATLIBRE_MOYENNE_PONDEREE(E,ARGUMENTS) lit dans la cellule ARGUMENTS
%   une dimension, plusieurs, ou 'all', puis 'omitnan' ou 'includenan', et
%   'Weights' suivi des poids.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      matlibre_moyenne_ponderee([1 3], {'Weights', [3 1]})      % 1.5
%
%   Voir aussi RMSE, MAPE, MEAN.
    dims = find(size(e) ~= 1, 1);
    if isempty(dims), dims = 1; end
    poids = [];
    sans = false;
    choisie = false;
    k = 1;
    while k <= numel(arguments)
        v = arguments{k};
        if isnumeric(v)
            dims = v;
            choisie = ~isscalar(v);
        elseif strcmpi(v, 'all')
            dims = 1:ndims(e);
            choisie = true;
        elseif any(strcmpi(v, {'omitnan', 'omitmissing'}))
            sans = true;
        elseif any(strcmpi(v, {'includenan', 'includemissing'}))
            sans = false;
        elseif strcmpi(v, 'Weights') && k < numel(arguments)
            k = k + 1;
            poids = arguments{k};
        else
            error('MATLAB:rmse:InvalidOption', 'Invalid argument ''%s''.', char(string(v)));
        end
        k = k + 1;
    end
    if isempty(poids)
        poids = ones(size(e));
    else
        if choisie
            error('MATLAB:rmse:WeightsWithVecdim', ...
                  'Weights cannot be specified with a vector of dimensions or "all".');
        end
        if any(poids(:) < 0)
            error('MATLAB:rmse:NegativeWeights', 'Weights must be nonnegative.');
        end
        if isvector(poids) && ~isequal(size(poids), size(e)) && numel(poids) == size(e, dims)
            forme = ones(1, max(2, dims));
            forme(dims) = numel(poids);
            poids = reshape(poids, forme);
        elseif ~isequal(size(poids), size(e))
            error('MATLAB:rmse:WeightsSize', ['Weights must have the same length as the ' ...
                  'operating dimension or the same size as the error.']);
        end
        poids = poids .* ones(size(e));
    end
    if sans
        vides = isnan(e);
        e(vides) = 0;
        poids(vides) = 0;
    end
    m = e .* poids;
    for d = dims
        m = sum(m, d);
        poids = sum(poids, d);
    end
    m = m ./ poids;
end
