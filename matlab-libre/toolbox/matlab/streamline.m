function h = streamline(varargin)
%STREAMLINE Lignes de courant d'un champ de vecteurs.
%   STREAMLINE(X,Y,U,V,DEPARTX,DEPARTY) trace, dans le plan, le chemin que
%   suivrait une particule posée à chaque point de départ.
%   STREAMLINE(X,Y,Z,U,V,W,DEPARTX,DEPARTY,DEPARTZ) fait de même dans l'espace.
%   Sans les coordonnées, les indices en tiennent lieu.
%   STREAMLINE(L) trace les lignes que STREAM2 ou STREAM3 ont calculées.
%   STREAMLINE(...,[PAS MAXIMUM]) choisit le pas, 0.1 maille par défaut, et le
%   nombre de points d'une ligne.
%   STREAMLINE(...,Nom,Valeur) règle l'aspect des lignes, et
%   STREAMLINE(AXE,...) trace dans cet axe.
%   H = STREAMLINE(...) rend une ligne par point de départ.
%
%   Exemple :
%      [x, y] = meshgrid(-2:0.2:2);
%      h = streamline(x, y, -y, x, [0.5 1 1.5], [0 0 0]);
%      numel(h)      % 3
%
%   Voir aussi STREAM2, STREAM3, QUIVER, CONTOUR, LINE.
    if nargin > 0 && isscalar(varargin{1}) && ~iscell(varargin{1}) && ...
            isgraphics(varargin{1}, 'axes')
        axe = varargin{1};
        varargin(1) = [];
    else
        axe = gca;
    end
    k = find(cellfun(@(a) ischar(a) || isstring(a), varargin), 1);
    aspect = {};
    if ~isempty(k)
        aspect = varargin(k:end);
        varargin = varargin(1:k-1);
    end
    if isempty(varargin)
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if iscell(varargin{1})
        lignes = varargin{1};
    elseif (ndims(varargin{1}) > 2 && numel(varargin) < 9) || numel(varargin) >= 9
        lignes = stream3(varargin{:});
    else
        lignes = stream2(varargin{:});
    end
    traits = [];
    for k = 1:numel(lignes)
        l = lignes{k};
        if isempty(l), continue, end
        if size(l, 2) == 3
            t = line(axe, l(:, 1), l(:, 2), l(:, 3));
        else
            t = line(axe, l(:, 1), l(:, 2));
        end
        if ~isempty(aspect), set(t, aspect{:}); end
        traits = [traits; t]; %#ok<AGROW>
    end
    if nargout > 0, h = traits; end
end
