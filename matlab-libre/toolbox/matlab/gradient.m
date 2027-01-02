function varargout = gradient(F, varargin)
%GRADIENT Gradient numérique.
%   FX = GRADIENT(F) où F est un vecteur rend ses différences, prises au
%   centre à l'intérieur et d'un seul côté aux deux bouts. C'est la
%   dérivée approchée, avec le même nombre de points que F — au contraire
%   de DIFF, qui en rend un de moins.
%
%   [FX,FY] = GRADIENT(F) où F est une matrice rend les deux dérivées
%   partielles. FX est la dérivée dans le sens des colonnes — l'axe des
%   abscisses —, FY dans le sens des lignes.
%
%   [FX,FY,FZ,...] = GRADIENT(F) où F a N dimensions rend les N dérivées
%   partielles ; la troisième suit la troisième dimension.
%
%   [...] = GRADIENT(F,H) prend un pas H entre les points.
%   [...] = GRADIENT(F,HX,HY) prend un pas par direction. HX et HY
%   peuvent être des vecteurs de coordonnées plutôt que des pas
%   constants ; les différences sont alors prises sur les écarts réels.
%
%   Aux deux extrémités, la différence est décentrée sur un seul
%   intervalle : elle est d'ordre un, alors que l'intérieur est d'ordre
%   deux. C'est la règle de MATLAB.
%
%   Exemples :
%      gradient([1 4 9 16 25])         % [3 4 6 8 9], proche de 2x
%      gradient((0:0.1:1).^2, 0.1)     % proche de 2x
%
%      [X, Y] = meshgrid(-2:0.2:2);
%      Z = X .* exp(-X.^2 - Y.^2);
%      [dx, dy] = gradient(Z, 0.2);
%      contour(X, Y, Z); hold on; quiver(X, Y, dx, dy); hold off
%
%   Voir aussi DIFF, DEL2, DIVERGENCE, CURL, SURFNORM, CONTOUR.
    if ~isa(F, 'single'), F = double(F); end
    if isvector(F)
        forme = size(F);
        h = pasDe(varargin, 1, numel(F));
        varargout{1} = reshape(deriveeCentree(F(:), h), forme);
        return;
    end
    n = max(nargout, 1);
    if n > ndims(F)
        error('MATLAB:gradient:InvalidInputs', ...
              'The number of outputs must not exceed the number of dimensions of F.');
    end
    if numel(varargin) > 1 && numel(varargin) ~= ndims(F)
        error('MATLAB:gradient:InvalidInputs', ...
              'Specify one spacing, or one for each dimension of F.');
    end
    % La première sortie suit les colonnes, la deuxième les lignes.
    dims = [2 1 3:ndims(F)];
    for k = 1:n
        d = dims(k);
        ordre = [d, 1:d-1, d+1:ndims(F)];
        G = permute(F, ordre);
        taille = size(G);
        h = pasDe(varargin, min(k, max(numel(varargin), 1)), taille(1));
        G = deriveeCentree(reshape(G, taille(1), []), h);
        varargout{k} = ipermute(reshape(G, taille), ordre);
    end
end

function h = pasDe(pas, rang, n)
%PASDE Les abscisses de la direction demandée, d'après son pas.
    if numel(pas) < rang || isempty(pas{rang})
        h = (1:n)';
        return;
    end
    a = double(pas{rang});
    if isscalar(a)
        h = (0:n - 1)' * a;
    else
        h = a(:);
        if numel(h) ~= n
            error('MATLAB:gradient:SizeMismatch', ...
                  'The coordinate vector must match the size of F.');
        end
    end
end

function d = deriveeCentree(v, x)
%DERIVEECENTREE Différences centrées à l'intérieur, décentrées aux bords,
%   colonne par colonne.
    n = size(v, 1);
    d = zeros(size(v), 'like', v);
    if n == 1
        return;
    end
    d(1, :) = (v(2, :) - v(1, :)) / (x(2) - x(1));
    d(n, :) = (v(n, :) - v(n - 1, :)) / (x(n) - x(n - 1));
    d(2:n-1, :) = (v(3:n, :) - v(1:n-2, :)) ./ (x(3:n) - x(1:n-2));
end
