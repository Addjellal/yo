function h = hankel(c, r)
%HANKEL Matrice de Hankel : constante le long de ses antidiagonales.
%   H = HANKEL(C) est carrée, de première colonne C, et nulle sous
%   l'antidiagonale principale.
%   H = HANKEL(C,R) a C pour première colonne et R pour dernière ligne. Si
%   la fin de C et le début de R diffèrent, C l'emporte, avec un
%   avertissement.
%
%   Exemple :
%      hankel([2 4 6], [6 5 4 3 2 1])      % [2 4 6 5 4 3; 4 6 5 4 3 2; 6 5 4 3 2 1]
%
%   Voir aussi TOEPLITZ, VANDER, HADAMARD, HILB.
    c = c(:);
    n = numel(c);
    if nargin < 2
        r = zeros(n, 1, 'like', c);
    else
        r = r(:);
        if n > 0 && ~isempty(r) && c(n) ~= r(1)
            warning('MATLAB:hankel:AntiDiagonalConflict', ...
                    ['Last element of input column does not match first element of input ' ...
                     'row.\nColumn wins anti-diagonal conflict.']);
        end
    end
    m = numel(r);
    suite = [c; r(2:end)];
    h = reshape(suite((1:n)' + (0:m-1)), n, m);
end
