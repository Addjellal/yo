function h = xregion(varargin)
%XREGION Des bandes verticales, d'un bord à l'autre de l'axe.
%   XREGION(X1,X2) remplit la bande de X1 à X2, quelle que soit la hauteur
%   de l'axe, dont elle ne change pas les bornes. Des vecteurs de même
%   taille font une bande par élément ; XREGION(X) prend une matrice 2×n
%   ou n×2 : une bande par paire. Inf et -Inf vont jusqu'au bord.
%
%   XREGION(...,Nom,Valeur) règle FaceColor, FaceAlpha (0.3), EdgeColor
%   ('none'), LineStyle, LineWidth et DisplayName. XREGION(AXE,...) trace dans
%   l'axe donné. H = XREGION(...) rend les poignées, dont Value est
%   [X1 X2].
%
%   Exemple :
%      plot(0:0.1:6, sin(0:0.1:6));
%      h = xregion(1, 2, 'FaceColor', 'r');
%      h.Value                         % 1 2
%
%   Voir aussi YREGION, XLINE, YLINE, AREA, FILL.
    axe = {};
    if ~isempty(varargin) && ~isnumeric(varargin{1}) && isgraphics(varargin{1}, 'axes')
        axe = varargin(1);
        varargin(1) = [];
    end
    if isempty(varargin)
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if numel(varargin) > 1 && isnumeric(varargin{2})
        a = varargin{1};
        b = varargin{2};
        varargin(1:2) = [];
    else
        a = varargin{1};
        varargin(1) = [];
        if ~ismatrix(a) || ~any(size(a) == 2)
            error('MATLAB:xregion:invalidLimits', ...
                  'Give two limits: xregion(x1,x2), or a 2-by-n or n-by-2 matrix.');
        end
        if size(a, 1) ~= 2
            a = a.';
        end
        b = a(2, :);
        a = a(1, :);
    end
    if ~(isnumeric(a) && isreal(a) && isreal(b))
        error('MATLAB:xregion:invalidLimits', 'The limits of a region must be real numbers.');
    end
    if isscalar(a), a = repmat(a, size(b)); end
    if isscalar(b), b = repmat(b, size(a)); end
    if numel(a) ~= numel(b)
        error('MATLAB:xregion:invalidLimits', 'The two limits must have the same size.');
    end
    if mod(numel(varargin), 2) ~= 0
        error('MATLAB:xregion:invalidArguments', 'Names and values must come in pairs.');
    end
    r = matlibre_region(axe{:}, 'x', double(a(:)), double(b(:)));
    if ~isempty(varargin)
        set(r, varargin{:});
    end
    if nargout > 0
        h = r;
    end
end
