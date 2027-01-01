function [grilles, vitesses, departs, reste] = matlibre_champ_courant(nd, entrees)
%MATLIBRE_CHAMP_COURANT Lit les arguments de STREAM2, STREAM3 et STREAMLINE.
%   [GRILLES,VITESSES,DEPARTS,RESTE] = MATLIBRE_CHAMP_COURANT(ND,ARGS) sépare
%   les coordonnées, les ND composantes du champ et les points de départ, un
%   par ligne. Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      [g, v, d] = matlibre_champ_courant(2, {ones(3, 4), ones(3, 4), 1, 2});
%      d      % 1  2
%
%   Voir aussi STREAM2, STREAM3, STREAMLINE.
    nombre = 0;
    while nombre < numel(entrees) && isnumeric(entrees{nombre+1})
        nombre = nombre + 1;
    end
    if nombre >= 3 * nd
        coordonnees = entrees(1:nd);
        entrees = entrees(nd+1:end);
    elseif nombre >= 2 * nd
        coordonnees = {};
    else
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    vitesses = cellfun(@double, entrees(1:nd), 'UniformOutput', false);
    taille = size(vitesses{1});
    if numel(taille) > nd || any(cellfun(@(v) ~isequal(size(v), taille), vitesses))
        error('MATLAB:stream:SizeMismatch', ...
              'The vector data must be %d-D arrays of the same size.', nd);
    end
    taille(end+1:nd) = 1;
    taille([1 2]) = taille([2 1]);
    grilles = cell(1, nd);
    for k = 1:nd
        if isempty(coordonnees)
            grilles{k} = 1:taille(k);
            continue
        end
        c = double(coordonnees{k});
        if ~isvector(c)
            % Un tableau de MESHGRID : sa dimension utile suffit.
            switch k
                case 1, c = c(1, :, 1);
                case 2, c = c(:, 1, 1);
                case 3, c = c(1, 1, :);
            end
        end
        if numel(c) ~= taille(k)
            error('MATLAB:stream:SizeMismatch', ...
                  'The coordinates and the vector data must have the same size.');
        end
        grilles{k} = reshape(c, 1, []);
    end
    departs = entrees(nd+1:2*nd);
    n = max(cellfun(@numel, departs));
    for k = 1:nd
        d = double(departs{k}(:));
        if isscalar(d), d = repmat(d, n, 1); end
        if numel(d) ~= n
            error('MATLAB:stream:StartSizeMismatch', ...
                  'The starting positions must have the same size.');
        end
        departs{k} = d;
    end
    departs = [departs{:}];
    reste = entrees(2*nd+1:end);
end
