function [S, AX, BigAx, H, HAx] = plotmatrix(X, Y, style)
%PLOTMATRIX Toutes les paires de variables, en tableau de nuages.
%   PLOTMATRIX(X,Y) trace un nuage par paire de colonnes : la ligne I,
%   colonne J montre la colonne I de Y contre la colonne J de X.
%   PLOTMATRIX(X) trace les colonnes de X deux à deux, avec un
%   histogramme sur la diagonale.
%
%   C'est la première chose à faire devant des données à plusieurs
%   variables : les relations, les amas et les valeurs aberrantes s'y
%   voient d'un coup.
%
%   PLOTMATRIX(...,STYLE) prend une chaîne de style, comme PLOT ('.' par
%   défaut).
%   PLOTMATRIX(AXE,...) trace dans l'axe donné, qui devient le cadre
%   invisible du tableau, au lieu de l'axe courant. Un second PLOTMATRIX
%   dans le même cadre remplace le premier.
%
%   [S,AX,BIGAX,H,HAX] = PLOTMATRIX(...) rend les nuages, leurs axes, le
%   grand axe qui les encadre, les histogrammes et leurs axes invisibles.
%   Le grand axe reste l'axe courant : TITLE et XLABEL se placent par
%   rapport au tableau entier. S sur la diagonale est une courbe vide.
%
%   Exemples :
%      X = randn(200, 3);
%      X(:, 3) = X(:, 1) + 0.3 * randn(200, 1);
%      plotmatrix(X);                % la liaison 1-3 saute aux yeux
%      title('Trois variables');
%
%      [S, AX] = plotmatrix(randn(100, 2), randn(100, 3), 'r.');
%      size(AX)                      % 3 2
%      ylabel(AX(1, 1), 'y_1');
%
%   Voir aussi PLOT, SCATTER, SUBPLOT, CORR, PCA.
    if nargin < 1
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if nargin < 3
        style = '.';
    end
    avecY = nargin >= 2 && ~(ischar(Y) || isstring(Y));
    if nargin >= 2 && ~avecY
        style = Y;
    end
    if ~avecY
        Y = X;
    end
    if size(X, 1) ~= size(Y, 1)
        error('MATLAB:plotmatrix:InvalidMatrices', 'X and Y must have the same number of rows.');
    end
    colonnes = size(X, 2);
    lignes = size(Y, 2);

    % Le grand axe : le cadre du tableau. Ce qu'un tableau d'avant y avait
    % posé s'en va.
    BigAx = gca;
    if isstruct(BigAx.UserData) && isfield(BigAx.UserData, 'plotmatrix')
        anciens = BigAx.UserData.plotmatrix;
        for k = 1:numel(anciens)
            if ishandle(anciens{k})
                delete(anciens{k});
            end
        end
    end
    cla(BigAx, 'reset');
    BigAx.Visible = 'off';
    figureCadre = ancestor(BigAx, 'figure');
    % Dans une disposition en tuiles, les nuages se partagent la tuile du
    % grand axe.
    porteur = BigAx.Parent;
    tuile = matlibre_tuile_partagee(BigAx, lignes, colonnes);
    cadre = BigAx.Position;
    largeur = cadre(3) / colonnes;
    hauteur = cadre(4) / lignes;
    marge = 0.02;

    S = gobjects(lignes, colonnes);
    AX = gobjects(lignes, colonnes);
    H = gobjects(1, 0);
    HAx = gobjects(1, 0);
    poses = {};
    if ~isempty(tuile)
        poses = {tuile};
    end
    bornesX = zeros(colonnes, 2);
    for j = 1:colonnes
        bornesX(j, :) = bornesDe(X(:, j));
    end
    for i = 1:lignes
        bornesY = bornesDe(Y(:, i));
        for j = 1:colonnes
            if isempty(tuile)
                place = [cadre(1) + (j - 1) * largeur, cadre(2) + (lignes - i) * hauteur, ...
                         largeur * (1 - marge), hauteur * (1 - marge)];
                AX(i, j) = axes('Parent', porteur, 'Position', place);
                poses{end + 1} = AX(i, j);                %#ok<AGROW>
            else
                AX(i, j) = nexttile(tuile, (i - 1) * colonnes + j);
            end
            diagonale = ~avecY && i == j;
            if diagonale
                S(i, j) = plot(AX(i, j), NaN, NaN, char(style));
            else
                S(i, j) = plot(AX(i, j), X(:, j), Y(:, i), char(style));
            end
            % Les graduations suivent les nuages, au bord du tableau.
            xlim(AX(i, j), bornesX(j, :));
            ylim(AX(i, j), bornesY);
            box(AX(i, j), 'on');
            if i < lignes
                xticklabels(AX(i, j), {});
            end
            if j > 1
                yticklabels(AX(i, j), {});
            end
            if diagonale
                if isempty(tuile)
                    HAx(1, end + 1) = axes('Parent', porteur, 'Position', place); %#ok<AGROW>
                    poses{end + 1} = HAx(end);            %#ok<AGROW>
                else
                    HAx(1, end + 1) = axes('Parent', tuile); %#ok<AGROW>
                    HAx(end).Layout.Tile = (i - 1) * colonnes + j;
                end
                histogram(HAx(end), X(:, j));
                enfants = HAx(end).Children;
                H(1, end + 1) = enfants(1);               %#ok<AGROW>
                xlim(HAx(end), bornesX(j, :));
                HAx(end).Visible = 'off';
            end
        end
    end
    if isempty(H)
        H = [];
        HAx = [];
    end
    BigAx.UserData = struct('plotmatrix', {poses});
    set(figureCadre, 'CurrentAxes', BigAx);
    if nargout == 0
        clear S AX BigAx H HAx;
    end
end

function b = bornesDe(v)
    v = double(v(isfinite(v)));
    if isempty(v)
        b = [0 1];
        return;
    end
    b = [min(v), max(v)];
    ecart = b(2) - b(1);
    if ecart == 0
        ecart = max(abs(b(1)), 1);
    end
    b = b + 0.05 * ecart * [-1 1];
end
