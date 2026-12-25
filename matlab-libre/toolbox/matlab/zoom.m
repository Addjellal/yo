function zoom(varargin)
%ZOOM Loupe à la souris, ou grossissement donné.
%   ZOOM ON choisit la loupe dans la fenêtre de la figure : un clic y
%   grossit deux fois autour du point, un rectangle tiré grossit sur lui.
%   ZOOM OFF la rend aux gestes par défaut (la molette zoome toujours) ;
%   ZOOM seul bascule de l'un à l'autre. ZOOM XON et ZOOM YON choisissent
%   aussi la loupe, sans la restreindre à une direction.
%
%   ZOOM(FACTEUR) grossit d'un facteur donné autour du centre de l'axe ;
%   ZOOM OUT et ZOOM RESET reviennent aux bornes automatiques.
%   ZOOM(FIG, ...) vise la figure FIG, qui devient la figure courante.
%
%   ZOOM(AXE,...) vise l'axe donné, au lieu de l'axe courant.
%
%   Exemples :
%      plot(1:100); zoom(2);         % on voit deux fois moins large
%      zoom('out');                  % retour a la vue d'ensemble
%      zoom on                       % la loupe, dans la fenetre
%
%   Voir aussi XLIM, YLIM, AXIS, PAN, ROTATE3D.
    % ZOOM(FIG, ...) : un objet graphique, ou un numéro suivi d'une option
    % (un nombre seul est un facteur).
    if numel(varargin) > 1 || (~isempty(varargin) && ~isnumeric(varargin{1}) && ...
                               ~ischar(varargin{1}) && ~isstring(varargin{1}))
        % un numéro de figure, ou un objet graphique dont on prend la figure
        if isnumeric(varargin{1})
            figure(varargin{1});
        else
            figure(ancestor(varargin{1}, 'figure'));
        end
        varargin(1) = [];
    end
    if isempty(varargin)
        if strcmp(matlibre_outil_souris(), 'zoom')
            matlibre_outil_souris('');
        else
            matlibre_outil_souris('zoom');
        end
        return;
    end
    argument = varargin{1};
    if ischar(argument) || isstring(argument)
        mode = lower(char(argument));
        switch mode
            case {'out', 'reset'}
                xlim('auto');
                ylim('auto');
            case {'on', 'xon', 'yon'}
                matlibre_outil_souris('zoom');
            case 'off'
                if strcmp(matlibre_outil_souris(), 'zoom')
                    matlibre_outil_souris('');
                end
            otherwise
                error('MATLAB:zoom:BadMode', 'Unknown zoom option ''%s''.', mode);
        end
        return;
    end
    facteur = double(argument);
    if ~isscalar(facteur) || ~(facteur > 0)
        error('MATLAB:zoom:BadFactor', 'The zoom factor must be positive.');
    end
    bornesX = xlim();
    bornesY = ylim();
    centreX = mean(bornesX);
    centreY = mean(bornesY);
    demiX = (bornesX(2) - bornesX(1)) / (2 * facteur);
    demiY = (bornesY(2) - bornesY(1)) / (2 * facteur);
    xlim([centreX - demiX, centreX + demiX]);
    ylim([centreY - demiY, centreY + demiY]);
end
