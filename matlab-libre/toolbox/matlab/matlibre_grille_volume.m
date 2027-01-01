function [X, Y, Z, V, reste] = matlibre_grille_volume(arguments_, apres)
%MATLIBRE_GRILLE_VOLUME Les coordonnées et les données d'un volume.
%   [X,Y,Z,V,RESTE] = MATLIBRE_GRILLE_VOLUME(ARGS,APRES) lit en tête de la
%   cellule ARGS soit X, Y, Z et V, soit V seul ; APRES est le nombre
%   d'arguments numériques qui peuvent suivre V. X, Y et Z, vecteurs ou
%   tableaux, sont rendus à la taille de V. Fonction interne : elle n'existe
%   pas dans MATLAB.
%
%   Exemple :
%      [x, y, z, v] = matlibre_grille_volume({ones(2, 3, 4)}, 1);
%      size(x)      % 2  3  4
%
%   Voir aussi ISOSURFACE, ISOCAPS, ISONORMALS, MESHGRID.
    nombre = 0;
    while nombre < numel(arguments_) && ...
            (isnumeric(arguments_{nombre+1}) || islogical(arguments_{nombre+1}))
        nombre = nombre + 1;
    end
    if nombre >= 4 && (nombre > 1 + apres || ~isscalar(arguments_{2}))
        V = arguments_{4};
        reste = arguments_(5:end);
        [X, Y, Z] = deal(arguments_{1:3});
    elseif nombre >= 1
        V = arguments_{1};
        reste = arguments_(2:end);
        X = 1:size(V, 2);
        Y = 1:size(V, 1);
        Z = 1:size(V, 3);
    else
        error('MATLAB:isosurface:InvalidInput', 'Volume data must be a 3-D numeric array.');
    end
    if ndims(V) ~= 3 || any(size(V) < 2)
        error('MATLAB:isosurface:VolumeTooSmall', ...
              'Volume data must be a 3-D array of size 2-by-2-by-2 or larger.');
    end
    V = double(V);
    if isvector(X) && isvector(Y) && isvector(Z)
        if numel(X) ~= size(V, 2) || numel(Y) ~= size(V, 1) || numel(Z) ~= size(V, 3)
            error('MATLAB:isosurface:SizeMismatch', ...
                  'The lengths of X, Y, and Z must match the size of V.');
        end
        [X, Y, Z] = meshgrid(double(X), double(Y), double(Z));
    elseif ~isequal(size(X), size(Y), size(Z), size(V))
        error('MATLAB:isosurface:SizeMismatch', 'X, Y, Z, and V must have the same size.');
    end
    X = double(X);
    Y = double(Y);
    Z = double(Z);
end
