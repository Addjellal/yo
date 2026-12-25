function pan(varargin)
%PAN Déplacement à la souris.
%   PAN ON choisit la main dans la fenêtre de la figure : glisser y fait
%   défiler le contenu d'un axe. PAN OFF la rend aux gestes par défaut
%   (glisser déplace encore un axe plan) ; PAN seul bascule de l'un à
%   l'autre. PAN XON et PAN YON choisissent aussi la main, sans la
%   restreindre à une direction. PAN(FIG, ...) vise la figure FIG.
%
%   Les bornes qu'on obtient à la souris sont celles de l'axe : XLIM et
%   YLIM les rendent ensuite.
%
%   PAN(AXE,...) vise l'axe donné, au lieu de l'axe courant.
%
%   Exemple :
%      plot(1:100); pan('on');
%
%   Voir aussi ZOOM, XLIM, YLIM, ROTATE3D, BRUSH.
    basculerOutil('pan', 'MATLAB:pan:BadMode', 'PAN takes ''on'' or ''off''.', ...
                  {'on', 'xon', 'yon'}, varargin{:});
end

function basculerOutil(outil, identifiant, message, allumer, varargin)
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
        if strcmp(matlibre_outil_souris(), outil)
            matlibre_outil_souris('');
        else
            matlibre_outil_souris(outil);
        end
        return;
    end
    mode = lower(char(varargin{1}));
    if any(strcmp(mode, allumer))
        matlibre_outil_souris(outil);
    elseif strcmp(mode, 'off')
        if strcmp(matlibre_outil_souris(), outil)
            matlibre_outil_souris('');
        end
    else
        error(identifiant, message);
    end
end
