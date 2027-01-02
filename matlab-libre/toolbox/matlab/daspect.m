function r = daspect(varargin)
%DASPECT Longueur relative d'une unité sur chaque axe.
%   DASPECT([DX DY DZ]) rend DX unités de x aussi longues que DY unités de y
%   et DZ unités de z : [1 1 1] donne la même échelle partout.
%   D = DASPECT rend le rapport de l'axe courant.
%   DASPECT AUTO laisse l'axe choisir et remplir la place, DASPECT MANUAL
%   garde le rapport montré ; M = DASPECT('mode') dit lequel des deux vaut.
%   DASPECT(AXE,...) agit sur cet axe.
%
%   Exemple :
%      plot(1:10);
%      daspect([1 2 1]);
%      daspect('mode')      % 'manual'
%
%   Voir aussi PBASPECT, AXIS, XLIM, YLIM, ZLIM.
    if nargin > 0 && isgraphics(varargin{1}, 'axes')
        axe = varargin{1};
        varargin(1) = [];
    else
        axe = gca;
    end
    if numel(varargin) > 1
        error('MATLAB:TooManyInputs', 'Too many input arguments.');
    end
    if isempty(varargin)
        r = get(axe, 'DataAspectRatio');
        return
    end
    valeur = varargin{1};
    if isnumeric(valeur)
        if numel(valeur) ~= 3 || any(~isfinite(valeur)) || any(valeur <= 0)
            error('MATLAB:daspect:InvalidAspectRatio', ...
                  'Aspect ratio must be a three-element vector of positive values.');
        end
        set(axe, 'DataAspectRatio', valeur);
        return
    end
    switch lower(char(valeur))
        case {'auto', 'manual'}, set(axe, 'DataAspectRatioMode', lower(char(valeur)));
        case 'mode', r = get(axe, 'DataAspectRatioMode');
        otherwise
            error('MATLAB:daspect:InvalidMode', ...
                  'The mode must be ''auto'', ''manual'', or ''mode''.');
    end
end
