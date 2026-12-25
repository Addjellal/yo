function [n, bordsX, bordsY, rangX, rangY] = histcounts2(x, y, varargin)
%HISTCOUNTS2 Comptage sur un quadrillage à deux dimensions.
%   N = HISTCOUNTS2(X,Y) compte les couples (X,Y) tombant dans chaque case
%   d'un quadrillage choisi d'office. N(i,j) compte la case de la i-ième
%   classe en X et de la j-ième en Y. Une classe comprend son premier bord ;
%   la dernière, les deux.
%
%   N = HISTCOUNTS2(X,Y,NBINS) impose le nombre de classes : un scalaire
%   pour les deux dimensions, ou [NX NY].
%   N = HISTCOUNTS2(X,Y,BORDSX,BORDSY) impose les bords.
%
%   HISTCOUNTS2(...,NOM,VALEUR) :
%      'BinWidth'       [LX LY], la largeur des classes
%      'BinMethod'      'auto', 'scott', 'fd' ou 'integers'
%      'XBinLimits'     [BAS HAUT] : les couples du dehors ne comptent pas
%      'YBinLimits'     de même
%      'Normalization'  'count', 'probability', 'percentage', 'countdensity',
%                       'cumcount', 'pdf' ou 'cdf'
%   De NBINS, 'BinWidth' et 'BinMethod', le dernier donné compte.
%
%   [N,BORDSX,BORDSY,RANGX,RANGY] = HISTCOUNTS2(...) rend aussi les bords, et
%   la classe de chaque élément de X et de Y (0 hors des classes, ou NaN).
%
%   Exemple :
%      x = [1 1 2 3 2 2 1 1 2 3];
%      y = [5 6 3 8 9 1 2 7 5 1];
%      [n, bx, by] = histcounts2(x, y, [3 4])   % bx = [0.6 1.4 2.2 3]
%
%   Voir aussi HISTCOUNTS, HISTOGRAM2, ACCUMARRAY.
    if nargin < 2
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if ~(isnumeric(x) || islogical(x)) || ~(isnumeric(y) || islogical(y)) || ...
       ~isequal(size(x), size(y))
        error('MATLAB:histcounts2:XYSizeMismatch', ...
              'X and Y must be numeric arrays of the same size.');
    end
    r = lireReglages(varargin);
    vx = double(x(:));
    vy = double(y(:));
    dedans = isfinite(vx) & isfinite(vy);
    if ~isempty(r.limitesX)
        dedans = dedans & vx >= r.limitesX(1) & vx <= r.limitesX(2);
    end
    if ~isempty(r.limitesY)
        dedans = dedans & vy >= r.limitesY(1) & vy <= r.limitesY(2);
    end
    bordsX = r.bordsX;
    if isempty(bordsX)
        bordsX = choisirBords(vx(dedans), r, 1, r.limitesX);
    end
    bordsY = r.bordsY;
    if isempty(bordsY)
        bordsY = choisirBords(vy(dedans), r, 2, r.limitesY);
    end
    [~, ~, rangX] = histcounts(x, bordsX);
    [~, ~, rangY] = histcounts(y, bordsY);
    n = zeros(numel(bordsX) - 1, numel(bordsY) - 1);
    cases = [rangX(:), rangY(:)];
    cases = cases(all(cases > 0, 2), :);
    if ~isempty(cases)
        n = accumarray(cases, 1, size(n));
    end
    n = matlibre_normaliser2(n, bordsX, bordsY, numel(x), r.normalisation);
end

