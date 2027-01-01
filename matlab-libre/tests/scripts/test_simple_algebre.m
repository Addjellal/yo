% Une fonction d'algèbre qui reçoit un single rend un single, avec la valeur
% du calcul en double arrondie ; les indices, les permutations et les rangs
% restent des doubles (pages lu, chol et qr : « the output arguments are also
% single except those that are related to indexing »).
A = [4 1 0; 1 3 1; 0 1 2];
b = [1; 2; 3];
P = cat(3, A, 2 * A + 1);
Z = A + 1i * [0 1 0; 0 0 2; 1 0 0];

% nom, arguments, et une lettre par sortie : s en single, d en double
cas = {@inv, {A}, 's'; @pinv, {A}, 's'; @det, {A}, 's'; @trace, {A}, 's'; @rank, {A}, 'd'; ...
       @cond, {A}, 's'; @cond, {A, 1}, 's'; @rcond, {A}, 's'; @norm, {A}, 's'; ...
       @norm, {b, 1}, 's'; @norm, {A, 'fro'}, 's'; @expm, {A}, 's'; @logm, {A}, 's'; ...
       @sqrtm, {A}, 's'; @null, {[1 1; 1 1]}, 's'; @orth, {A}, 's'; @rref, {A}, 'sd'; ...
       @lu, {A}, 's'; @lu, {A}, 'ss'; @lu, {A}, 'ssd'; @qr, {A}, 's'; @qr, {A}, 'ss'; ...
       @qr, {A}, 'ssd'; @chol, {A}, 's'; @chol, {A}, 'sd'; @eig, {A}, 's'; @eig, {A}, 'ss'; ...
       @eig, {A, eye(3)}, 's'; @svd, {A}, 's'; @svd, {A}, 'sss'; @schur, {A}, 'ss'; ...
       @hess, {A}, 'ss'; @linsolve, {A, b}, 's'; @mldivide, {A, b}, 's'; ...
       @mrdivide, {b', A}, 's'; @mldivide, {[A; 1 1 1], [b; 4]}, 's'; @mpower, {A, 2}, 's'; ...
       @mtimes, {A, b}, 's'; @kron, {A, b}, 's'; @dot, {b, b}, 's'; @cross, {b, A(:, 1)}, 's'; ...
       @cov, {A}, 's'; @corrcoef, {A}, 's'; @normest, {A}, 's'; @condest, {A}, 's'; ...
       @sylvester, {A, A, A}, 's'; @lsqminnorm, {A, b}, 's'; @lsqnonneg, {A, b}, 's'; ...
       @eigs, {A, 2}, 's'; @eigs, {A, 2}, 'ss'; @svds, {A, 2}, 's'; @svds, {A, 2}, 'sss'; ...
       @pageinv, {P}, 's'; @pageinv, {A}, 's'; @pagemtimes, {P, P}, 's'; ...
       @pagemldivide, {P, b}, 's'; @pagesvd, {P}, 's'; @pagesvd, {P}, 'sss'; ...
       @inv, {Z}, 's'; @eig, {Z}, 's'; @svd, {Z}, 'sss'; @mldivide, {Z, b}, 's'; @det, {Z}, 's'};
for k = 1:size(cas, 1)
    [f, args, classes] = cas{k, :};
    nom = func2str(f);
    doubles = cell(1, numel(classes));
    simples = doubles;
    [doubles{:}] = f(args{:});
    enSimple = args;
    enSimple{1} = single(args{1});
    [simples{:}] = f(enSimple{:});
    for s = 1:numel(classes)
        attendue = 'double';
        if classes(s) == 's', attendue = 'single'; end
        assert(isa(doubles{s}, 'double'), '%s, sortie %d : double attendu', nom, s);
        assert(isa(simples{s}, attendue), '%s, sortie %d : %s au lieu de %s', nom, s, ...
               class(simples{s}), attendue);
        ecart = double(simples{s}) - doubles{s};
        assert(all(abs(ecart(:)) <= 1e-4 * (1 + max(abs(doubles{s}(:))))), ...
               '%s, sortie %d : mauvaise valeur', nom, s);
    end
end

%% Le second argument compte aussi
assert(isa(A \ single(b), 'single') && isa(single(b') / A, 'single'));
assert(isa(b' / single(A), 'single'));
assert(isa(dot(b, single(b)), 'single') && isa(linsolve(A, single(b)), 'single'));
assert(isa(eig(A, single(eye(3))), 'single') && isa(2 \ single(A), 'single'));

%% La tolérance est celle de la classe : max(size(A))*eps(norm(A))
B = [1 2; 3 6] / 7 + [0 0; 0 1e-7];
assert(rank(B) == 2 && rank(single(B)) == 1);
assert(size(orth(single(B)), 2) == 1 && size(null(single(B)), 2) == 1 && isempty(null(B)));
assert(norm(pinv(single(B))) < 10 && norm(pinv(B)) > 1e5);

disp('test_simple_algebre : tout est correct');
