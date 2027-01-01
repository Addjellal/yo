% Chaque opération sur une matrice creuse rend ce que rend le même calcul en
% plein, avec le rangement que dit la page « Sparse Matrix Operations » ; et les
% grandes matrices ne passent par aucune matrice pleine.
rng(3);
formes = [1 1; 1 7; 6 1; 5 4; 4 6; 9 9; 0 3; 3 0; 0 0];
for essai = 1:180
    forme = formes(mod(essai - 1, size(formes, 1)) + 1, :);
    genre = mod(floor((essai - 1) / 9), 4);
    A = tirage(forme, genre);
    B = tirage(forme, mod(genre + floor(essai / 36), 4));
    verifierFonctions(A, B);
    verifierLecture(A);
    verifierEcriture(A, B);
    verifierBinaires(A, B);
end

%% Ce que rendent les pages : creux, plein, classe
S = sparse([1 0 2; 0 0 3]);
assert(issparse(sum(S)) && issparse(max(S)) && issparse(any(S)) && issparse(diag(S)));
assert(issparse(S > 1) && islogical(S > 1));
assert(issparse(S & ones(2, 3)) && issparse(S .* ones(2, 3)));
assert(~issparse(S + ones(2, 3)) && ~issparse(S + 1) && issparse(S + S) && issparse(S == S));
assert(issparse(S(1, :)) && issparse(S(:)) && issparse(S(S > 1)) && issparse(S(2, 3)));
assert(~issparse(find(S)) && ~issparse(nnz(S)) && ~issparse(size(S)) && ~issparse(full(S)));
assert(issparse(kron(S, [1 2])) && issparse(kron([1 2], S)));
assert(isequal(size(find(sparse(1, 4))), [1 0]) && isequal(size(find(sparse(4, 4))), [0 1]));
assert(islogical(sparse([true false])) && islogical(full(sparse([true false]))));
assert(islogical(sparse([1 1], [1 1], true)) && nnz(sparse([1 1], [1 1], [1 -1])) == 0);
assert(isequal(full(sparse([2 1 2], [1 1 1], [1i 2 3], 2, 2)), [2 0; 3 + 1i 0]));
assert(isequal(nonzeros(sparse([0 1i 2])), [1i; 2]) && ~isreal(sparse(1i)) && isreal(S));

%% Les erreurs restent celles du plein
refuse(@() S(3, 1), 'MATLAB:badsubscript');
refuse(@() S(7), 'MATLAB:badsubscript');
refuse(@() S(0, 1), 'MATLAB:badsubscript');
refuse(@() S{1}, 'MATLAB:cellRefFromNonCell');
refuse(@() S + sparse(3, 3), 'MATLAB:sizeDimensionsMustMatch');
refuse(@() [S; sparse(1, 2)], 'MATLAB:catenate:dimensionMismatch');
refuse(@() sparse(3, 1, 1, 2, 2), 'MATLAB:sparse:badSubscript');
refuse(@() ecrire(S, {1, ':'}, [1 2]), 'MATLAB:subsassigndimmismatch');
refuse(@() ecrire(S, {7}, 1), 'MATLAB:resizeMatrix');

%% any passe les NaN, et regarde les deux parties d'un complexe
assert(~any([NaN 0]) && any([NaN 1]) && all([NaN 1]));
assert(isequal(any([1i 0; 0 0]), [true false]) && isequal(all([1i 1; 1 1]), [true true]));

%% Le produit d'une pleine et d'une creuse
F = magic(3);
assert(isequal(F * sparse([0 1 0; 2 0 0; 0 0 3]), F * [0 1 0; 2 0 0; 0 0 3]));
% Un complexe ecrit dans un creux sans aucun non-nul garde sa partie imaginaire.
Z = sparse(3, 3);
Z(2, 2) = 2 + 3i;
assert(Z(2, 2) == 2 + 3i && nnz(Z) == 1);
Z = sparse(3, 3);
Z(5) = 4i;
assert(Z(5) == 4i);
Z = sparse([1i 0; 2 3]);
assert(isequal(Z * Z, full(Z) * full(Z)) && isequal(Z * [1; 1i], full(Z) * [1; 1i]));
assert(isequal(Z', full(Z)') && isequal(Z.', full(Z).') && isequal(Z ^ 3, full(Z) ^ 3));

