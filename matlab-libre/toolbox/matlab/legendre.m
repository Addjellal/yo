function p = legendre(n, x, normalisation)
%LEGENDRE Fonctions de Legendre associées, de degré N et d'ordre 0 à N.
%   P = LEGENDRE(N,X) : la ligne M+1 porte l'ordre M, et les dimensions
%   suivantes celles de X, ou une colonne par élément si X est un vecteur.
%   X est réel, entre -1 et 1, et N un entier positif ou nul. Le signe
%   (-1)^M est compris.
%   P = LEGENDRE(N,X,'sch') rend les fonctions à demi normalisées de
%   Schmidt, et 'norm' les fonctions normalisées, dont le carré a pour
%   intégrale 1 de -1 à 1. 'unnorm' est le défaut.
%
%   Exemple :
%      legendre(2, [0 0.1 0.2])      % [-0.5 -0.485 -0.44; 0 -0.2985 -0.5879; 3 2.97 2.88]
%
%   Voir aussi POLYVAL, GAMMA, BESSELJ.
    if nargin < 3, normalisation = 'unnorm'; end
    if ~isscalar(n) || ~isreal(n) || n < 0 || n ~= fix(n)
        error('MATLAB:legendre:InvalidN', 'N must be a positive scalar integer.');
    end
    if ~isreal(x) || any(abs(x(:)) > 1)
        error('MATLAB:legendre:XOutOfRange', 'X must be real and in the range (-1,1).');
    end
    genre = find(strcmpi(normalisation, {'unnorm', 'sch', 'norm'}));
    if isempty(genre)
        error('MATLAB:legendre:InvalidNormalization', ...
              'Normalization must be ''unnorm'', ''sch'', or ''norm''.');
    end
    n = double(n);
    ligne = reshape(x, 1, []);
    sinus = sqrt((1 - ligne) .* (1 + ligne));
    p = zeros(n + 1, numel(x), 'like', x);
    % D'abord l'ordre égal au degré, puis le degré monte à ordre fixé.
    diagonale = ones(1, numel(x), 'like', x);
    if genre > 1, diagonale = diagonale / sqrt(2); end
    for m = 0:n
        if m > 0
            if genre == 1
                diagonale = -(2 * m - 1) * diagonale .* sinus;
            else
                diagonale = sqrt((2 * m + 1) / (2 * m)) * diagonale .* sinus;
            end
        end
        avant = zeros(1, numel(x), 'like', x);
        q = diagonale;
        for k = m+1:n
            if genre == 1
                suivant = ((2 * k - 1) * ligne .* q - (k + m - 1) * avant) / (k - m);
            else
                suivant = sqrt((2 * k - 1) * (2 * k + 1) / ((k - m) * (k + m))) * ...
                          (ligne .* q - sqrt((k - 1 - m) * (k - 1 + m) / ...
                                             (abs(2 * k - 3) * (2 * k - 1))) * avant);
            end
            avant = q;
            q = suivant;
        end
        p(m+1, :) = q;
    end
    if genre == 2
        p = p / sqrt(n + 0.5);
        p(2:end, :) = p(2:end, :) * sqrt(2);
    end
    if ~isvector(x), p = reshape(p, [n + 1, size(x)]); end
end
