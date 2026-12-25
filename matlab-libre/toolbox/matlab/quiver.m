function H = quiver(varargin)
%QUIVER Champ de vecteurs.
%   QUIVER(X,Y,U,V) trace une flèche partant de chaque point (X,Y) et
%   portant le vecteur (U,V). X et Y ont la taille de U et V, ou sont les
%   abscisses des colonnes et les ordonnées des lignes.
%
%   QUIVER(U,V) place les flèches aux nœuds d'une grille entière.
%
%   Les flèches sont mises à l'échelle de façon à ne pas se chevaucher.
%   QUIVER(...,ECHELLE) multiplie ensuite leur longueur par ECHELLE (0.9 par
%   défaut). QUIVER(...,0) et QUIVER(...,'off') les tracent à leur longueur
%   vraie : c'est ce qu'il faut quand la longueur a un sens physique.
%
%   QUIVER(...,STYLE) prend une chaîne de style, comme PLOT : un marqueur
%   se pose au départ des flèches, et remplace leurs pointes ;
%   QUIVER(...,STYLE,'filled') le remplit.
%
%   QUIVER(...,NOM,VALEUR) règle les propriétés : LineWidth, Color,
%   MaxHeadSize (la longueur des pointes, 0.2 de la flèche), ShowArrowHead,
%   Alignment ('tail', 'center' ou 'head'), AutoScale, AutoScaleFactor...
%
%   QUIVER(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = QUIVER(...) rend l'objet Quiver : XData, YData, UData et VData en
%   sont les données, que l'on peut changer.
%
%   Exemples :
%      [X, Y] = meshgrid(-2:0.4:2);
%      q = quiver(X, Y, -Y, X);              % un champ tournant
%      q.MaxHeadSize = 0.5;
%
%      Z = X .* exp(-X.^2 - Y.^2);
%      [DX, DY] = gradient(Z, 0.4);
%      contour(X, Y, Z); hold on; quiver(X, Y, DX, DY); hold off
%
%   Voir aussi QUIVER3, COMPASS, FEATHER, CONTOUR, GRADIENT, STREAMLINE.
    [d, style, rempli, paires] = matlibre_lire_trace(varargin, {'off'});
    [d, echelle] = matlibre_echelle_fleches(d, [3 5]);
    switch numel(d)
        case 2
            [u, v] = d{:};
            [x, y] = meshgrid(1:size(u, 2), 1:size(u, 1));
        case 4
            [x, y, u, v] = d{:};
            if isvector(x) && isvector(y) && ~isvector(u) && ...
               numel(x) == size(u, 2) && numel(y) == size(u, 1)
                [x, y] = meshgrid(x, y);
            end
        otherwise
            error('MATLAB:quiver:NotEnoughInputs', 'Not enough input arguments.');
    end
    if numel(u) ~= numel(v) || numel(x) ~= numel(u) || numel(y) ~= numel(u)
        error('MATLAB:quiver:InvalidSize', 'X, Y, U and V must have compatible sizes.');
    end
    H = matlibre_objet('quiver', style, rempli, ...
                       [{'XData', x, 'YData', y, 'UData', u, 'VData', v}, echelle, paires]);
    if nargout == 0
        clear H;
    end
end
