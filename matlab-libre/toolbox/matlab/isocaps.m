function varargout = isocaps(varargin)
%ISOCAPS Bouchons d'une surface de niveau, sur les bords du volume.
%   ISOCAPS(X,Y,Z,V,VALEUR) dessine, sur les six faces du volume, la région où
%   V dépasse VALEUR : elle ferme la surface que dessine ISOSURFACE.
%   ISOCAPS(V,VALEUR) prend les indices pour coordonnées.
%   ISOCAPS(...,'below') ferme la région où V reste sous VALEUR.
%   ISOCAPS(...,PLAN) se limite à une face : 'xmin', 'xmax', 'ymin', 'ymax',
%   'zmin' ou 'zmax' ; 'all' les prend toutes.
%   S = ISOCAPS(...) rend une structure — faces, vertices, facevertexcdata —
%   à passer à PATCH ; [F,SOMMETS,COULEURS] = ISOCAPS(...) les sépare.
%
%   Exemple :
%      [x, y, z] = meshgrid(0:1);
%      s = isocaps(x, y, z, x, 0.5, 'xmax');
%      size(s.faces)      % 2  3
%
%   Voir aussi ISOSURFACE, ISONORMALS, PATCH.
    plans = {'xmin', 'xmax', 'ymin', 'ymax', 'zmin', 'zmax'};
    choix = true(1, 6);
    dessous = false;
    while ~isempty(varargin) && (ischar(varargin{end}) || isstring(varargin{end}))
        mot = lower(char(varargin{end}));
        varargin(end) = [];
        if any(strcmp(mot, plans))
            choix = strcmp(mot, plans);
        elseif any(strcmp(mot, {'above', 'below'}))
            dessous = strcmp(mot, 'below');
        elseif ~strcmp(mot, 'all')
            error('MATLAB:isocaps:InvalidOption', 'Unknown option ''%s''.', mot);
        end
    end
    [X, Y, Z, V, reste] = matlibre_grille_volume(varargin, 1);
    if isempty(reste) || ~isscalar(reste{1})
        error('MATLAB:isocaps:MissingIsovalue', 'The isovalue must be a scalar.');
    end
    [F, S, C] = matlibre_isocaps(X, Y, Z, V, double(reste{1}), dessous, double(choix));
    if nargout == 0
        dessine = ishold;
        patch('Faces', F, 'Vertices', S, 'FaceVertexCData', C, 'FaceColor', 'interp', ...
              'EdgeColor', 'none');
        if ~dessine, view(3); end
    elseif nargout == 1
        varargout{1} = struct('faces', F, 'vertices', S, 'facevertexcdata', C);
    else
        varargout = {F, S, C};
    end
end
