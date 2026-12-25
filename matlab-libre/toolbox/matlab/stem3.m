function H = stem3(varargin)
%STEM3 Tiges dans l'espace.
%   STEM3(X,Y,Z) trace, pour chaque point (X,Y,Z), une tige verticale qui
%   part du plan Z = 0, surmontée d'un cercle.
%   STEM3(Z) place les tiges aux nœuds d'une grille entière : la colonne
%   J et la ligne I de Z en (J, I).
%   STEM3(...,'filled') remplit les cercles ; STEM3(...,STYLE) prend une
%   chaîne de style (« 'r--d' »), STEM3(...,NOM,VALEUR) des propriétés.
%
%   STEM3(AXE,...) trace dans l'axe donné, au lieu de l'axe courant.
%
%   H = STEM3(...) rend l'objet Stem, un seul même pour une matrice.
%
%   Exemples :
%      t = linspace(0, 2*pi, 20);
%      stem3(cos(t), sin(t), t);
%      stem3(rand(4, 4), 'filled');
%
%   Voir aussi STEM, PLOT3, SCATTER3, BAR3.
    [d, style, rempli, paires] = matlibre_lire_trace(varargin);
    if numel(d) == 1
        Z = d{1};
        if isvector(Z)
            X = 1:numel(Z);
            Y = ones(size(X));
        else
            [X, Y] = meshgrid(1:size(Z, 2), 1:size(Z, 1));
        end
    elseif numel(d) == 3
        [X, Y, Z] = d{:};
        if isvector(X) && isvector(Y) && ~isvector(Z) && numel(X) == size(Z, 2) && ...
           numel(Y) == size(Z, 1)
            [X, Y] = meshgrid(X, Y);
        end
    else
        error('MATLAB:stem3:NotEnoughInputs', 'Not enough input arguments.');
    end
    if numel(X) ~= numel(Z) || numel(Y) ~= numel(Z)
        error('MATLAB:stem3:InvalidData', 'X, Y and Z must have the same number of elements.');
    end
    % Sans trait dans le style, les tiges sont pleines.
    if ~isempty(style) && ~any(ismember('-:', style))
        paires = [{'LineStyle', '-'}, paires];
    end
    H = matlibre_objet('stem', style, rempli, ...
                       [{'XData', X(:)', 'YData', Y(:)', 'ZData', Z(:)'}, paires]);
    if nargout == 0
        clear H;
    end
end
