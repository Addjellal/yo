% test_fonctions_courantes.m — fonctions de MATLAB ajoutées par familles.
% Les valeurs attendues viennent des exemples des pages de MathWorks, ou de
% numpy, scipy et mpmath quand un commentaire le dit.
disp('--- fonctions courantes ---');
pres = @(a, b, t) isequal(size(a), size(b)) && all(abs(a(:) - b(:)) <= t);

%% zeros, ones, eye, rand d'apres un modele : 'like'
assert(isequal(size(zeros(2, 3, 'like', 0.3)), [2 3]) && isa(ones(2, 'like', single(1)), 'single'));
assert(isa(zeros('like', int8([1 2])), 'int8') && isscalar(zeros('like', int8([1 2]))));
assert(~isreal(zeros(1, 2, 'like', 1i)) && isequal(eye(2, 'like', uint8(3)), uint8(eye(2))));
Z = zeros(2, 3, 'like', sparse(1));
assert(issparse(Z) && isequal(size(Z), [2 3]) && issparse(eye(2, 'like', sparse(1))));
assert(isa(rand(1, 2, 'like', single(3)), 'single'));
refus(@() zeros(2, 'like', {1}), 'MATLAB:like:UnsupportedClass');

%% Bessel, Hankel, Airy : mpmath, à 30 chiffres
relatif = @(a, b) all(abs(a - b) <= 1e-13 * abs(b));
assert(relatif(besselj([0 1 2.5 30], [50 29 1000 12]), [0.055812327669251815 ...
                        0.0069342045592652512 -0.020905772723406794 2.5522590430344171e-10]));
assert(relatif(bessely([0 7 0.5], [50 2 -3]), [-0.098064995470077079 -271.54802536799367 ...
                        0.0-0.45604882079463318i]));
assert(relatif(besseli([0 2.5 1], [20 3 3+4i]), [43558282.559553533 1.5153394466819651 ...
                        -3.0683095812730114-1.5310157285037969i]));
assert(relatif(besselk([0 2.5 1 0], [0.1 3 3+4i -2]), [2.4270690247020166 0.084060631974117383 ...
                        -0.0056734204013233075+0.028666936579007819i ...
                        0.11389387274953344-7.1615284390502567i]));
assert(relatif([besselh(1, 2-1i) besselh(1, 2, 2-1i)], [1.3900302343202819+0.06361725634730355i ...
                        0.19121655078657474+0.096248131988248558i]));
assert(relatif([airy(-5) airy(1, 2) airy(2, -5) airy(3, 1+1i)], [0.35076100902411432 ...
                        -0.053090384433653632 -0.13836913490160058 ...
                        0.075662844174965993+0.78370099878545528i]));
