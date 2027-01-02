function varargout = isosurface(varargin)
%ISOSURFACE Surface où une grandeur de l'espace prend une valeur donnée.
%   ISOSURFACE(X,Y,Z,V,VALEUR) dessine la surface où V vaut VALEUR. X, Y et Z
%   sont les coordonnées de V, comme MESHGRID les donne.
%   ISOSURFACE(V,VALEUR) prend les indices pour coordonnées.
%   Sans VALEUR, elle se déduit de l'histogramme de V : le milieu des données
%   qui restent quand on a ôté la classe la plus fournie, celle du fond. La
%   page de MATLAB n'en dit pas plus que « l'histogramme ».
%   S = ISOSURFACE(...) rend une structure, faces et vertices, à passer à
%   PATCH ; [F,SOMMETS] = ISOSURFACE(...) rend les deux tableaux.
%   ISOSURFACE(...,COULEURS) interpole ce tableau, de la taille de V, sur la
%   surface : S.facevertexcdata, ou troisième sortie.
%   ISOSURFACE(...,'noshare') ne partage pas les sommets entre triangles, et
%   'verbose' dit où en est le calcul.
%
%   Exemple :
%      [x, y, z] = meshgrid(-3:0.25:3);
%      v = x .* exp(-x.^2 - y.^2 - z.^2);
%      [f, s] = isosurface(x, y, z, v, 1e-4);
%      size(f)      % 3348  3
%
%   Voir aussi ISOCAPS, ISONORMALS, PATCH, CONTOUR, SLICE, MESHGRID.
    mots = {};
    while ~isempty(varargin) && (ischar(varargin{end}) || isstring(varargin{end}))
        mots{end+1} = lower(char(varargin{end})); %#ok<AGROW>
        varargin(end) = [];
    end
    inconnus = setdiff(mots, {'verbose', 'noshare'});
    if ~isempty(inconnus)
        error('MATLAB:isosurface:InvalidOption', 'Unknown option ''%s''.', inconnus{1});
    end
    [X, Y, Z, V, reste] = matlibre_grille_volume(varargin, 2);
    valeur = [];
    couleurs = [];
    for k = 1:numel(reste)
        if isscalar(reste{k}) && isempty(valeur)
            valeur = double(reste{k});
        elseif isequal(size(reste{k}), size(V))
            couleurs = double(reste{k});
        elseif ~isempty(reste{k})
            error('MATLAB:isosurface:SizeMismatch', 'The colors must have the size of V.');
        end
    end
    if isempty(valeur), valeur = deviner(V); end
    if any(strcmp(mots, 'verbose'))
        fprintf('isosurface: %d cubes, isovalue %g\n', prod(size(V) - 1), valeur);
    end
    [F, S, C] = matlibre_isosurface(X, Y, Z, V, valeur, couleurs, ~any(strcmp(mots, 'noshare')));
    if any(strcmp(mots, 'verbose'))
        fprintf('isosurface: %d faces, %d vertices\n', size(F, 1), size(S, 1));
    end
    if nargout == 0
        aspect = {'FaceColor', 'red', 'EdgeColor', 'none'};
        if ~isempty(couleurs)
            aspect = {'FaceVertexCData', C, 'FaceColor', 'interp', 'EdgeColor', 'none'};
        end
        dessine = ishold;
        p = patch('Faces', F, 'Vertices', S, aspect{:});
        isonormals(X, Y, Z, V, p);
        if ~dessine
            view(3);
            camlight;
            lighting gouraud
        end
    elseif nargout == 1
        varargout{1} = struct('vertices', S, 'faces', F);
        if ~isempty(couleurs), varargout{1}.facevertexcdata = C; end
    else
        varargout = {F, S, C};
    end
end

function valeur = deviner(V)
    v = V(isfinite(V));
    if isempty(v), valeur = 0; return, end
    [n, bords] = histcounts(v, 100);
    [~, fond] = max(n);
    n(fond) = 0;
    if ~any(n), valeur = v(1); return, end
    k = find(cumsum(n) >= sum(n) / 2, 1);
    valeur = (bords(k) + bords(k+1)) / 2;
end
