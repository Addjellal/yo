function b = cplxpair(a, tol, dim)
%CPLXPAIR Range des complexes par paires conjuguées.
%   B = CPLXPAIR(A) trie A : les paires d'abord, par partie réelle
%   croissante, celui de partie imaginaire négative en tête de chacune,
%   puis les réels. Les paires rendues sont exactement conjuguées.
%   B = CPLXPAIR(A,TOL) change la tolérance, 100*eps par défaut,
%   relative au module de chaque élément.
%   B = CPLXPAIR(A,[],DIM) ou (A,TOL,DIM) travaille le long de DIM ; sinon
%   c'est la première dimension qui ne vaut pas 1.
%   Un complexe sans conjugué est une erreur.
%
%   Exemple :
%      cplxpair([1+2i 3 1-2i])      % [1-2i 1+2i 3]
%
%   Voir aussi SORT, ROOTS, CONJ, EIG.
    if nargin < 2 || isempty(tol), tol = 100 * eps(class(real(a))); end
    if nargin < 3, dim = find(size(a) ~= 1, 1); end
    if isempty(a) || isempty(dim), dim = 1; end
    ordre = [dim, setdiff(1:max(ndims(a), dim), dim)];
    b = permute(a, ordre);
    taille = size(b);
    for k = 1:prod(taille(2:end))
        b(:, k) = ranger(b(:, k), tol);
    end
    b = ipermute(b, ordre);
end

function b = ranger(a, tol)
    reels = abs(imag(a)) <= tol * abs(a);
    r = sort(real(a(reels)));
    c = a(~reels);
    bas = c(imag(c) < 0);
    haut = c(imag(c) > 0);
    if numel(bas) ~= numel(haut), impossible(), end
    [~, i] = sortrows([real(bas) imag(bas)]);
    bas = bas(i);
    paires = zeros(2, numel(bas), 'like', a);
    for k = 1:numel(bas)
        [ecart, j] = min(abs(haut - conj(bas(k))));
        if ecart > tol * abs(bas(k)), impossible(), end
        haut(j) = [];
        paires(:, k) = [bas(k); conj(bas(k))];
    end
    b = [paires(:); r];
end

function impossible()
    error('MATLAB:cplxpair:ComplexNumbersPaired', 'Complex numbers can''t be paired.');
end