function r = lireReglages(entrees)
    r = struct('regle', 'auto', 'valeur', [], 'bordsX', [], 'bordsY', [], ...
               'limitesX', [], 'limitesY', [], 'normalisation', 'count');
    k = 1;
    while k <= numel(entrees) && k <= 2 && isnumeric(entrees{k})
        k = k + 1;
    end
    if k == 2
        r = reglerNombre(r, entrees{1});
    elseif k == 3
        r.bordsX = verifierBords(entrees{1});
        r.bordsY = verifierBords(entrees{2});
    end
    if mod(numel(entrees) - k + 1, 2) ~= 0
        error('MATLAB:histcounts2:ArgNameValueMismatch', ...
              'Arguments must occur in name-value pairs.');
    end
    for k = k:2:numel(entrees)
        nom = lower(char(entrees{k}));
        valeur = entrees{k + 1};
        switch nom
            case 'numbins'
                r = reglerNombre(r, valeur);
            case 'binwidth'
                if ~isnumeric(valeur) || ~any(numel(valeur) == [1 2]) || ...
                   any(~isfinite(valeur)) || any(valeur <= 0)
                    error('MATLAB:histcounts2:InvalidBinWidth', ...
                          'BinWidth must be a two-element vector of positive values.');
                end
                r = regler(r, 'pas', double(valeur(:)') .* [1 1]);
            case 'binmethod'
                methode = lower(char(valeur));
                if ~any(strcmp(methode, {'auto', 'scott', 'fd', 'integers'}))
                    error('MATLAB:histcounts2:InvalidBinMethod', ...
                          'BinMethod must be ''auto'', ''scott'', ''fd'', or ''integers''.');
                end
                r = regler(r, methode, []);
            case 'xbinedges'
                r.bordsX = verifierBords(valeur);
            case 'ybinedges'
                r.bordsY = verifierBords(valeur);
            case {'xbinlimits', 'ybinlimits'}
                if ~isnumeric(valeur) || numel(valeur) ~= 2 || ~(valeur(2) >= valeur(1)) || ...
                   any(~isfinite(valeur))
                    error('MATLAB:histcounts2:InvalidBinLimits', ...
                          'Bin limits must be a two-element vector of nondecreasing values.');
                end
                if nom(1) == 'x'
                    r.limitesX = double(valeur(:)');
                else
                    r.limitesY = double(valeur(:)');
                end
            case 'normalization'
                r.normalisation = lower(char(valeur));
            otherwise
                error('MATLAB:histcounts2:InvalidName', 'Unknown option ''%s''.', ...
                      char(entrees{k}));
        end
    end
end

function r = regler(r, regle, valeur)
    r.regle = regle;
    r.valeur = valeur;
    r.bordsX = [];
    r.bordsY = [];
end

function r = reglerNombre(r, n)
    if ~isnumeric(n) || ~any(numel(n) == [1 2]) || any(~(n >= 1)) || any(n ~= fix(n)) || ...
       any(isinf(n))
        error('MATLAB:histcounts2:InvalidNumBins', ...
              'NumBins must be a positive integer or a vector of two positive integers.');
    end
    r = regler(r, 'nombre', double(n(:)') .* [1 1]);
end

function b = verifierBords(b)
    if ~isnumeric(b) || ~isvector(b) || numel(b) < 2 || any(isnan(b)) || any(diff(b(:)) < 0)
        error('MATLAB:histcounts2:InvalidBinEdges', ...
              'Bin edges must be a vector of nondecreasing values.');
    end
    b = double(b(:)');
end

% Les bords d'une dimension. Scott et Freedman-Diaconis comptent ici en
% N^(-1/4) ; 'auto', dont la page ne dit pas la règle, est celui de HISTCOUNTS.
function b = choisirBords(v, r, k, limites)
    fixe = {};
    if ~isempty(limites)
        fixe = {'BinLimits', limites};
    end
    regle = r.regle;
    entiers = ~isempty(v) && max(v) - min(v) <= 50 && all(v == fix(v));
    if isempty(v) || strcmp(regle, 'nombre')
        nombre = 1;
        if strcmp(regle, 'nombre')
            nombre = r.valeur(k);
        end
        [~, b] = histcounts(v, 'NumBins', nombre, fixe{:});
        return;
    end
    if strcmp(regle, 'pas')
        etendue = max(v) - min(v);
        [~, b] = histcounts(v, 'BinWidth', max(r.valeur(k), etendue / 1022), fixe{:});
        return;
    end
    if strcmp(regle, 'integers') || (strcmp(regle, 'auto') && entiers)
        [~, b] = histcounts(v, 'BinMethod', 'integers', fixe{:});
        return;
    end
    puissance = numel(v) ^ (-1 / 4);
    if strcmp(regle, 'fd')
        largeur = 2 * iqr(v) * puissance;
        if ~(largeur > 0) || (max(v) - min(v)) / largeur > max(numel(v), 100)
            largeur = 0.2 * (max(v) - min(v)) * puissance;
        end
    else
        ecart = std(v);
        if isinf(ecart)      % les carrés débordent : la même chose, ramenée à 1
            ecart = max(abs(v)) * std(v / max(abs(v)));
        end
        largeur = 3.5 * ecart * puissance;
    end
    if ~isempty(limites)
        nombre = 1;
        if largeur > 0
            nombre = min(max(ceil((limites(2) - limites(1)) / largeur), 1), 1024);
        end
        [~, b] = histcounts(v, 'NumBins', nombre, fixe{:});
    else
        b = matlibre_bords_classes(min(v), max(v), max(largeur, (max(v) - min(v)) / 1022));
    end
end
