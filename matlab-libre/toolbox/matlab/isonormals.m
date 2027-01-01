function n = isonormals(varargin)
%ISONORMALS Normales d'une surface de niveau, d'après les données.
%   N = ISONORMALS(X,Y,Z,V,SOMMETS) rend, pour chaque sommet, le gradient de V
%   à cet endroit : il est perpendiculaire à la surface, et l'éclairage est
%   plus lisse qu'avec les normales des triangles.
%   N = ISONORMALS(V,SOMMETS) prend les indices pour coordonnées.
%   ISONORMALS(...,P), où P est un PATCH, prend ses sommets ; sans sortie, il
%   pose aussi ses normales (VertexNormals).
%   ISONORMALS(...,'negate') retourne les normales.
%
%   Exemple :
%      [x, y, z] = meshgrid(-1:0.5:1);
%      isonormals(x, y, z, 3 * x, [0 0 0.2])      % 3  0  0
%
%   Voir aussi ISOSURFACE, ISOCAPS, GRADIENT, PATCH, LIGHTING.
    signe = 1;
    if ischar(varargin{end}) || isstring(varargin{end})
        if ~strcmpi(varargin{end}, 'negate')
            error('MATLAB:isonormals:InvalidOption', 'Unknown option ''%s''.', ...
                  char(varargin{end}));
        end
        signe = -1;
        varargin(end) = [];
    end
    cible = varargin{end};
    varargin(end) = [];
    surface = [];
    if isscalar(cible) && isgraphics(cible)
        surface = cible;
        cible = get(surface, 'Vertices');
    end
    if size(cible, 2) == 2, cible(:, 3) = 0; end
    if isempty(cible), cible = zeros(0, 3); end
    [X, Y, Z, V] = matlibre_grille_volume(varargin, 0);
    x = reshape(X(1, :, 1), 1, []);
    y = reshape(Y(:, 1, 1), 1, []);
    z = reshape(Z(1, 1, :), 1, []);
    [gx, gy, gz] = gradient(V, x, y, z);
    N = zeros(size(cible, 1), 3);
    G = {gx, gy, gz};
    for k = 1:3
        N(:, k) = signe * interp3(x, y, z, G{k}, cible(:, 1), cible(:, 2), cible(:, 3));
    end
    if nargout == 0 && ~isempty(surface)
        set(surface, 'VertexNormals', N);
    else
        n = N;
    end
end
