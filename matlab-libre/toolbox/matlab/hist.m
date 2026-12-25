function [n, centres] = hist(x, classes)
%HIST Histogramme, forme historique.
%   HIST(X) trace l'histogramme de X en dix classes de même largeur, de son
%   minimum à son maximum. HIST(X,NB) en demande NB.
%
%   HIST(X,CENTRES) donne le centre de chaque classe : régulièrement
%   espacés, ils sont au milieu ; sinon les bords tombent à mi-chemin de
%   deux centres. La première et la dernière classe s'étendent pour prendre
%   toutes les données.
%
%   Une matrice X compte et trace une série par colonne.
%
%   HIST(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   [N,CENTRES] = HIST(...) rend les effectifs et les centres, sans tracer.
%   Les barres tracées sont des objets Patch : FINDOBJ(GCA,'Type','patch').
%
%   HISTOGRAM lui est préférée dans du code neuf.
%
%   Exemples :
%      [n, c] = hist([1 2 2 3 3 3], 3)       % n = [1 2 3]
%      hist(randn(1, 1000), 20);
%
%   Voir aussi HISTOGRAM, HISTCOUNTS, BAR.
    if ~(isnumeric(x) || islogical(x))
        error('MATLAB:hist:InvalidInput', 'Input arguments must be numeric.');
    end
    x = double(x);
    if isvector(x)
        x = x(:);
    end
    if nargin < 2 || isempty(classes)
        classes = 10;
    end
    finies = x(isfinite(x));
    if isscalar(classes)
        if isempty(finies)
            bas = 0;
            haut = 1;
        else
            bas = min(finies);
            haut = max(finies);
        end
        if bas == haut
            bas = bas - 0.5;
            haut = haut + 0.5;
        end
        bords = linspace(bas, haut, classes + 1);
        centres = bords(1:end - 1) + diff(bords) / 2;
    else
        centres = reshape(double(classes), 1, []);
        milieux = centres(1:end - 1) + diff(centres) / 2;
        bords = [2 * centres(1) - milieux(1), milieux, 2 * centres(end) - milieux(end)];
        if ~isempty(finies)
            bords(1) = min(bords(1), min(finies));
            bords(end) = max(bords(end), max(finies));
        end
    end
    % Les infinis comptent dans les classes extrêmes, un NaN dans aucune.
    ouverts = [-Inf, bords(2:end - 1), Inf];
    n = zeros(numel(centres), size(x, 2));
    for c = 1:size(x, 2)
        n(:, c) = histcounts(x(:, c), ouverts);
    end
    if nargout > 0
        if size(x, 2) == 1
            n = n';
        end
        return;
    end
    % Un patch par colonne, une face par classe ; les colonnes côte à côte.
    colonnes = size(n, 2);
    couleurs = get(newplot, 'ColorOrder');
    tenu = ishold();
    hold('on');
    gauche = bords(1:end - 1);
    pas = diff(bords) / colonnes;
    for c = 1:colonnes
        g = gauche + (c - 1) * pas;
        d = g + pas;
        zeroes = zeros(size(g));
        patch([g; d; d; g], [zeroes; zeroes; n(:, c)'; n(:, c)'], ...
              couleurs(mod(c - 1, size(couleurs, 1)) + 1, :), 'EdgeColor', 'k');
    end
    if ~tenu
        hold('off');
    end
    clear n centres;
end
