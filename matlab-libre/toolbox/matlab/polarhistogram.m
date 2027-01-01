function h = polarhistogram(varargin)
%POLARHISTOGRAM Histogramme d'angles, en secteurs autour d'un centre.
%   POLARHISTOGRAM(THETA) range les angles THETA, en radians, dans des
%   classes dont le nombre se déduit des valeurs. Deux angles qui diffèrent
%   d'un tour comptent pour le même ; NaN et Inf ne comptent pas.
%   POLARHISTOGRAM(THETA,N) impose N classes, et (THETA,BORDS) leurs bords.
%   POLARHISTOGRAM('BinEdges',BORDS,'BinCounts',EFFECTIFS) dessine des
%   effectifs déjà comptés.
%   POLARHISTOGRAM(...,Nom,Valeur) accepte 'BinLimits', 'BinWidth',
%   'Normalization' ('count', 'probability', 'countdensity', 'pdf',
%   'cumcount' ou 'cdf'), 'DisplayStyle' ('bar' ou 'stairs'), 'FaceColor',
%   'EdgeColor', 'FaceAlpha' et 'LineWidth'.
%   H = POLARHISTOGRAM(...) rend l'histogramme : H.Values, H.BinEdges,
%   H.FaceColor = 'red'...
%
%   MatLibre n'a pas d'axes polaires : les secteurs et les cercles gradués se
%   dessinent sur un axe ordinaire, comme le fait POLARPLOT.
%
%   Exemple :
%      theta = [0.1 1.1 5.4 3.4 2.3 4.5 3.2 3.4 5.6 2.3 2.1 3.5 0.6 6.1];
%      h = polarhistogram(theta, 6);
%      h.Values      % 2  1  3  4  1  3
%
%   Voir aussi HISTOGRAM, HISTCOUNTS, POLARPLOT, ROSE, DEG2RAD.
    if nargin > 0 && isgraphics(varargin{1}, 'axes')
        axes(varargin{1});
        varargin(1) = [];
    end
    theta = [];
    classes = [];
    aspect = {};
    comptage = {};
    bords = [];
    effectifs = [];
    limites = [];
    normalisation = 'count';
    k = 1;
    if ~isempty(varargin) && (isnumeric(varargin{1}) || islogical(varargin{1}))
        theta = double(varargin{1}(:)');
        k = 2;
        if numel(varargin) > 1 && isnumeric(varargin{2})
            classes = varargin{2};
            k = 3;
        end
    end
    if mod(numel(varargin) - k + 1, 2) ~= 0
        error('MATLAB:polarhistogram:ArgNameValueMismatch', ...
              'Name-value arguments must come in pairs.');
    end
    for k = k:2:numel(varargin)
        valeur = varargin{k+1};
        switch lower(char(varargin{k}))
            case 'binedges', bords = valeur;
            case 'bincounts', effectifs = valeur;
            case 'numbins', classes = valeur;
            case 'binlimits', limites = valeur;
            case 'binwidth', comptage = [comptage {'BinWidth', valeur}]; %#ok<AGROW>
            case 'normalization', normalisation = lower(char(valeur));
            case {'displaystyle', 'facecolor', 'edgecolor', 'facealpha', 'linewidth'}
                aspect = [aspect varargin(k:k+1)]; %#ok<AGROW>
            otherwise
                error('MATLAB:polarhistogram:UnknownParameter', ...
                      'Unknown parameter ''%s''.', char(varargin{k}));
        end
    end
    if ~isscalar(classes) && ~isempty(classes)
        bords = classes;
        classes = [];
    end
    if ~isempty(bords)
        bords = double(bords(:)');
        if numel(bords) < 2 || any(~(diff(bords) > 0)) || bords(end) - bords(1) > 2 * pi + 1e-12
            error('MATLAB:polarhistogram:InvalidEdges', ...
                  'Bin edges must increase, and span at most 2*pi.');
        end
    end
    if ~isempty(effectifs)
        if numel(effectifs) ~= numel(bords) - 1
            error('MATLAB:polarhistogram:BinCountsInvalidSize', ...
                  'BinCounts must have one element less than BinEdges.');
        end
        bruts = double(effectifs(:)');
    else
        theta = theta(isfinite(theta));
        if ~isempty(bords)
            % Chaque angle est ramené au tour qui part du premier bord.
            loin = theta < bords(1) | theta > bords(end);
            theta(loin) = bords(1) + mod(theta(loin) - bords(1), 2 * pi);
            [bruts, bords] = histcounts(theta, bords);
        else
            if isempty(limites)
                if any(abs(theta) > pi)
                    dehors = theta < 0 | theta > 2 * pi;
                    theta(dehors) = mod(theta(dehors), 2 * pi);
                    limites = [0, 2 * pi];
                else
                    limites = [-pi, pi];
                end
            end
            comptage = [comptage {'BinLimits', limites}];
            if isempty(classes)
                [bruts, bords] = histcounts(theta, comptage{:});
            else
                [bruts, bords] = histcounts(theta, classes, 'BinLimits', limites);
            end
        end
    end
    objet = matlibre_histogramme_polaire(theta, bruts, bords, normalisation, aspect);
    if nargout > 0, h = objet; end
end
