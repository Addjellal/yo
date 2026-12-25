function H = stackedplot(varargin)
%STACKEDPLOT Plusieurs signaux empilés, une échelle chacun.
%   STACKEDPLOT(Y) trace chaque colonne de Y dans son propre cadre, les
%   uns au-dessus des autres, avec un axe des abscisses commun. Chaque
%   signal garde son échelle : c'est ce qui distingue STACKEDPLOT d'un
%   PLOT de toutes les colonnes, où le plus grand écrase les autres.
%
%   STACKEDPLOT(X,Y) place les points aux abscisses X.
%
%   STACKEDPLOT(...,'DisplayLabels',L) nomme les cadres avec les chaînes
%   de L.
%
%   STACKEDPLOT(FIGURE,...) trace dans la figure donnée.
%
%   H = STACKEDPLOT(...) rend les poignées des courbes.
%
%   Exemples :
%      t = linspace(0, 10, 200)';
%      Y = [sin(t), 1000 * exp(-t), t.^2];
%      stackedplot(t, Y, 'DisplayLabels', {'sin', 'exp', 'carre'});
%
%   Voir aussi PLOT, SUBPLOT, TILEDLAYOUT, PLOTYY, YYAXIS.
    etiquettes = {};
    entrees = varargin;
    while numel(entrees) >= 3 && (ischar(entrees{end - 1}) || isstring(entrees{end - 1}))
        nom = lower(char(entrees{end - 1}));
        if strcmp(nom, 'displaylabels')
            etiquettes = entrees{end};
        elseif ~any(strcmp(nom, {'title', 'xlabel', 'linewidth', 'color'}))
            break;
        end
        entrees = entrees(1:end - 2);
    end
    if numel(entrees) >= 2
        x = entrees{1}(:);
        Y = entrees{2};
    elseif numel(entrees) == 1
        Y = entrees{1};
        x = (1:size(Y, 1))';
    else
        error('MATLAB:stackedplot:NotEnoughInputs', 'Not enough input arguments.');
    end
    if isvector(Y)
        Y = Y(:);
    end
    n = size(Y, 2);
    % Dans une tuile (TILEDLAYOUT), les courbes se partagent sa place, au
    % lieu de celle de la figure.
    tuile = get(gcf, 'CurrentAxes');
    if isempty(tuile) || ~isa(tuile.Parent, 'matlab.graphics.layout.TiledChartLayout')
        tuile = [];
        clf;
    else
        if isstruct(tuile.UserData) && isfield(tuile.UserData, 'stackedplot')
            delete(tuile.UserData.stackedplot(isvalid(tuile.UserData.stackedplot)));
        end
        cla(tuile, 'reset');
        tuile.Visible = 'off';
        porteur = tuile.Parent;
        while isa(porteur, 'matlab.graphics.layout.TiledChartLayout')
            porteur = porteur.Parent;
        end
        cadre = tuile.Position;
        hauteur = cadre(4) / (n - 0.15);
        poses = gobjects(1, n);
    end
    H = [];
    for k = 1:n
        if isempty(tuile)
            subplot(n, 1, k);
        else
            poses(k) = axes('Parent', porteur, 'Position', ...
                [cadre(1), cadre(2) + (n - k) * hauteur, cadre(3), 0.85 * hauteur]);
        end
        H(end + 1) = plot(x, Y(:, k));      %#ok<AGROW>
        if k <= numel(etiquettes)
            ylabel(char(etiquettes{k}));
        else
            ylabel(sprintf('y%d', k));
        end
        if k < n
            xticklabels({});
        end
    end
    if ~isempty(tuile)
        tuile.UserData = struct('stackedplot', {poses});
        set(gcf, 'CurrentAxes', tuile);
    end
    if nargout == 0
        clear H;
    end
end
