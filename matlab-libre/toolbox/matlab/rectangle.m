function H = rectangle(varargin)
%RECTANGLE Rectangle, éventuellement arrondi ou elliptique.
%   RECTANGLE('Position',[X Y L H]) trace un rectangle dont le coin
%   inférieur gauche est en (X,Y), de largeur L et de hauteur H.
%
%   RECTANGLE(...,'Curvature',C) arrondit les coins. Un couple
%   [HORIZONTAL VERTICAL] donne la part courbe de la largeur et de la
%   hauteur, de 0 — des coins droits — à 1 — l'ellipse inscrite. Un seul
%   nombre courbe la même longueur sur tous les côtés, cette part de la plus
%   petite dimension.
%
%   RECTANGLE(...,'FaceColor',C) remplit ; sans elle, seul le contour est
%   tracé. 'EdgeColor', 'LineWidth' et 'LineStyle' règlent le contour.
%
%   RECTANGLE sans argument trace le carré unité.
%
%   H = RECTANGLE(...) rend l'objet Rectangle, dont Position et Curvature se
%   changent.
%
%   C'est ainsi qu'on dessine un cercle dans MATLAB : un rectangle carré
%   de courbure un.
%
%   RECTANGLE(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      r = rectangle('Position', [0 0 2 1]);
%      r.Curvature = [0.5 1];
%      rectangle('Position', [0 0 2 2], 'Curvature', 1);    % un cercle
%      rectangle('Position', [1 1 3 2], 'Curvature', 0.3, ...
%                'FaceColor', [0.9 0.9 0.5]);
%      axis('equal');
%
%   Voir aussi PATCH, FILL, LINE, PLOT, AXIS.
    H = matlibre_objet('rectangle', '', false, varargin);
    if nargout == 0
        clear H;
    end
end
