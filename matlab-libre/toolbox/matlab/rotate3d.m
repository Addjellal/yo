function rotate3d(varargin)
%ROTATE3D Rotation à la souris.
%   ROTATE3D ON choisit la rotation dans la fenêtre de la figure : glisser
%   y tourne le point de vue — l'azimut suit la main de gauche à droite,
%   l'élévation de haut en bas —, et un axe plan passe en perspective.
%   ROTATE3D OFF la rend aux gestes par défaut (glisser tourne encore un
%   axe en perspective) ; ROTATE3D seul bascule de l'un à l'autre.
%   ROTATE3D(FIG, ...) vise la figure FIG.
%
%   Le point de vue obtenu est celui de l'axe : VIEW le rend ensuite.
%
%   ROTATE3D(AXE,...) vise l'axe donné, au lieu de l'axe courant.
%
%   Exemple :
%      surf(peaks(30)); rotate3d('on');
%
%   Voir aussi ZOOM, PAN, VIEW, DATACURSORMODE, BRUSH.
    if ~isempty(varargin) && ~ischar(varargin{1}) && ~isstring(varargin{1})
        % un numéro de figure, ou un objet graphique dont on prend la figure
        if isnumeric(varargin{1})
            figure(varargin{1});
        else
            figure(ancestor(varargin{1}, 'figure'));
        end
        varargin(1) = [];
    end
    if isempty(varargin)
        if strcmp(matlibre_outil_souris(), 'rotate3d')
            matlibre_outil_souris('');
        else
            matlibre_outil_souris('rotate3d');
        end
        return;
    end
    mode = lower(char(varargin{1}));
    if strcmp(mode, 'on')
        matlibre_outil_souris('rotate3d');
    elseif strcmp(mode, 'off')
        if strcmp(matlibre_outil_souris(), 'rotate3d')
            matlibre_outil_souris('');
        end
    else
        error('MATLAB:rotate3d:BadMode', 'ROTATE3D takes ''on'' or ''off''.');
    end
end
