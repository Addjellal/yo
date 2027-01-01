function X = sylvester(A, B, C)
%SYLVESTER Résout l'équation de Sylvester A*X + X*B = C.
%   X = SYLVESTER(A,B,C) rend la solution X, de la taille de C, de
%   A*X + X*B = C, où A est m×m, B n×n et C m×n. La solution est unique
%   quand A et -B n'ont aucune valeur propre commune ; sinon le système
%   est singulier, et la résolution le dit par un avertissement.
%
%   La méthode est celle de Bartels et Stewart : A et B sont ramenées à
%   leurs formes de Schur complexes, A = U*T*U' et B = V*S*V', triangulaires ;
%   T*Y + Y*S = U'*C*V se résout alors colonne par colonne, par des
%   systèmes triangulaires, et X = U*Y*V'. Des données réelles donnent une
%   solution réelle.
%
%   Exemple :
%      A = [1 2; 3 4];
%      B = [5 0; 0 6];
%      C = [1 0; 0 1];
%      X = sylvester(A, B, C);
%      norm(A*X + X*B - C) < 1e-12   % true
%
%   Voir aussi SCHUR, LYAP, MLDIVIDE.
    if nargin < 3
        error('MATLAB:minrhs', 'Not enough input arguments.');
    end
    if ~ismatrix(A) || size(A, 1) ~= size(A, 2)
        error('MATLAB:sylvester:inputANotSquare', 'Input A must be a square matrix.');
    end
    if ~ismatrix(B) || size(B, 1) ~= size(B, 2)
        error('MATLAB:sylvester:inputBNotSquare', 'Input B must be a square matrix.');
    end
    m = size(A, 1);
    n = size(B, 1);
    if ~isequal(size(C), [m n])
        error('MATLAB:sylvester:inputCSize', ...
              'Input C must be of size %d-by-%d, the number of rows of A by that of B.', m, n);
    end
    reel = isreal(A) && isreal(B) && isreal(C);
    [U, T] = schur(double(A), 'complex');
    [V, S] = schur(double(B), 'complex');
    F = U' * double(C) * V;
    Y = zeros(m, n);
    I = eye(m);
    for j = 1:n
        droite = F(:, j) - Y(:, 1:j - 1) * S(1:j - 1, j);
        Y(:, j) = (T + S(j, j) * I) \ droite;
    end
    X = U * Y * V';
    if reel
        X = real(X);
    end
    if isa(A, 'single') || isa(B, 'single') || isa(C, 'single')
        X = single(X);
    end
end