assert(besseli(0, 0) == 1 && besselk(0, 0) == Inf && bessely(1, 0) == -Inf && besselj(2, 0) == 0);
assert(isreal(besselj(2, -3)) && ~isreal(besselj(0.5, -3)) && ~isreal(besselk(0, -1)));
assert(besseli(0, 1000) == Inf && relatif(besseli(0, 1000, 1), 0.012617240455891257));
assert(isequal(size(besselj((0:2)', 1:4)), [3 4]));
refus(@() besselj(0, 1, 2), 'MATLAB:besselj:InvalidScale');

%% expint, erfcx, gammaincinv, betaincinv
assert(relatif(expint([1 1+2i -1 30]), [0.21938393439552027 ...
                        -0.12678428559155967-0.035081582928187016i ...
                        -1.8951178163559368-3.1415926535897932i 3.0215520106888125e-15]));
assert(relatif(erfcx([-3 0.5 1.5 3.25 35]), [16205.988853999587 0.61569034419292587 ...
                        0.3215854164543175 0.16633534842682188 0.016113130956815979]));
assert(relatif(gammaincinv([0.5 0.99], [2 10]), [1.6783469900166607 18.783117393312524]));
assert(relatif(gammaincinv(1e-20, 2, 'upper'), 49.983197987090745));
assert(relatif(betaincinv([0.2 0.5], [1 2.5], [2 0.5]), [0.10557280900008413 0.9044741819621789]));
assert(expint(0) == Inf && expint(Inf) == 0);
assert(isequal(erfcx([-Inf 0 Inf]), [Inf 1 0]));
assert(isequal(gammaincinv([0 1], 2), [0 Inf]) && isequal(betaincinv([0 1], 2, 3), [0 1]));
assert(isnan(gammaincinv(1.1, 2)));

%% legendre
P = legendre(2, 0:0.1:0.2);
assert(pres(P, [-0.5 -0.485 -0.44; 0 -0.2985 -0.5879; 3 2.97 2.88], 1e-4));
x = 0:0.2:1;
assert(pres(legendre(1, x, 'sch'), [x; sqrt(1 - x .^ 2)], 1e-15));
assert(pres(legendre(1, x, 'norm'), [sqrt(1.5) * x; sqrt(0.75) * sqrt(1 - x .^ 2)], 1e-15));
assert(isequal(size(legendre(3, rand(2, 4))), [4 2 4]) && isequal(legendre(0, [0.1 0.2]), [1 1]));
% mpmath : degre 5 en 0.3, puis degre 60 normalise.
P = legendre(5, 0.3);
assert(relatif(P', [0.34538625 0.1607983766388439 -10.462725 8.6591446160619699 ...
                    234.76635 -746.50941479523719]));
P = legendre(60, 0.3, 'norm');
assert(relatif(P([1 8 61])', [0.74756288775296439 -0.42350784717512871 0.12383453888696287]));
refus(@() legendre(2, 1.5), 'MATLAB:legendre:XOutOfRange');

%% fftn, ifftn
X = reshape(mod((1:24) * 7, 11), 2, 3, 4);
Y = fftn(X);
assert(abs(Y(1) - sum(X(:))) < 1e-12 && pres(Y(:, :, 1), fft2(sum(X, 3)), 1e-12));
assert(pres(ifftn(Y), X, 1e-14) && isreal(ifftn(Y, 'symmetric')));
assert(isequal(size(fftn(X, [4 4 8])), [4 4 8]) && pres(fftn([1 2; 3 4]), [10 -2; -4 0], 1e-15));
assert(isa(fftn(single(X)), 'single'));

%% hankel, rosser, cplxpair
assert(isequal(hankel(1:4), [1 2 3 4; 2 3 4 0; 3 4 0 0; 4 0 0 0]));
assert(isequal(hankel([2 4 6], 6:-1:1), [2 4 6 5 4 3; 4 6 5 4 3 2; 6 5 4 3 2 1]));
ancien = warning('off', 'MATLAB:hankel:AntiDiagonalConflict');
assert(isequal(hankel([1 2 3], [4 5 7 9]), [1 2 3 5; 2 3 5 7; 3 5 7 9]));
warning(ancien);
assert(issymmetric(rosser) && pres(eig(rosser), ...
       [-10 * sqrt(10405); 0; 510 - 100 * sqrt(26); 1000; 1000; 510 + 100 * sqrt(26); ...
        1020; 10 * sqrt(10405)], 1e-9));
assert(isequal(cplxpair([3 1+2i -1i 1-2i 1i]), [-1i 1i 1-2i 1+2i 3]));
assert(isequal(size(cplxpair([1+1i 2; 1-1i 1])), [2 2]));
refus(@() cplxpair([1+1i 2]), 'MATLAB:cplxpair:ComplexNumbersPaired');

disp('fonctions courantes : toutes les verifications passent');

function refus(action, identifiant)
% L'action doit échouer, avec cet identifiant.
    try
        action();
    catch e
        assert(strcmp(e.identifier, identifiant), ...
               sprintf('%s attendu, %s obtenu : %s', identifiant, e.identifier, e.message));
        return
    end
    error('test:pasDErreur', 'Aucune erreur, %s attendu.', identifiant);
end
