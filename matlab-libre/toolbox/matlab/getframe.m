function F = getframe(varargin)
%GETFRAME Les pixels d'un axe ou d'une figure, pour une animation.
%   F = GETFRAME photographie l'axe courant : F.cdata est l'image, H×L×3
%   en uint8, un pixel par pixel de la figure, et F.colormap est vide.
%   L'image est la boîte de l'axe, contour compris : ses graduations, son
%   titre et ses étiquettes n'y sont pas.
%
%   F = GETFRAME(AXE) photographie l'axe donné ; F = GETFRAME(FIGURE),
%   toute la figure, avec ses titres et ses étiquettes.
%   F = GETFRAME(...,[GAUCHE BAS LARGEUR HAUTEUR]) photographie ce
%   rectangle, en pixels, compté depuis le coin inférieur gauche de l'axe
%   ou de la figure. GAUCHE et BAS peuvent être négatifs pour un axe ; un
%   rectangle qui sort de la figure est une erreur.
%
%   La figure se dessine telle qu'elle s'enregistre avec PRINT, qu'elle
%   soit affichée ou non.
%
%   Exemple :
%      plot(sin(0:0.1:6));
%      f = getframe(gcf);
%      size(f.cdata)                   % hauteur, largeur, 3
%      imwrite(f.cdata, 'vue.png');
%
%   Voir aussi MOVIE, FRAME2IM, IM2FRAME, VIDEOWRITER, PRINT.
    narginchk(0, 2);
    objet = [];
    rectangle = [];
    for k = 1:nargin
        if isnumeric(varargin{k}) && numel(varargin{k}) == 4
            rectangle = double(varargin{k});
        else
            objet = varargin{k};
        end
    end
    F = struct('cdata', matlibre_getframe(objet, rectangle), 'colormap', []);
end
