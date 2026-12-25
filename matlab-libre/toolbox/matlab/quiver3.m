function H = quiver3(varargin)
%QUIVER3 Champ de vecteurs en trois dimensions.
%   QUIVER3(X,Y,Z,U,V,W) trace une flèche partant de chaque point
%   (X,Y,Z) et portant le vecteur (U,V,W). Les flèches sont mises à
%   l'échelle d'office pour ne pas se chevaucher, comme dans MATLAB.
%
%   QUIVER3(Z,U,V,W) place les flèches sur la surface Z, aux nœuds d'une
%   grille entière.
%
%   QUIVER3(...,ECHELLE) multiplie ensuite leur longueur par ECHELLE (0.9
%   par défaut) ; 0 ou 'off' garde les longueurs telles quelles.
%   QUIVER3(...,STYLE) prend une chaîne de style, et QUIVER3(...,NOM,VALEUR)
%   les propriétés de QUIVER.
%
%   QUIVER3(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = QUIVER3(...) rend l'objet Quiver : XData, YData, ZData, UData,
%   VData et WData en sont les données.
%
%   Exemples :
%      [X, Y] = meshgrid(-2:0.5:2);
%      Z = X .* exp(-X.^2 - Y.^2);
%      [U, V, W] = surfnorm(X, Y, Z);
%      quiver3(X, Y, Z, U, V, W);
%
%   Voir aussi QUIVER, PLOT3, SURFNORM, CONTOUR3.
    [d, style, rempli, paires] = matlibre_lire_trace(varargin, {'off'});
    [d, echelle] = matlibre_echelle_fleches(d, [5 7]);
    if numel(d) == 4
        [Z, U, V, W] = d{:};
        [X, Y] = meshgrid(1:size(Z, 2), 1:size(Z, 1));
    elseif numel(d) == 6
        [X, Y, Z, U, V, W] = d{:};
        if isvector(X) && isvector(Y) && ~isvector(Z) && numel(X) == size(Z, 2) && ...
           numel(Y) == size(Z, 1)
            [X, Y] = meshgrid(X, Y);
        end
    else
        error('MATLAB:quiver3:NotEnoughInputs', 'Not enough input arguments.');
    end
    if any([numel(X), numel(Y), numel(U), numel(V), numel(W)] ~= numel(Z))
        error('MATLAB:quiver3:InvalidSize', 'The inputs must have compatible sizes.');
    end
    H = matlibre_objet('quiver', style, rempli, ...
                       [{'XData', X, 'YData', Y, 'ZData', Z, 'UData', U, 'VData', V, ...
                         'WData', W}, echelle, paires]);
    if nargout == 0
        clear H;
    end
end
