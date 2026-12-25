function E = errorbar(varargin)
%ERRORBAR Courbe avec barres d'erreur.
%   ERRORBAR(Y,E) trace Y et, sur chaque point, une barre verticale allant
%   de Y-E à Y+E. ERRORBAR(X,Y,E) place les points en X.
%
%   ERRORBAR(X,Y,BAS,HAUT) donne des écarts différents vers le bas et vers
%   le haut. ERRORBAR(X,Y,BAS,HAUT,GAUCHE,DROITE) trace aussi des barres
%   horizontales. Un écart vide n'en trace pas ; un NaN, pas en ce point.
%
%   ERRORBAR(...,SENS) choisit 'vertical' (par défaut), 'horizontal' ou
%   'both' pour les formes à un ou deux écarts.
%
%   ERRORBAR(...,STYLE) prend une chaîne de style, comme PLOT : son trait
%   vaut pour la ligne, non pour les barres. Un marqueur sans trait ('o')
%   ne relie pas les points.
%
%   ERRORBAR(...,NOM,VALEUR) règle les propriétés : CapSize (la longueur
%   du trait de bout, 6 points), LineWidth, Color, Marker...
%
%   Des matrices font une courbe par colonne.
%
%   ERRORBAR(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = ERRORBAR(...) rend un objet ErrorBar par courbe ; YNegativeDelta,
%   YPositiveDelta, XNegativeDelta et XPositiveDelta en sont les écarts.
%
%   Exemple :
%      x = 1:5;
%      y = [2 4 3 5 4];
%      h = errorbar(x, y, 0.4 * ones(size(y)), 'o-');
%      h.CapSize = 12;
%      errorbar(x, y, 0.3 * ones(size(y)), 'horizontal');
%
%   Voir aussi PLOT, BAR, STAIRS, STD.
    [d, style, ~, paires] = matlibre_lire_trace(varargin, ...
                                                {'vertical', 'horizontal', 'both'});
    sens = 'vertical';
    textes = cellfun(@(v) ischar(v) || isstring(v), d);
    if any(textes)
        sens = lower(char(d{find(textes, 1, 'last')}));
        d = d(~textes);
    end
    rien = [];
    switch numel(d)
        case 2
            y = d{1};
            x = [];
            ecarts = {d{2}, d{2}};
        case 3
            [x, y] = d{1:2};
            ecarts = {d{3}, d{3}};
        case 4
            [x, y] = d{1:2};
            ecarts = d(3:4);
        case 6
            [x, y] = d{1:2};
            ecarts = d(3:6);
        otherwise
            error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if numel(ecarts) == 2
        switch sens
            case 'vertical'
                ecarts = {ecarts{:}, rien, rien};
            case 'horizontal'
                ecarts = {rien, rien, ecarts{:}};
            case 'both'
                ecarts = {ecarts{:}, ecarts{:}};
        end
    end
    % Le nombre de points d'une courbe et le nombre de courbes : une par
    % colonne, ou par ligne quand c'est la longueur des vecteurs qui le dit.
    tous = [{x, y}, ecarts];
    matrices = ~cellfun(@(v) isvector(v) || isempty(v), tous);
    if any(matrices)
        taille = size(tous{find(matrices, 1)});
        vecteurs = tous(~matrices & ~cellfun(@isempty, tous) & ~cellfun(@isscalar, tous));
        parLigne = ~isempty(vecteurs) && numel(vecteurs{1}) ~= taille(1) && ...
                   numel(vecteurs{1}) == taille(2);
        for k = find(matrices)
            if ~isequal(size(tous{k}), taille)
                error('MATLAB:errorbar:InvalidSize', 'Matrix inputs must have the same size.');
            end
            if parLigne
                tous{k} = tous{k}.';
            end
        end
        n = taille(1 + parLigne);
        courbes = taille(2 - parLigne);
    else
        n = numel(y);
        courbes = 1;
    end
    noms = {'XData', 'YData', 'YNegativeDelta', 'YPositiveDelta', 'XNegativeDelta', ...
            'XPositiveDelta'};
    for k = 1:6
        v = tous{k};
        if k == 1 && isempty(v)
            v = (1:n)';
        elseif k > 2 && isscalar(v)
            v = repmat(v, n, 1);
        end
        if isvector(v) && numel(v) == n
            v = v(:);
        elseif ~isempty(v) && size(v, 1) ~= n
            error('MATLAB:errorbar:InvalidSize', ...
                  '%s must have the same length as YData.', noms{k});
        end
        tous{k} = v;
    end
    tenu = ishold();
    H = [];
    for c = 1:courbes
        donnees = cell(1, 12);
        for k = 1:6
            v = tous{k};
            if ~isempty(v)
                v = v(:, min(c, size(v, 2)))';
            end
            donnees(2 * k - 1:2 * k) = {noms{k}, v};
        end
        h = matlibre_objet('errorbar', style, false, [donnees, paires]);
        if c == 1
            H = h;
            hold('on');
        else
            H(c, 1) = h;    %#ok<AGROW>
        end
    end
    if ~tenu
        hold('off');
    end
    if nargout > 0
        E = H;
    end
end