%% Un enregistrement garde la classe d'un creux logique
fichier = [tempname '.mat'];
masque = S > 1;
save(fichier, 'masque');
relu = load(fichier);
delete(fichier);
assert(issparse(relu.masque) && islogical(relu.masque) && isequal(relu.masque, masque));

%% En grand : en plein, chacune demanderait 80 Go
n = 1e5;
G = sparse(mod((1:5 * n) * 7919, n) + 1, mod((1:5 * n) * 104729, n) + 1, 1:5 * n, n, n);
[i, j, v] = find(G);
assert(numel(v) == nnz(G) && isequal(sparse(i, j, v, n, n), G));
assert(sum(sum(G)) == sum(v) && full(sum(G, 'all')) == sum(v) && max(max(G)) == max(v));
H = G.';
assert(isequal(G(i(5), j(5)), v(5)) && isequal(G(:, j(5)).', H(j(5), :)));
assert(isequal(subsref(G, substruct('()', {i(5), ':'})), G(i(5), :)));
assert(nnz(G > 10) == nnz(v > 10) && isequal(G(G > 10), v(v > 10)));
assert(isequal(tril(G) + triu(G, 1), G) && isequal(nnz([G G; G G]), 4 * nnz(G)));
assert(isequal(abs(-G), G) && nnz(G .* G') == nnz(G & G'));
assert(isequal(diag(diag(G)) .* speye(n), G .* speye(n)) && ~any(any(G ~= G)));
H = G;
H(G > 10) = 1;
H(3, 4) = 9;
H(:, 7) = 0;
H(8, :) = 2;
assert(H(3, 4) == 9 && nnz(H(:, 7)) == 1 && nnz(H(8, :)) == n);
H(:, 1:n - 2) = [];
assert(isequal(size(H), [n 2]) && isequal(size(kron(speye(3), G)), [3 * n 3 * n]));
assert(~all(all(G)) && isequal(size(G(1:2:n, [5 5 1])), [n / 2 3]));
refuse(@() G(:), 'MATLAB:pmaxsize');

disp('test_creux : tout est correct');

function A = tirage(forme, genre)
    A = round(8 * rand(forme) - 4) .* (rand(forme) < 0.5);
    A = A + 0;    % sans -0, qu'un creux ne range pas
    if genre == 1, A = A + 1i * round(4 * rand(forme) - 2) .* (rand(forme) < 0.4); end
    if genre == 2, A = A > 0; end
    if genre == 3
        A(rand(forme) < 0.15) = NaN;
        A(rand(forme) < 0.15) = Inf;
    end
    if size(A, 1) > 3, A(2, :) = 0; end
    if size(A, 2) > 3, A(:, 3) = 0; end
    if ~isreal(A) && all(imag(A(:)) == 0), A = real(A); end
end

% Le même résultat : taille, classe et valeurs.
function pareil(r, attendu, quoi, A, creux)
    juste = isequal(size(r), size(attendu)) && strcmp(class(r), class(attendu)) && ...
            isequaln(full(r), attendu) && (nargin < 5 || issparse(r) == creux);
    if juste && issparse(r), juste = all(nonzeros(r) ~= 0) && nnz(r) == nnz(attendu); end
    if ~juste
        disp(A), disp(r), disp(attendu)
        error('%s : %s %s au lieu de %s %s', quoi, class(r), mat2str(size(r)), ...
              class(attendu), mat2str(size(attendu)));
    end
end

function verifierFonctions(A, B)
    S = sparse(A);
    pareil(S, A, 'sparse', A, true);
    unaires = {@abs, @sum, @(x) sum(x, 1), @(x) sum(x, 2), @(x) sum(x, 'all'), @any, ...
               @(x) any(x, 1), @(x) any(x, 2), @(x) any(x, 'all'), @all, @(x) all(x, 1), ...
               @(x) all(x, 2), @(x) all(x, 'all'), @diag, @(x) diag(x, 1), @(x) diag(x, -2), ...
               @transpose, @ctranspose, @(x) -x, @real, @imag, @conj, @sign, @isnan, ...
               @double, @(x) sum(x, 'omitnan'), @(x) sum(x, 2, 'omitnan'), @(x) abs(x) > 1, ...
               @(x) x .^ 2, @(x) x', @(x) x.', @(x) 2 * x, @(x) x / 4, @(x) x .* -1};
    for k = 1:numel(unaires)
        pareil(unaires{k}(S), unaires{k}(A), func2str(unaires{k}), A, true);
    end
    for k = -2:2
        pareil(tril(S, k), tril(A, k), 'tril', A, true);
        pareil(triu(S, k), triu(A, k), 'triu', A, true);
    end
    if ~any(isnan(A(:))), pareil(~S, ~A, 'not', A, true); end
    extremes = {@max, @min};
    for k = 1:2
        f = extremes{k};
        pareil(f(S), f(A), func2str(f), A, true);
        for dim = 1:2
            [r, i] = f(S, [], dim);
            [ra, ia] = f(A, [], dim);
            pareil(r, ra, [func2str(f) ' dim'], A, true);
            pareil(i, ia, [func2str(f) ' rang'], A, false);
        end
        [r, i] = f(S, [], 'all');
        [ra, ia] = f(A, [], 'all');
        pareil(r, ra, [func2str(f) ' all'], A, true);
        pareil(i, ia, [func2str(f) ' rang all'], A, false);
        pareil(f(S, 0), f(A, 0), [func2str(f) ' et 0'], A);
        pareil(f(S, 1), f(A, 1), [func2str(f) ' et 1'], A);
        pareil(f(S, sparse(B)), f(A, B), [func2str(f) ' de deux'], A, true);
    end
    pareil(nonzeros(S), reshape(A(A ~= 0), [], 1), 'nonzeros', A, false);
    pareil(find(S), find(A), 'find', A, false);
    pareil(find(S, 2), find(A, 2), 'find 2', A, false);
    pareil(find(S, 2, 'last'), find(A, 2, 'last'), 'find last', A, false);
    [i, j] = find(S);
    [ia, ja] = find(A);
    pareil(i, ia, 'find i', A, false);
    pareil(j, ja, 'find j', A, false);
    [~, j, v] = find(S, 3, 'last');
    [~, ja, va] = find(A, 3, 'last');
    pareil(j, ja, 'find j last', A, false);
    pareil(v, va, 'find v last', A, false);
    pareil(kron(S, sparse(B)), kron(A, B), 'kron', A, true);
    pareil(kron([1 0; 2 3], S), kron([1 0; 2 3], A), 'kron plein', A, true);
end

function verifierLecture(A)
    S = sparse(A);
    [m, n] = size(A);
    pareil(S(:), A(:), '(:)', A, true);
    pareil(S(:, :), A(:, :), '(:,:)', A, true);
    pareil(S([]), A([]), '([])', A, true);
    M = rand(m, n) < 0.5;
    pareil(S(M), A(M), '(masque)', A, true);
    pareil(S(sparse(M)), A(M), '(masque creux)', A, true);
    if isempty(A), return, end
    k = randi(m * n, 1, 5);
    pareil(S(k), A(k), '(k)', A, true);
    pareil(S(k'), A(k'), '(k'')', A, true);
    pareil(S([k; k]), A([k; k]), '(matrice)', A, true);
    pareil(S(end), A(end), '(end)', A, true);
    i = randi(m, 1, 9);
    j = randi(n, 1, 7);
    pareil(S(i, j), A(i, j), '(i,j)', A, true);
    pareil(S(i(1), j(1)), A(i(1), j(1)), '(i,j) seul', A, true);
    pareil(S(i(1), :), A(i(1), :), '(i,:)', A, true);
    pareil(S(:, j), A(:, j), '(:,j)', A, true);
    pareil(S(M(:, 1), :), A(M(:, 1), :), '(masque,:)', A, true);
    pareil(S(:, M(1, :)), A(:, M(1, :)), '(:,masque)', A, true);
    pareil(S(m:-1:1, n:-1:1), A(m:-1:1, n:-1:1), 'retournee', A, true);
    pareil(S([], j), A([], j), '([],j)', A, true);
    pareil(S(i(1), j(1), 1), A(i(1), j(1), 1), '(i,j,1)', A);
end

function A = ecrire(A, indices, v)
    A(indices{:}) = v;
end

function A = oter(A, indices)
    A(indices{:}) = [];
end

function verifierEcriture(A, B)
    S = sparse(A);
    [m, n] = size(A);
    if islogical(A), B = B ~= 0 & B == B; end
    if isempty(A)
        if ~islogical(A)
            pareil(ecrire(S, {4, 5}, 3), ecrire(A, {4, 5}, 3), 'vide (4,5) = 3', A, true);
        end
        return
    end
    i = randi(m, 1, 4);
    j = randi(n, 1, 3);
    k = randi(m * n, 1, 5);
    M = rand(m, n) < 0.4;
    T = B(randi(m * n, 4, 3));
    x = B(1);
    cas = {{i(1), j(1)}, x; {i(1), j(1)}, 0; {i(1), j(1)}, 1; {':', j(1)}, x; {i, ':'}, 0; ...
           {i, j}, T; {i, j}, x; {':', ':'}, B; {':'}, B; {':'}, 0; {k(1)}, 1; {k}, x; ...
           {k}, B(k); {M}, x; {M}, B(M); {M(:, 1), ':'}, 0; {m + 2, n + 1}, 1; {':', n + 2}, x; ...
           {[m + 1, 1], j}, x; {i(1), ':'}, B(1, :)};
    for c = 1:size(cas, 1)
        quoi = sprintf('ecriture %d', c);
        attendu = ecrire(A, cas{c, 1}, cas{c, 2});
        pareil(ecrire(S, cas{c, 1}, cas{c, 2}), attendu, quoi, A, true);
        pareil(ecrire(S, cas{c, 1}, sparse(cas{c, 2})), attendu, [quoi ' creuse'], A, true);
    end
    if m == 1 || n == 1
        pareil(ecrire(S, {m * n + 3}, 1), ecrire(A, {m * n + 3}, 1), 'allongee', A, true);
        pareil(oter(S, {k}), oter(A, {k}), 'otee', A, true);
    end
    pareil(oter(S, {':', j}), oter(A, {':', j}), 'colonnes otees', A, true);
    pareil(oter(S, {i, ':'}), oter(A, {i, ':'}), 'lignes otees', A, true);
    pareil(S, A, 'intacte', A, true);
end

function verifierBinaires(A, B)
    S = sparse(A);
    T = sparse(B);
    ops = {@plus, @minus, @times, @eq, @ne, @lt, @le, @gt, @ge, @rdivide};
    reels = {@and, @or};
    if ~any(isnan([A(:); B(:)])), ops = [ops reels]; end
    for k = 1:numel(ops)
        f = ops{k};
        nom = func2str(f);
        pareil(f(S, T), f(A, B), nom, A, true);
        pareil(f(S, B), f(A, B), [nom ' mixte'], A);
        pareil(f(A, T), f(A, B), [nom ' mixte 2'], A);
        for x = [0 1 -2]
            pareil(f(S, x), f(A, x), [nom ' scalaire'], A);
            pareil(f(x, S), f(x, A), [nom ' scalaire 2'], A);
        end
        if isempty(A), continue, end
        pareil(f(S, T(1, :)), f(A, B(1, :)), [nom ' ligne'], A, true);
        pareil(f(T(:, 1), S), f(B(:, 1), A), [nom ' colonne'], A, true);
        pareil(f(S, B(:, 1)), f(A, B(:, 1)), [nom ' colonne pleine'], A);
        pareil(f(S(1, :), T(:, 1)), f(A(1, :), B(:, 1)), [nom ' croisees'], A, true);
    end
    pareil([S T], [A B], '[S T]', A, true);
    pareil([S; T], [A; B], '[S; T]', A, true);
    pareil([S B], [A B], '[S B]', A, true);
    pareil([A; T; A], [A; B; A], '[A; T; A]', A, true);
    pareil([S []], [A []], '[S []]', A, true);
    pareil([sparse(0, 2); S], [zeros(0, 2); A], '[vide; S]', A, true);
    if ~any(isnan([A(:); B(:)])) && ~any(isinf([A(:); B(:)]))
        pareil(S * T', A * B', 'S*T''', A, true);
        % un scalaire met S à l'échelle, et la laisse creuse
        if isscalar(A), return, end
        pareil(S * B', A * B', 'S*B''', A, false);
        pareil(A * T', A * B', 'A*T''', A, false);
    end
end

function refuse(f, identifiant)
    try
        f();
    catch e
        assert(strcmp(e.identifier, identifiant), '%s au lieu de %s', e.identifier, identifiant);
        return
    end
    error('aucune erreur, %s attendue', identifiant);
end
