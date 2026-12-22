function h = yregion(varargin)
%YREGION Des bandes horizontales, d'un bord à l'autre de l'axe.
%   YREGION(Y1,Y2) remplit la bande de Y1 à Y2, quelle que soit la largeur
%   de l'axe, dont elle ne change pas les bornes. Des vecteurs de même
%   taille font une bande par élément ; YREGION(X) prend une matrice 2×n
%   ou n×2 : une bande par paire. Inf et -Inf vont jusqu'au bord.
%
%   YREGION(...,Nom,Valeur) règle FaceColor, FaceAlpha (0.3), EdgeColor
%   ('none'), LineStyle, LineWidth et DisplayName. YREGION(AXE,...) trace dans
%   l'axe donné. H = YREGION(...) rend les poignées, dont Value est
%   [Y1 Y2].
%
%   Exemple :
%      plot(0:0.1:6, sin(0:0.1:6));
%      h = yregion(0, 0.5, 'FaceColor', 'r');
%      h.Value                         % 0 0.5
%
%   Voir aussi XREGION, XLINE, YLINE, AREA, FILL.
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
            error('MATLAB:yregion:invalidLimits', ...
                  'Give two limits: yregion(y1,y2), or a 2-by-n or n-by-2 matrix.');
        end
        if size(a, 1) ~= 2
            a = a.';
        end
        b = a(2, :);
        a = a(1, :);
    end
    if ~(isnumeric(a) && isreal(a) && isreal(b))
        error('MATLAB:yregion:invalidLimits', 'The limits of a region must be real numbers.');
    end
    if isscalar(a), a = repmat(a, size(b)); end
    if isscalar(b), b = repmat(b, size(a)); end
    if numel(a) ~= numel(b)
        error('MATLAB:yregion:invalidLimits', 'The two limits must have the same size.');
    end
    if mod(numel(varargin), 2) ~= 0
        error('MATLAB:yregion:invalidArguments', 'Names and values must come in pairs.');
    end
    r = matlibre_region(axe{:}, 'y', double(a(:)), double(b(:)));
    if ~isempty(varargin)
        set(r, varargin{:});
    end
    if nargout > 0
        h = r;
    end
end
