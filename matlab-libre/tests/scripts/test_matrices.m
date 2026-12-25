% test_matrices.m — construction, indexation et réductions.
disp('--- matrices ---');

A = [1 2 3; 4 5 6];
assert(isequal(size(A), [2 3]));
assert(numel(A) == 6);
assert(ndims(A) == 2);
assert(A(2, 3) == 6);
assert(A(end, end) == 6);
assert(isequal(A(:, 2), [2; 5]));
assert(isequal(A(1, :), [1 2 3]));
assert(isequal(A(:).', [1 4 2 5 3 6]));

% Concaténation.
assert(isequal([A; [7 8 9]], [1 2 3; 4 5 6; 7 8 9]));
assert(isequal([[1;2], [3;4]], [1 3; 2 4]));
assert(isempty([[], []]));

% reshape, permute, transposition.
B = reshape(1:6, 2, 3);
assert(isequal(B, [1 3 5; 2 4 6]));
assert(isequal(B.', [1 2; 3 4; 5 6]));
assert(isequal(reshape(B, 3, 2), [1 4; 2 5; 3 6]));
assert(isequal(fliplr([1 2 3]), [3 2 1]));
assert(isequal(flipud([1; 2]), [2; 1]));

% Construction.
assert(isequal(size(zeros(2, 3)), [2 3]));
assert(all(all(ones(2) == 1)));
assert(isequal(eye(2), [1 0; 0 1]));
assert(numel(linspace(0, 1, 11)) == 11);
assert(abs(linspace(0, 1, 11)(6) - 0.5) < 1e-12);
assert(isequal(repmat([1 2], 2, 2), [1 2 1 2; 1 2 1 2]));

% Indexation logique et affectation.
v = 1:6;
v(v > 4) = 0;
assert(isequal(v, [1 2 3 4 0 0]));
w = 1:5;
w([1 3]) = [];
assert(isequal(w, [2 4 5]));

% Croissance.
c = [];
for k = 1:4
    c(end+1) = k * k;
end
assert(isequal(c, [1 4 9 16]));

% Réductions.
M = [1 2; 3 4];
assert(isequal(sum(M), [4 6]));
assert(isequal(sum(M, 2), [3; 7]));
assert(sum(M(:)) == 10);
assert(isequal(prod(M), [3 8]));
assert(isequal(cumsum([1 2 3]), [1 3 6]));
assert(isequal(max(M), [3 4]));
[valeur, indice] = max([3 9 4]);
assert(valeur == 9 && indice == 2);
assert(isequal(sort([3 1 2]), [1 2 3]));
[trie, ordre] = sort([3 1 2]);
assert(isequal(ordre, [2 3 1]));
assert(isequal(find([0 1 0 1]), [2 4]));
assert(any([0 0 1]));
assert(~all([1 0 1]));
assert(isequal(unique([3 1 3 2]), [1 2 3]));
assert(isequal(diff([1 4 9]), [3 5]));
assert(isequal(cross([1 0 0], [0 1 0]), [0 0 1]));
assert(dot([1 2], [3 4]) == 11);

% Expansion implicite.
assert(isequal([1; 2] + [10 20], [11 21; 12 22]));

% Diagonales et triangles.
assert(isequal(diag([1 2]), [1 0; 0 2]));
assert(isequal(diag([1 2; 3 4]), [1; 4]));
assert(isequal(triu([1 2; 3 4]), [1 2; 0 4]));
assert(isequal(tril([1 2; 3 4]), [1 0; 3 4]));

% Tableaux à trois dimensions.
T = zeros(2, 2, 2);
T(:, :, 2) = [1 2; 3 4];
assert(ndims(T) == 3);
assert(T(2, 2, 2) == 4);
assert(size(T, 3) == 2);

% MATLAB ne conserve jamais de dimension singleton en queue au-dela de la
% deuxieme : un tableau demande en 2x2x1x1 est une matrice 2x2.
assert(isequal(size(zeros(2, 2, 1, 1)), [2 2]));
assert(isequal(size(ones([2 2 1 1])), [2 2]));
assert(isequal(size(false(2, 2, 1, 1)), [2 2]));
assert(isequal(size(rand(2, 3, 1)), [2 3]));
assert(isequal(size(cell(2, 2, 1, 1)), [2 2]));
assert(isequal(size(reshape(1:4, 2, 2, 1, 1)), [2 2]));
assert(ndims(zeros(2, 2, 1, 1)) == 2);
% Les singletons interieurs et de tete restent.
assert(isequal(size(ones(1, 1, 3)), [1 1 3]));
assert(isequal(size(zeros(2, 1, 3)), [2 1 3]));
assert(isequal(size(zeros(2, 1, 1)), [2 1]));
% Une dimension nulle n'est pas un singleton.
assert(isequal(size(zeros(0, 3)), [0 3]));

%% ------------------------------------------- nombres complexes
% Ecrire un complexe dans un tableau reel rend le tableau complexe, y
% compris quand l'ecriture fait grandir le tableau.
p = zeros(0, 1);
p(end+1, 1) = 1 + 2i;
p(end+1, 1) = 3 + 4i;
assert(isequal(p, [1+2i; 3+4i]));
t = [];
t(3) = 2 + 3i;
assert(isequal(t, [0 0 2+3i]));
q = zeros(2, 1);
q(1) = 1 + 2i;
assert(q(1) == 1+2i && q(2) == 0);
r = [1 2 3];
r(2) = 5i;
assert(isequal(r, [1 5i 3]));

% complex() force le stockage complexe : contrairement a une somme, la
% partie imaginaire nulle n'est pas abandonnee.
assert(~isreal(complex(0, 0)));
assert(~isreal(complex(3)));
assert(~isreal(complex(zeros(2, 2))));
assert(isreal(1 + 0i));                 % une somme, elle, se reduit
assert(complex(3, 0) == 3);
assert(isequal(class(complex(single(1), single(2))), 'single'));
assert(isequal(size(complex(zeros(2, 3))), [2 3]));

% z^n a exposant entier reel passe par carres successifs, comme MATLAB :
% le resultat est exact quand il peut l'etre.
assert((1+2i)^2 == -3+4i);
assert((1+1i)^4 == -4);
assert((2+0i)^3 == 8);
assert(abs((1+2i)^-2 - 1/(-3+4i)) < 1e-16);
assert(abs((1+1i)^0.5 - exp(0.5*log(1+1i))) < 1e-15);
assert((1+2i)^0 == 1);

% conv, deconv et filter travaillent sur les complexes.
assert(isequal(conv([1 1i], [1 -1i]), [1 0 1]));
assert(max(abs(conv([1 0.5-0.866i], [1 0.5+0.866i]) - [1 1 1.0000 - 0i])) < 1e-3);
assert(isequal(conv([1+2i 3], [2 1]), [2+4i 7+2i 3]));
assert(max(abs(deconv([1 0 1], [1 1i]) - [1 -1i])) < 1e-14);
assert(isequal(filter([1 1i], 1, [1 0 0]), [1 1i 0]));

% Le produit de complexes ne se decompose pas en parties.
assert(prod([1+1i, 1-1i]) == 2);
assert(isequal(cumprod([1+1i, 1-1i]), [1+1i, 2]));
assert(sum([1+1i, 1-1i]) == 2);
assert(isequal(cumsum([1+1i, 1-1i]), [1+1i, 2]));

% roots et eig convergent sur des racines complexes : les racines
% n-iemes de l'unite sont toutes de module 1.
for n = [2 3 5 8 12 14]
    racines = roots([1 zeros(1, n-1) -1]);
    assert(numel(racines) == n);
    assert(max(abs(abs(racines) - 1)) < 1e-10);
    % Leur produit vaut (-1)^(n+1), leur somme est nulle pour n > 1.
    assert(abs(sum(racines)) < 1e-9);
end
% Matrice de permutation cyclique : valeurs propres sur le cercle unite.
for n = [3 5 7]
    P = zeros(n);
    for k = 1:n
        P(k, mod(k, n) + 1) = 1;
    end
    assert(max(abs(abs(eig(P)) - 1)) < 1e-10);
end
% Trace et determinant se lisent sur les valeurs propres.
randn('seed', 5);
for n = [4 8 16]
    A = randn(n);
    e = eig(A);
    assert(abs(sum(e) - trace(A)) < 1e-12 * n);
    assert(abs(abs(prod(e)) - abs(det(A))) < 1e-8 * max(1, abs(det(A))));
end

% pinv, rank, cond, norm et svd acceptent les matrices complexes.
Ac = [1 1; 1i -1i; -1 -1];
assert(max(max(abs(pinv(Ac) * Ac - eye(2)))) < 1e-14);
assert(rank(Ac) == 2);
Vc = exp(1i * (0:7)' * [-1.885 -1.257 1.257 1.885]);
assert(rank(Vc) == 4);
assert(cond(Vc) < 2);
assert(max(max(abs(pinv(Vc) * Vc - eye(4)))) < 1e-12);
[Uc, Sc, Wc] = svd(Ac, 0);
assert(max(max(abs(Uc * Sc * Wc' - Ac))) < 1e-14);
assert(max(max(abs(Uc' * Uc - eye(2)))) < 1e-14);
assert(max(abs(svd(Ac) - [2; sqrt(2)])) < 1e-14);
randn('seed', 7);
Cc = randn(4) + 1i * randn(4);
assert(abs(norm(Cc) - max(svd(Cc))) < 1e-12);

%% ------------------------------------------- ensembles et leurs indices
% MATLAB rend jusqu'a trois sorties : « C = A(IA) » et « C = B(IB) ».
a = [5 1 3];  b = [3 5];
[c, ia, ib] = intersect(a, b);
assert(isequal(c, [3 5]));
assert(isequal(a(ia), c));
assert(isequal(b(ib), c));

[u, iau, ibu] = union([1 2], [2 3]);
assert(isequal(u, [1 2 3]));
sourceA = [1 2];  sourceB = [2 3];
assert(isequal(sourceA(iau), [1 2]));   % ce qui vient de A
assert(isequal(sourceB(ibu), 3));       % et ce qui vient de B

% setdiff n'a que deux sorties : ses elements ne sont dans aucune
% position de B. Comme dans MATLAB depuis R2013a, les indices sont une
% colonne, quelle que soit la forme des entrees.
[d, iad] = setdiff([1 2 3 4], [2 4]);
assert(isequal(d, [1 3]));
assert(isequal(iad, [1; 3]));

% 'rows' compare des lignes entieres, 'stable' garde l'ordre d'apparition.
[cr, iar, ibr] = union([3 1; 2 2; 3 1], [2 2; 0 5], 'rows');
assert(isequal(cr, [0 5; 2 2; 3 1]) && isequal(iar, [2; 1]) && isequal(ibr, 2));
assert(isequal(setdiff([1 0 0; 0 1 0], [1 0 0], 'rows'), [0 1 0]));
[tfr, locr] = ismember([1 2; 9 9; 3 4], [3 4; 1 2; 3 4], 'rows');
assert(isequal(tfr, [true; false; true]) && isequal(locr, [2; 0; 1]));
assert(isequal(union([5 1 3], [2 1], 'stable'), [5 1 3 2]));
assert(isequal(setdiff([5 4 3 2 1], [2 4], 'stable'), [5 3 1]));
assert(isequal(size(union([1; 2], [3 4])), [4 1]));   % ligne seulement si les deux le sont

% Sur des cellules aussi.
[cc, icc] = intersect({'a','b'}, {'b','c'});
assert(numel(cc) == 1 && strcmp(cc{1}, 'b'));
assert(icc == 2);

%% ------------------------------------------------ « axis » de MATLAB
% axis rend les bornes, les impose, egalise les echelles et masque les
% axes — les mots-cles de la documentation.
figure
plot([0 1], [0 2]);
axis([0 1 -1 1]);
assert(isequal(axis, [0 1 -1 1]));
axis auto
plot(1:10);
axis tight
bornesTight = axis;
assert(bornesTight(1) == 1 && bornesTight(2) == 10);
axis equal
axis square
axis off
axis on
close all

%% ------------------------------------------------------------- blkdiag
% Les blocs se posent sur la diagonale, le reste est nul. Ils n'ont pas a
% etre carres ni de meme taille, et un bloc vide n'ajoute rien.
assert(isequal(blkdiag([1 2; 3 4], 5), [1 2 0; 3 4 0; 0 0 5]));
assert(isequal(blkdiag(1, 2, 3), diag([1 2 3])));
assert(isequal(size(blkdiag([1 2 3], [4; 5])), [3 4]));
assert(isequal(blkdiag([], [1 2]), [1 2]));
assert(isempty(blkdiag([], [])));
assert(isequal(blkdiag(eye(2)), eye(2)));

%% -------------------------------------------------------------- setxor
% La difference symetrique : ce qui est dans l'un ou dans l'autre, jamais
% dans les deux. Les positions rendues designent la source de chaque
% valeur.
assert(isequal(setxor([1 2 3 4], [3 4 5]), [1 2 5]));
[cx, iax, ibx] = setxor([5 1 3], [3 9]);
assert(isequal(cx, [1 5 9]));
assert(isequal(sort(iax(:))', [1 2]));
assert(isequal(ibx, 2));
assert(isequal(setxor([1 2 3 4], [3 4 5], 'stable'), [1 2 5]));
sx = setxor({'a','b'}, {'b','c'});
assert(numel(sx) == 2 && strcmp(sx{1}, 'a') && strcmp(sx{2}, 'c'));
% Deux ensembles egaux ne laissent rien.
assert(isempty(setxor([1 2], [2 1])));

%% ------------------------------------------------------------- repelem
% Chaque element est repete sur place, ce qui n'est pas repmat : repmat
% recopie le tableau entier, repelem etale chaque valeur.
assert(isequal(repelem([1 2 3], 2), [1 1 2 2 3 3]));
assert(isequal(repelem([1 2 3], [1 2 3]), [1 2 2 3 3 3]));
assert(isequal(repelem([1 2; 3 4], 2, 3), ...
               [1 1 1 2 2 2; 1 1 1 2 2 2; 3 3 3 4 4 4; 3 3 3 4 4 4]));
assert(isequal(size(repelem(zeros(2, 3), [1 2], [2 0 1])), [3 3]));
assert(isequal(repelem([1; 2], 3), [1; 1; 1; 2; 2; 2]));
r = repelem({'a', 'b'}, 2);
assert(numel(r) == 4 && strcmp(r{2}, 'a'));

%% ------------------------------------------------------------ shiftdim
a4 = ones(1, 1, 3, 2);
[b4, n4] = shiftdim(a4);
assert(isequal(size(b4), [3 2]) && n4 == 2);
assert(isequal(size(shiftdim(ones(2, 3), 1)), [3 2]));
assert(isequal(size(shiftdim(ones(2, 3), -2)), [1 1 2 3]));
assert(shiftdim(5) == 5);
c3 = reshape(1:12, [2 3 2]);
d3 = shiftdim(c3, 1);
assert(isequal(size(d3), [3 2 2]));
assert(isequal(d3(:, :, 1), [1 7; 3 9; 5 11]));

%% ------------------------------------------------------------ issorted
assert(issorted([1 2 2 5]));
assert(~issorted([1 2 2 5], 'strictascend'));
assert(issorted([5 3 1], 'descend'));
assert(issorted([5 3 1], 'monotonic'));
assert(issorted({'a', 'b'}));
assert(issortedrows([1 2; 1 3; 2 0]));
assert(~issortedrows([1 2; 1 3; 2 0], -1));

%% --------------------------------------------------------------- convn
% La convolution a N dimensions. En deux dimensions elle doit rendre
% exactement ce que rend conv2, sans quoi l'une des deux est fausse.
assert(isequal(convn([1 2 3], [1 1]), [1 3 5 3]));
assert(isequal(convn(magic(3), ones(2), 'same'), conv2(magic(3), ones(2), 'same')));
v3 = convn(ones(3, 3, 3), ones(2, 2, 2), 'valid');
assert(isequal(size(v3), [2 2 2]) && all(v3(:) == 8));
assert(isequal(size(convn(ones(3, 3, 3), ones(2, 2, 2))), [4 4 4]));
f3 = convn(reshape(1:8, 2, 2, 2), ones(1, 1, 2));
assert(isequal(size(f3), [2 2 3]));
assert(isequal(f3(:, :, 2), [6 10; 8 12]));

%% ----------------------------------------------------------- pagemtimes
ap = reshape(1:8, 2, 2, 2);
cp = pagemtimes(ap, ap);
assert(isequal(cp(:, :, 1), ap(:, :, 1) * ap(:, :, 1)));
assert(isequal(cp(:, :, 2), ap(:, :, 2) * ap(:, :, 2)));
bp = pagemtimes(ap, 'transpose', ap, 'none');
assert(isequal(bp(:, :, 2), ap(:, :, 2)' * ap(:, :, 2)));
% Une seule page sert a toutes les autres.
dp = pagemtimes(ap, [1; 1]);
assert(isequal(size(dp), [2 1 2]) && isequal(dp(:, :, 2)', [12 14]));
assert(isequal(pagetranspose(ap), permute(ap, [2 1 3])));

%% ------------------------------------------------------------ swapbytes
assert(swapbytes(uint16(1)) == 256);
assert(swapbytes(uint32(1)) == 16777216);
% Deux inversions rendent la valeur de depart, quelle que soit la classe.
assert(isequal(swapbytes(swapbytes(int16([-2 300]))), int16([-2 300])));
assert(isequal(swapbytes(swapbytes(double(pi))), double(pi)));
assert(isequal(swapbytes(uint8([1 2])), uint8([1 2])));

%% ----------------------------------------------------------- accumarray
% Les exemples imprimés de la page accumarray.
assert(isequal(accumarray([1 3 4 2 4 1]', (1:6)'), [7; 4; 2; 8]));
assert(isequal(accumarray([1 1 4 2 4 3]', 1), [2; 1; 1; 2]));
indAccu = [1 1; 2 2; 3 2; 1 1; 2 2; 4 1];
assert(isequal(accumarray(indAccu, 1:6), [5 0; 0 7; 0 3; 6 0]));
assert(isequal(accumarray(indAccu, 1:6, [4 4]), [5 0 0 0; 0 7 0 0; 0 3 0 0; 6 0 0 0]));
indAccu = [1 1; 1 1; 2 2; 3 2; 2 2; 3 2];
donneesAccu = [100.1 101.2 103.4 102.8 100.9 101.5]';
assert(max(max(abs(accumarray(indAccu, donneesAccu, [], @var) - ...
                   [0.605 0; 0 3.125; 0 0.845]))) < 1e-10);
assert(max(max(abs(accumarray(indAccu, donneesAccu, [], @(x) var(x, 1)) - ...
                   [0.3025 0; 0 1.5625; 0 0.4225]))) < 1e-10);
indAccu = [1 1 1; 1 1 1; 1 1 2; 1 1 2; 2 3 1; 2 3 2];
B = accumarray(indAccu, int8(10:15), [], @(x) sum(x, 'native'));
assert(isa(B, 'int8') && isequal(B(:, :, 1), [21 0 0; 0 0 14]) && ...
       isequal(B(:, :, 2), [25 0 0; 0 0 15]));
indAccu = [1 1; 1 1; 1 1; 1 1; 2 1; 2 1; 2 1; 2 1; 2 1; 2 2];
B = accumarray(indAccu, 1:10, [], @(x) {x});
assert(isequal(B, {(1:4)', []; (5:9)', 10}));
indAccu = [1 1; 2 2; 3 3; 1 1; 2 2; 4 4];
B = accumarray(indAccu, (101:106)', [], [], NaN);
assert(isequaln(B, [205 NaN NaN NaN; NaN 207 NaN NaN; NaN NaN 103 NaN; NaN NaN NaN 106]));
indAccu = [1 1; 400 400; 80 80; 1 1; 400 400; 400 400; 80 80; 1 1];
B = accumarray(indAccu, [34 22 19 85 53 77 99 6], [], [], [], true);
assert(issparse(B) && nnz(B) == 3 && isequal(size(B), [400 400]) && ...
       isequal(full([B(1, 1), B(80, 80), B(400, 400)]), [125 118 152]));
% « If ind is a cell array of index vectors [...] they are treated as columns. »
assert(isequal(accumarray({[1; 2], [1; 3]}, 1, [2 3]), [1 0 0; 0 0 1]));
% L'ordre des données est gardé dans chaque groupe.
B = accumarray([2; 1; 2; 2], [5; 6; 1; 3], [], @(x) {x'});
assert(isequal(B, {6; [5 1 3]}));
for essaiAccu = {{[0; 1], 1}, {[1 5], 1, [2 2]}, {[1; 2], 1:3}, {1.5, 1}, ...
                 {[1; 2], 1:2, [], @(x) [x x]}}
    refusAccu = false;
    try
        accumarray(essaiAccu{1}{:});
    catch
        refusAccu = true;
    end
    assert(refusAccu, 'accumarray doit refuser ces arguments');
end

%% ----------------------------------------------------------- discretize
assert(isequal(discretize([1 2 3 4 5], [1 3 5]), [1 1 2 2 2]));
assert(all(isnan(discretize([0 6], [1 3 5]))));
[bd, ed] = discretize([1 2 3 4], 2);
assert(isequal(bd, [1 1 2 2]) && isequal(ed, [1 2.5 4]));
assert(isequal(discretize([1 3 5], [1 3 5], 'IncludedEdge', 'right'), [1 1 2]));
nd = discretize([1 2 3 4 5], [1 3 5], {'bas', 'haut'});
assert(strcmp(nd{1}, 'bas') && strcmp(nd{5}, 'haut'));

%% -------------------------------- estimations de norme et de conditionnement
% NORMEST monte vers la norme spectrale par la methode de la puissance :
% l'estimation est une borne inferieure, atteinte a la tolerance pres.
A = magic(5);
assert(abs(normest(A) - norm(A)) / norm(A) < 1e-6);
assert(normest(A) <= norm(A) * (1 + 1e-9), 'jamais au-dessus');
assert(abs(normest(eye(4)) - 1) < 1e-12);
assert(normest(zeros(3)) == 0, 'la matrice nulle a une norme nulle');

% NORMEST1 cherche le sommet du cube unite ou la norme 1 est atteinte, et
% rend le temoin de son estimation.
assert(abs(normest1(magic(5)) - norm(magic(5), 1)) < 1e-10);
[estimation, v, w] = normest1(magic(4));
assert(abs(norm(w, 1) - estimation * norm(v, 1)) < 1e-10, ...
       'le temoin verifie l''estimation');
assert(estimation <= norm(magic(4), 1) * (1 + 1e-9), 'borne inferieure');

% COND(A,P) n'est pas COND(A) : pour la matrice de Hilbert d'ordre six,
% 1,5e7 en norme 2 et 2,9e7 en norme 1. Ignorer P rendait une valeur
% fausse en silence.
H = hilb(6);
assert(abs(cond(H, 1) - norm(H, 1) * norm(inv(H), 1)) / cond(H, 1) < 1e-10);
assert(abs(cond(H, inf) - norm(H, inf) * norm(inv(H), inf)) / cond(H, inf) < 1e-10);
assert(abs(cond(H, 2) - cond(H)) < 1e-6 * cond(H));
assert(cond(H, 1) > 1.5 * cond(H, 2), 'les deux normes ne disent pas la meme chose');
assert(abs(cond(eye(3), 1) - 1) < 1e-12);

% CONDEST estime la norme 1 de l'inverse sans former l'inverse : chaque
% produit devient une resolution. C'est une borne inferieure.
assert(abs(condest(eye(3)) - 1) < 1e-12);
assert(condest(H) <= cond(H, 1) * (1 + 1e-9));
assert(condest(H) > 1e6, 'la matrice de Hilbert est infame');
assert(abs(condest([2 0; 0 1]) - 2) < 1e-12);

%% -------------------------------------------- methodes de Krylov
% Les quatre convergent a la precision machine sur un systeme bien pose.
A = [4 1 0; 1 3 1; 0 1 2];
b = [1; 2; 3];
for f = {@pcg, @bicg, @cgs, @minres}
    [x, drapeau, ~, iterations] = f{1}(A, b, 1e-12, 50);
    assert(drapeau == 0, 'la tolerance doit etre atteinte');
    assert(norm(A * x - b) / norm(b) < 1e-11);
    assert(iterations <= 3, 'au plus N iterations en arithmetique exacte');
end
% La matrice n'est jamais demandee, seulement son action sur un vecteur.
x = pcg(@(v) A * v, b, 1e-12, 50);
assert(norm(A * x - b) < 1e-11);
% BICG et CGS ne demandent pas la definie positivite.
B = [2 1; 5 7];
c = [11; 13];
assert(norm(B * bicg(B, c, 1e-12, 50) - c) < 1e-10);

% GMRES minimise le residu a chaque pas : il ne peut que decroitre. C'est
% ce qu'aucune methode a recurrence courte ne garantit sur une matrice non
% symetrique.
C = [2 1 0; 5 7 1; 0 1 3];
d = [11; 13; 5];
[x, drapeau, ~, compteur] = gmres(C, d, [], 1e-12, 20);
assert(drapeau == 0 && norm(C * x - d) / norm(d) < 1e-11);
assert(compteur(2) <= 3, 'exact en N pas');
rng(1);
G = randn(20) + 20 * eye(20);
g = randn(20, 1);
[x, drapeau, ~, ~, historique] = gmres(G, g, [], 1e-12, 30);
assert(drapeau == 0 && norm(G * x - g) / norm(g) < 1e-10);
assert(all(diff(historique) <= 1e-14), 'le residu de GMRES est monotone');
% Le redemarrage borne la memoire et converge encore ici.
assert(norm(C * gmres(C, d, 2, 1e-12, 40) - d) / norm(d) < 1e-10);

%% ------------------------------------- moindre norme, pages, tenseurs
% LSQMINNORM rend, parmi les solutions equivalentes, celle de plus petite
% norme ; l'antislash en rend une autre, a coefficients epars.
M = [1 1; 1 1];
v = [2; 2];
x = lsqminnorm(M, v);
assert(norm(M * x - v) < 1e-12, 'c''est bien une solution des moindres carres');
assert(norm(x) <= norm(M \ v) + 1e-12, 'et de norme minimale');
% Sur une matrice de rang plein, les deux coincident.
D = [1 2; 3 4];
assert(norm(lsqminnorm(D, [5; 6]) - D \ [5; 6]) < 1e-10);

% Les operations par page ne melangent pas les pages.
P = cat(3, [2 0; 0 4], [1 1; 0 1]);
Q = pageinv(P);
assert(max(max(max(abs(pagemtimes(P, Q) - cat(3, eye(2), eye(2)))))) < 1e-12);
R = cat(3, [2; 4], [3; 1]);
X = pagemldivide(P, R);
assert(max(max(max(abs(pagemtimes(P, X) - R)))) < 1e-12);

% TENSORPROD contracte les indices qu'on lui dit : contracter la deuxieme
% dimension de A avec la premiere de B redonne le produit matriciel.
assert(max(max(abs(tensorprod(D, [5 6; 7 8], 2, 1) - D * [5 6; 7 8]))) < 1e-12);
assert(abs(tensorprod([1 2 3], [4 5 6], 2, 2) - 32) < 1e-12);
assert(isequal(size(tensorprod(ones(2, 3), ones(4, 5))), [2 3 4 5]));
assert(abs(tensorprod(D, D, 'all') - sum(sum(D .* D))) < 1e-12);

% MAXK, MINK, EIGS et SVDS : le sommet, sans trier plus qu'il ne faut.
assert(isequal(maxk([3 1 4 1 5], 2), [5 4]));
[dessus, rangs] = maxk([3 1 4 1 5], 2);
assert(isequal(rangs, [5 3]));
assert(isequal(mink([3 1 4 1 5], 2), [1 1]));
assert(isequal(mink([3 1 4], 3), sort([3 1 4])), 'tout prendre, c''est trier');
assert(isequal(maxk([1 2; 3 4], 1), [3 4]), 'par colonne');

E = diag([1 2 3 10]);
assert(isequal(eigs(E, 2)', [10 3]));
assert(isequal(eigs(E, 2, 'smallestabs')', [1 2]));
[vecteurs, valeurs] = eigs(E, 1);
assert(norm(E * vecteurs - vecteurs * valeurs) < 1e-12);

F = magic(4);
valeursSing = svd(F);
assert(max(abs(svds(F, 2) - valeursSing(1:2))) < 1e-10);
[Us, Ss, Vs] = svds(F, 1);
assert(abs(norm(F - Us * Ss * Vs') - valeursSing(2)) < 1e-9, ...
       'Eckart-Young : l''erreur de rang un est la valeur singuliere suivante');

% PAGESVD decompose chaque page separement : aucune page n'influence une
% autre, et la reconstruction se verifie page par page.
P3 = cat(3, diag([3 1]), diag([2 5]));
valeurs = pagesvd(P3);
assert(isequal(valeurs(:, :, 1)', [3 1]));
assert(isequal(valeurs(:, :, 2)', [5 2]), 'les valeurs sortent decroissantes');
[Up, Sp, Vp] = pagesvd(P3);
assert(max(max(max(abs(pagemtimes(pagemtimes(Up, Sp), pagetranspose(Vp)) - P3)))) < 1e-12);

%% ------------------------- factorisations incompletes et renumerotations
% « Incomplete » designe ce qu'on abandonne : le remplissage. L et L' ne
% valent plus A, mais le motif ne s'etend pas, et c'est ce qu'on achete.
n = 30;
T = full(spdiags([-ones(n, 1), 2 * ones(n, 1), -ones(n, 1)], -1:1, n, n));
Li = ichol(T);
assert(istril(Li), 'la factorisation rend une triangulaire inferieure');
assert(nnz(Li) <= nnz(tril(T)), 'et ne remplit rien de neuf');
% Sur une tridiagonale, il n'y a rien a remplir : la factorisation
% incomplete est alors exacte, et le preconditionneur parfait.
assert(norm(T - Li * Li') < 1e-10);
bb = ones(n, 1);
[~, ~, ~, sansPrecond] = pcg(T, bb, 1e-10, 200);
[~, ~, ~, avecPrecond] = pcg(T, bb, 1e-10, 200, Li * Li');
assert(avecPrecond <= sansPrecond, 'le preconditionneur ne peut pas nuire');
assert(avecPrecond == 1, 'et ici il resout d''un coup');
% La diagonale decalee sauve une matrice que la factorisation refuse.
assert(istril(ichol(T, struct('diagcomp', 0.1))));

m = 20;
Q = full(spdiags([-ones(m, 1), 4 * ones(m, 1), -ones(m, 1)], -1:1, m, m));
[Lq, Uq] = ilu(Q);
assert(istril(Lq) && istriu(Uq));
assert(max(abs(diag(Lq) - 1)) < 1e-12, 'la diagonale de L vaut un');
assert(norm(Q - Lq * Uq) < 1e-10, 'sans remplissage a faire, c''est exact');
% Un pivot nul arrete la factorisation sans permutation : le dire vaut
% mieux que rendre des infinis.
leve = false;
try
    ilu([0 1; 1 0]);
catch
    leve = true;
end
assert(leve);

% SYMRCM range les coefficients pres de la diagonale.
C = [1 0 1 0; 0 1 0 1; 1 0 1 0; 0 1 0 1];
pr = symrcm(C);
assert(isequal(sort(pr), 1:4), 'c''est une permutation');
assert(matlibre_largeur_bande(C(pr, pr)) <= matlibre_largeur_bande(C));
% Sur une matrice deja bandee, il ne peut pas faire pire.
B5 = full(spdiags(ones(5, 3), -1:1, 5, 5));
p5 = symrcm(B5);
assert(matlibre_largeur_bande(B5(p5, p5)) <= 1);

% SYMAMD et COLAMD reduisent le remplissage, non la bande : ce sont deux
% objectifs differents. Le noeud le plus lie n'est pas elimine en premier.
D4 = [1 1 1 1; 1 1 0 0; 1 0 1 0; 1 0 0 1];
pa = symamd(D4);
assert(isequal(sort(pa), 1:4));
assert(find(pa == 1) > 1, 'le noeud de degre trois attend son tour');
E4 = [1 1 1; 1 0 0; 1 0 0; 0 1 0];
pc = colamd(E4);
assert(isequal(sort(pc), 1:3), 'une permutation des colonnes');
assert(isequal(sort(symamd(eye(4))), 1:4), 'une diagonale se permute aussi');

%% ------------------------------------- factorisation gardee
% DECOMPOSITION factorise une fois et substitue ensuite : le resultat est
% celui de l'antislash, obtenu sans refactoriser.
Asdp = [4 1; 1 3];
dA = decomposition(Asdp);
assert(strcmp(dA.Type, 'chol'), 'symetrique definie positive : Cholesky');
assert(norm(dA \ [1; 2] - Asdp \ [1; 2]) < 1e-12);
% Le choix suit la matrice, et il compte : Cholesky coute moitie moins
% que LU, et ne s'applique qu'aux definies positives.
assert(strcmp(decomposition([1 2; 3 4]).Type, 'lu'));
assert(strcmp(decomposition([1 2; 3 4; 5 6]).Type, 'qr'));
% Sur un systeme rectangulaire, la factorisation QR rend les moindres
% carres, comme l'antislash.
Arect = [1 2; 3 4; 5 6];
assert(norm(decomposition(Arect) \ [1; 2; 3] - Arect \ [1; 2; 3]) < 1e-10);
% Une meme factorisation sert plusieurs seconds membres.
for k = 1:3
    bk = [k; k + 1];
    assert(norm(dA \ bk - Asdp \ bk) < 1e-12);
end
% Le mauvais conditionnement se lit dans les pivots, non dans le
% resultat : c'est ce que l'objet retient.
assert(~isIllConditioned(dA));
assert(isIllConditioned(decomposition(hilb(12), 'lu')));
assert(~isIllConditioned(decomposition(hilb(6), 'lu')), ...
       'six chiffres perdus sur seize, ce n''est pas encore la moitie');
assert(isequal(size(dA), [2 2]));

%% ------------------------------------- integration a tres haute precision
% ODE89 par extrapolation : l'erreur de la regle du point milieu est une
% serie en puissances paires du sous-pas, et chaque niveau d'extrapolation
% en supprime un terme. L'ordre monte deux par deux.
[te, ye] = ode89(@(t, y) -y, [0 1], 1);
assert(abs(ye(end) - exp(-1)) < 1e-11, 'la decroissance exponentielle');
assert(numel(te) < 50, 'et en peu de pas : c''est l''interet de l''ordre eleve');
% L'oscillateur harmonique referme son cercle : l'energie se conserve.
[~, yo] = ode89(@(t, y) [y(2); -y(1)], [0 2*pi], [1; 0]);
assert(abs(yo(end, 1) - 1) < 1e-9 && abs(yo(end, 2)) < 1e-9);
% Un pas isole est deja exact a la precision machine.
[unPas, ~] = matlibre_gbs_pas(@(t, v) -v, 0, 1, 0.1);
assert(abs(unPas - exp(-0.1)) < 1e-14);
% Les instants demandes sont rendus exactement.
[tf, yf] = ode89(@(t, y) -y, [0 0.5 1], 1);
assert(numel(tf) == 3 && abs(tf(2) - 0.5) < 1e-15);
assert(abs(yf(2) - exp(-0.5)) < 1e-8);

% Une réduction le long d'une dimension garde les autres, même vides :
% sum([]) vaut 0, mais sum(zeros(0, 5), 2) est 0 x 1 et prod(zeros(0, 3))
% vaut ones(1, 3), l'élément neutre à chaque place.
assert(isequal(size(sum(zeros(0, 5), 2)), [0 1]) && isequal(size(all(zeros(0, 5), 2)), [0 1]));
assert(isequal(size(any(zeros(0, 5), 2)), [0 1]) && isequal(size(prod(zeros(0, 5), 2)), [0 1]));
assert(isequal(prod(zeros(0, 3)), [1 1 1]) && isequal(all(zeros(0, 3)), true(1, 3)));
assert(isequal(any(zeros(0, 3)), false(1, 3)) && isequal(sum(zeros(0, 3)), [0 0 0]));
assert(isequal(size(sum(zeros(3, 0))), [1 0]) && isequal(size(all(zeros(3, 0), 2)), [3 1]));
assert(all(all(zeros(3, 0), 2)) && sum([]) == 0 && all([]) && ~any([]) && prod([]) == 1);
assert(sum(zeros(1, 0)) == 0 && isequal(size(diff(zeros(0, 3), 1, 2)), [0 2]));
assert(isempty(find(all(zeros(0, 5) == repmat([1 2 3 4 5], 0, 1), 2), 1)), ...
       'une recherche dans une table vide ne trouve rien');

% SVD d'une matrice de rang incomplet : les vecteurs singuliers des
% valeurs nulles forment, comme dans MATLAB, une base orthonormale du
% complément — ils étaient nuls, et U n'était plus orthogonale.
E = blkdiag(zeros(3), eye(3));
[U, S, V] = svd(E);
assert(norm(U' * U - eye(6)) < 1e-14 && norm(V' * V - eye(6)) < 1e-14 && ...
       norm(U * S * V' - E) < 1e-14, 'svd d''une matrice de rang 3 sur 6');
A = [1 2; 2 4; 3 6];
[U, S, V] = svd(A);
assert(norm(U' * U - eye(3)) < 1e-14 && norm(U * S * V' - A) < 1e-13, 'svd de rang 1, 3 x 2');
[U, S, V] = svd(A');
assert(norm(V' * V - eye(3)) < 1e-14 && norm(U * S * V' - A') < 1e-13, 'svd de rang 1, 2 x 3');
[U, ~, V] = svd(zeros(3));
assert(norm(U' * U - eye(3)) < 1e-15 && norm(V' * V - eye(3)) < 1e-15, 'svd de la matrice nulle');
% Une matrice vide non carrée : U et V restent unitaires (avec LAPACK, dgesdd
% sortait sans les remplir et les rendait nulles).
for E = {zeros(0, 3), zeros(3, 0), complex(zeros(0, 3)), complex(zeros(3, 0))}
    [U, S, V] = svd(E{1});
    [m, n] = size(E{1});
    assert(isequal(size(U), [m m]) && isequal(size(S), [m n]) && isequal(size(V), [n n]) && ...
           norm(U' * U - eye(m)) < 1e-15 && norm(V' * V - eye(n)) < 1e-15, ...
           sprintf('svd d''une matrice vide %d x %d', m, n));
end
[U, S, V] = svd(A, 'econ');
assert(norm(U' * U - eye(2)) < 1e-14 && norm(U * S * V' - A) < 1e-13, 'svd economique de rang 1');
N0 = null([1 1; 1 1]);
assert(abs(norm(N0) - 1) < 1e-14 && norm([1 1; 1 1] * N0) < 1e-14, 'null d''une matrice singuliere');

%% ------------------------------------------------- qr pivotee et complexe
% [Q,R,E] = qr(A,0) pivote les colonnes comme LAPACK : A(:,E) = Q*R, et la
% diagonale de R décroît en module — c'est ce qui révèle le rang.
Arang = magic(4);
Arang(:, 4) = Arang(:, 1) + Arang(:, 2);
[Qp, Rp, Ep] = qr(Arang, 0);
assert(isequal(Ep, [4 2 3 1]) && norm(Qp * Rp - Arang(:, Ep)) < 1e-12);
assert(all(diff(abs(diag(Rp))) <= 0) && abs(Rp(4, 4)) < 1e-12);
[Qm, Rm, Pm] = qr(Arang);
assert(norm(Arang * Pm - Qm * Rm) < 1e-12 && isequal(size(Pm), [4 4]));
[~, ~, Ev] = qr(Arang, 'econ', 'vector');
assert(isequal(Ev, [4 2 3 1]));
% Une matrice complexe garde sa partie imaginaire ; la diagonale de R est
% réelle, comme celle de LAPACK.
Bc = [1+2i 3; 4 5i; 2 1-1i];
[Qc, Rc] = qr(Bc);
assert(norm(Qc * Rc - Bc) < 1e-12 && norm(Qc' * Qc - eye(3)) < 1e-12);
assert(max(abs(imag(diag(Rc)))) < 1e-15);
% Une colonne déjà nulle sous la diagonale n'est pas réfléchie.
[Q2, R2] = qr([2; 0]);
assert(isequal(Q2, eye(2)) && isequal(R2, [2; 0]));
% La forme économique ne forme pas de Q carré : 3000 lignes restent légères.
[Qe, Re] = qr(randn(3000, 4), 0);
assert(isequal(size(Qe), [3000 4]) && isequal(size(Re), [4 4]));

%% ------------------------------------------- algebre lineaire complexe
% Ces fonctions jetaient la partie imaginaire sans le dire : eig de
% [2, 1+i; 1-i, 2] rendait 3 et 1, les valeurs propres de sa partie
% reelle. Valeurs attendues recoupees avec numpy.linalg.
H = [2, 1+1i; 1-1i, 2];                       % hermitienne : 2 +/- sqrt(2)
assert(ishermitian(H) && ~issymmetric(H));
assert(max(abs(eig(H) - [2 - sqrt(2); 2 + sqrt(2)])) < 1e-14);
[V, D] = eig(H);
assert(isreal(D) && norm(H * V - V * D) < 1e-14 && norm(V' * V - eye(2)) < 1e-14);
C = [1 2i; 3 4];                              % complexe quelconque
valeursC = sort(eig(C));
assert(max(abs(valeursC - [0.419374756354698 - 1.441874267921469i; ...
                           4.580625243645302 + 1.441874267921470i])) < 1e-12);
[V, D] = eig(C);
assert(norm(C * V - V * D) < 1e-12);
assert(isequal(eig([1i 0; 0 2i]), [1i; 2i]));  % diagonale imaginaire : pas hermitienne
assert(max(abs(eig([1 2; 2 1] * 1e-20) - [-1; 3] * 1e-20)) < 1e-33);  % petite echelle
[L, U, P] = lu(C);
assert(norm(L * U - P * C) < 1e-14 && ~isreal(U));
A = [2, 1+1i; 1-1i, 3];                       % hermitienne definie positive
R = chol(A);
assert(norm(R' * R - A) < 1e-14 && all(imag(diag(R)) == 0) && all(real(diag(R)) > 0));
assert(norm(chol(A, 'lower') * chol(A, 'lower')' - A) < 1e-14);
S = [1 1i; 1i -1];                            % rang un
assert(isequal(rref(S), [1 1i; 0 0]));
N = null(S);
assert(isequal(size(N), [2 1]) && norm(S * N) < 1e-14);
assert(isequal(size(orth(S)), [2 1]));
M = [1 2i; 3 4; 1i 1];
[U, Sg, W] = svd(M);                          % complete : U carree unitaire
assert(isequal(size(U), [3 3]) && norm(U' * U - eye(3)) < 1e-14);
assert(norm(U * Sg * W' - M) < 1e-14);
assert(isequal(kron([1 1i], [1 2]), [1 2 1i 2i]));
assert(isequal(cross([1; 2; 3], [1i; 0; 1]), [2; -1 + 3i; -2i]));
assert(isequal(cross([1 2 3; 4 5 6]', [0 0 1; 0 1 0]'), [2 -6; -1 0; 0 4]));
racinesC = sort(roots([1, -5-2i, 4-6i]));
assert(max(abs(racinesC - [0.017985202225593 - 1.215941663575811i; ...
                           4.982014797774408 + 3.215941663575812i])) < 1e-12);
pc = polyfit([0 1 2], [1i 2 3+1i], 1);
assert(max(abs(pc - [1.5, 1/6 + 2i/3])) < 1e-14);
[Vg, Dg] = eig(H, [2 0; 0 1]);                 % generalise, B hermitienne definie positive
assert(norm(H * Vg - [2 0; 0 1] * Vg * Dg) < 1e-13);

%% ------------------------------------------- schur, hess et sylvester
% Ils manquaient (ecarts-clone.md, E9). La forme de Schur n'est pas unique :
% on verifie ce qui la definit — U unitaire, A = U*T*U', T triangulaire
% (ou quasi triangulaire, blocs 2x2 aux diagonales egales pour une paire
% conjuguee), et les valeurs propres de A sur sa diagonale.
rng(11);
essais = {magic(5), [1 2 3; -4 5 6; 7 -8 9], randn(40), hilb(8), ...
          circshift(eye(6), 1), compan([1 0 0 0 1]), zeros(3), 7};
for k = 1:numel(essais)
    A = essais{k};
    n = size(A, 1);
    [U, T] = schur(A);
    assert(isreal(U) && isreal(T), 'schur reel, cas %d', k);
    assert(norm(U' * U - eye(n)) < 1e-12, 'U orthogonale, cas %d', k);
    assert(norm(U * T * U' - A) <= 1e-12 * max(1, norm(A)), 'A = U*T*U'', cas %d', k);
    assert(norm(tril(T, -2)) == 0, 'quasi triangulaire, cas %d', k);
    for j = 1:n - 1
        if T(j + 1, j) ~= 0
            assert(abs(T(j, j) - T(j + 1, j + 1)) < 1e-12 * max(1, norm(A)) && ...
                   T(j, j + 1) * T(j + 1, j) < 0, 'bloc 2x2 standard, cas %d', k);
            assert(j == 1 || T(j, j - 1) == 0, 'blocs disjoints, cas %d', k);
        end
    end
    [Uc, Tc] = schur(A, 'complex');
    assert(norm(Uc' * Uc - eye(n)) < 1e-12 && norm(tril(Tc, -1)) == 0, ...
           'forme complexe triangulaire, cas %d', k);
    assert(norm(Uc * Tc * Uc' - A) <= 1e-12 * max(1, norm(A)), 'A = U*T*U'' complexe, cas %d', k);
    % chaque valeur de la diagonale a sa valeur propre, et reciproquement
    % (trier des complexes de modules presque egaux les melangerait)
    ecarts = abs(diag(Tc) - eig(A).');
    assert(max(min(ecarts, [], 2)) <= 1e-8 * max(1, norm(A)) && ...
           max(min(ecarts, [], 1)) <= 1e-8 * max(1, norm(A)), 'valeurs propres, cas %d', k);
    [P, H] = hess(A);
    assert(norm(P' * P - eye(n)) < 1e-12 && norm(tril(H, -2)) == 0 && ...
           norm(P * H * P' - A) <= 1e-12 * max(1, norm(A)), 'hess, cas %d', k);
end
Z = randn(25) + 1i * randn(25);
[U, T] = schur(Z);
assert(~isreal(T) && norm(tril(T, -1)) == 0 && norm(U * T * U' - Z) < 1e-12 * norm(Z), ...
       'une matrice complexe prend la forme complexe');
assert(isequal(schur([]), []) && isequal(hess([]), []), 'le vide');
try
    schur([1 2 3]);
    assert(false, 'schur d''une matrice rectangulaire');
catch e
    assert(strcmp(e.identifier, 'MATLAB:square'), e.identifier);
end
% sylvester, face a scipy.linalg.solve_sylvester sur les memes donnees.
A = [4 1 0; 2 5 1; 0 1 6];
B = [3 -1; 1 2];
C = [1 2; 3 4; 5 6];
X = sylvester(A, B, C);
attendu = [0.067954613615915205 0.27446765970208942
           0.24985004498650382 0.42114865540337865
           0.44414175747275814 0.7528741377586724];
assert(isreal(X) && max(abs(X(:) - attendu(:))) < 1e-14, 'sylvester face a SciPy');
A = randn(6) + 1i * randn(6);
B = randn(4);
C = randn(6, 4);
X = sylvester(A, B, C);
assert(norm(A * X + X * B - C) < 1e-10, 'sylvester complexe');
try
    sylvester(eye(2), eye(3), ones(3, 2));
    assert(false, 'C de mauvaise taille');
catch e
    assert(strcmp(e.identifier, 'MATLAB:sylvester:inputCSize'), e.identifier);
end
fprintf('schur, hess et sylvester : ok\n');

disp('matrices : toutes les verifications passent');
