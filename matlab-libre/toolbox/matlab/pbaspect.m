function r = pbaspect(varargin)
%PBASPECT Longueur relative des trois axes.
%   PBASPECT([PX PY PZ]) donne à la boîte du tracé ces proportions : [2 1 1]
%   la fait deux fois plus large que haute.
%   P = PBASPECT rend celles de l'axe courant. Si les bornes des axes et
%   DASPECT sont fixées, ce sont elles qui l'emportent.
%   PBASPECT AUTO laisse l'axe choisir et remplir la place, PBASPECT MANUAL
%   garde le rapport montré ; M = PBASPECT('mode') dit lequel des deux vaut.
%   PBASPECT(AXE,...) agit sur cet axe.
%
%   Exemple :
%      plot(1:10);
%      pbaspect([2 1 1]);
%      pbaspect('mode')      % 'manual'
%
%   Voir aussi DASPECT, AXIS, XLIM, YLIM, ZLIM.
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
        r = get(axe, 'PlotBoxAspectRatio');
        return
    end
    valeur = varargin{1};
    if isnumeric(valeur)
        if numel(valeur) ~= 3 || any(~isfinite(valeur)) || any(valeur <= 0)
            error('MATLAB:pbaspect:InvalidAspectRatio', ...
                  'Aspect ratio must be a three-element vector of positive values.');
        end
        set(axe, 'PlotBoxAspectRatio', valeur);
        return
    end
    switch lower(char(valeur))
        case {'auto', 'manual'}, set(axe, 'PlotBoxAspectRatioMode', lower(char(valeur)));
        case 'mode', r = get(axe, 'PlotBoxAspectRatioMode');
        otherwise
            error('MATLAB:pbaspect:InvalidMode', ...
                  'The mode must be ''auto'', ''manual'', or ''mode''.');
    end
end
