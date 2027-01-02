classdef matlibre_histogramme_polaire < handle
%MATLIBRE_HISTOGRAMME_POLAIRE Ce que rend POLARHISTOGRAM.
%   Fonction interne : elle n'existe pas dans MATLAB, où POLARHISTOGRAM rend
%   un objet Histogram. Changer une propriété d'aspect redessine les
%   secteurs.
%
%   Voir aussi POLARHISTOGRAM.
    properties (SetAccess = private)
        Data
        Values
        NumBins
        BinEdges
        BinCounts
        BinWidth
        BinLimits
    end
    properties
        Normalization = 'count'
        DisplayStyle = 'bar'
        FaceColor = 'auto'
        EdgeColor = [0 0 0]
        FaceAlpha = 0.6
        LineWidth = 0.5
    end
    properties (Access = private)
        Axe
        Traits = {}
        Couleur
        Pret = false
    end
    methods
        function h = matlibre_histogramme_polaire(theta, bruts, bords, normalisation, aspect)
            h.Data = theta;
            h.BinCounts = bruts;
            h.BinEdges = bords;
            h.NumBins = numel(bruts);
            largeurs = diff(bords);
            if max(largeurs) - min(largeurs) < 1e-10
                h.BinWidth = mean(largeurs);
            else
                h.BinWidth = 'nonuniform';
            end
            h.BinLimits = bords([1 end]);
            h.Normalization = normalisation;
            for k = 1:2:numel(aspect)
                nom = {'DisplayStyle', 'FaceColor', 'EdgeColor', 'FaceAlpha', 'LineWidth'};
                nom = nom{strcmpi(aspect{k}, nom)};
                h.(nom) = aspect{k+1};
            end
            h.normaliser();
            tenu = ishold();
            if ~tenu
                newplot;
                matlibre_grille_polaire(max([h.Values, 0]));
            end
            h.Axe = gca;
            rang = 1 + sum(arrayfun(@(t) strcmp(get(t, 'Tag'), 'matlibre_histogramme_polaire'), ...
                                    findobj(h.Axe, 'Type', 'patch')));
            couleurs = get(h.Axe, 'ColorOrder');
            h.Couleur = couleurs(mod(rang - 1, size(couleurs, 1)) + 1, :);
            h.Pret = true;
            h.dessiner();
            if ~tenu, hold('off'); end
        end

        function set.Normalization(h, v)
            v = lower(char(v));
            if ~any(strcmp(v, {'count', 'probability', 'percentage', 'countdensity', 'pdf', ...
                               'cumcount', 'cdf'}))
                error('MATLAB:polarhistogram:InvalidNormalization', ...
                      'Unknown normalization ''%s''.', v);
            end
            h.Normalization = v;
            h.refaire(true);
        end

        function set.DisplayStyle(h, v)
            v = lower(char(v));
            if ~any(strcmp(v, {'bar', 'stairs'}))
                error('MATLAB:polarhistogram:InvalidDisplayStyle', ...
                      'DisplayStyle must be ''bar'' or ''stairs''.');
            end
            h.DisplayStyle = v;
            h.refaire();
        end

        function set.FaceColor(h, v), h.FaceColor = v; h.refaire(); end
        function set.EdgeColor(h, v), h.EdgeColor = v; h.refaire(); end
        function set.FaceAlpha(h, v), h.FaceAlpha = v; h.refaire(); end
        function set.LineWidth(h, v), h.LineWidth = v; h.refaire(); end

        function disp(h)
            fprintf('  Histogram with properties:\n\n');
            noms = {'Data', 'Values', 'NumBins', 'BinEdges', 'BinWidth', 'BinLimits', ...
                    'Normalization', 'FaceColor', 'EdgeColor'};
            for k = 1:numel(noms)
                v = h.(noms{k});
                if ischar(v) || isstring(v)
                    v = ['''' char(v) ''''];
                elseif numel(v) > 30
                    v = sprintf('[%dx%d double]', size(v));
                else
                    v = mat2str(v, 5);
                end
                fprintf('%17s: %s\n', noms{k}, v);
            end
            fprintf('\n');
        end
    end

    methods (Access = private)
        function refaire(h, echelle)
            if ~h.Pret, return, end
            h.normaliser();
            h.effacer();
            tenu = ishold(h.Axe);
            if nargin > 1 && echelle && isempty(findobj(h.Axe, 'Type', 'patch'))
                % Seul sur son axe : les cercles suivent les nouvelles valeurs.
                axes(h.Axe);
                cla(h.Axe);
                matlibre_grille_polaire(max([h.Values, 0]));
            end
            hold(h.Axe, 'on');
            h.dessiner();
            if ~tenu, hold(h.Axe, 'off'); end
        end

        function effacer(h)
            for k = 1:numel(h.Traits)
                if isgraphics(h.Traits{k}), delete(h.Traits{k}); end
            end
            h.Traits = {};
        end

        function normaliser(h)
            n = h.BinCounts;
            total = max(sum(n), 1);
            largeurs = diff(h.BinEdges);
            switch h.Normalization
                case 'count', v = n;
                case 'probability', v = n / total;
                case 'percentage', v = 100 * n / total;
                case 'countdensity', v = n ./ largeurs;
                case 'pdf', v = n ./ (total * largeurs);
                case 'cumcount', v = cumsum(n);
                case 'cdf', v = cumsum(n) / total;
            end
            h.Values = v;
        end

        function dessiner(h)
        % Un seul contour pour « stairs », un secteur par classe sinon.
            face = h.FaceColor;
            if strcmp(face, 'auto'), face = h.Couleur; end
            bord = h.EdgeColor;
            x = [];
            y = [];
            for k = 1:h.NumBins
                pas = max(2, ceil(diff(h.BinEdges(k:k+1)) / (pi / 90)) + 1);
                t = linspace(h.BinEdges(k), h.BinEdges(k+1), pas);
                r = h.Values(k);
                if strcmp(h.DisplayStyle, 'stairs')
                    x = [x, r * cos(t)]; %#ok<AGROW>
                    y = [y, r * sin(t)]; %#ok<AGROW>
                elseif r > 0
                    h.Traits{end+1} = patch(h.Axe, [0, r * cos(t)], [0, r * sin(t)], 'b', ...
                        'FaceColor', face, 'EdgeColor', bord, 'FaceAlpha', h.FaceAlpha, ...
                        'LineWidth', h.LineWidth);
                end
            end
            if ~isempty(x)
                if isequal(bord, [0 0 0]), bord = h.Couleur; end
                h.Traits{end+1} = plot(h.Axe, [x, x(1)], [y, y(1)], 'Color', bord, ...
                                       'LineWidth', h.LineWidth);
            end
            if ~isempty(h.Traits), set(h.Traits{1}, 'Tag', 'matlibre_histogramme_polaire'); end
        end
    end
end
