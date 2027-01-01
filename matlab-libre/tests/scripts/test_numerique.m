% test_numerique.m — algèbre linéaire, polynômes, intégration.
disp('--- numerique ---');

A = [4 1; 1 3];
assert(abs(det(A) - 11) < 1e-12);
assert(max(max(abs(A * inv(A) - eye(2)))) < 1e-12);
assert(abs(trace(A) - 7) < 1e-12);
assert(rank(A) == 2);
assert(abs(cond(A) - max(eig(A))/min(eig(A))) < 1e-8);

b = A \ [1; 2];
assert(max(abs(A * b - [1; 2])) < 1e-12);

% Décompositions.
[L, U, P] = lu(A);
assert(max(max(abs(P * A - L * U))) < 1e-12);
[Q, R] = qr(A);
assert(max(max(abs(Q * R - A))) < 1e-10);
assert(max(max(abs(Q' * Q - eye(2)))) < 1e-10);
C = chol(A);
assert(max(max(abs(C' * C - A))) < 1e-10);
[U2, S, V] = svd(A);
assert(max(max(abs(U2 * S * V' - A))) < 1e-9);

% Valeurs propres.
valeurs = sort(eig(A));
assert(abs(valeurs(1) + valeurs(2) - 7) < 1e-10);
assert(abs(valeurs(1) * valeurs(2) - 11) < 1e-10);
[Vp, D] = eig(A);
assert(max(max(abs(A * Vp - Vp * D))) < 1e-9);

% Exponentielle de matrice.
E = expm([0 1; 0 0]);
assert(max(max(abs(E - [1 1; 0 1]))) < 1e-12);
% Une matrice complexe : la mise à l'échelle compte aussi la partie
% imaginaire. expm(1i*t*S) = cos(t)*I + 1i*sin(t)*S quand S^2 = I, et une
% valeur de mpmath, à 40 chiffres.
E = expm(10i * [0 1; 1 0]);
assert(norm(E - [cos(10) 1i*sin(10); 1i*sin(10) cos(10)]) < 1e-13);
E = expm([1+2i 3; -1i 2-5i]);
R = [-1.2109937953090673+2.0385075805183054i, -2.9694939307802567+2.7989347456291399i; ...
     0.93297824854304662+0.98983131026008557i, 4.3300226342321735+9.9003050008819511i];
assert(norm(E - R) < 1e-13);

% s^A : « Base A is a scalar and exponent B is a square matrix » (page
% « mpower »). L'exemple de la page, puis des valeurs de mpmath (40 chiffres),
% que scipy.linalg.expm(log(2)*A) rend aussi.
pres = @(X, R) norm(X - R, 'fro') <= 1e-12 * norm(R, 'fro');
C = 2 ^ [0 1; 1 0];
assert(pres(C, [1.25 0.75; 0.75 1.25]) && isreal(C), 'l''exemple de la page');
assert(pres(mpower(2, [0 1; 1 0]), C));
S = [2 -1 0; -1 3 1; 0 1 1];
assert(pres(2 ^ S, [5.3269561050112887 -4.6184296360685464 -1.0877301094002803; ...
                    -4.6184296360685464 11.033115850480115 3.5306995266682661; ...
                    -1.0877301094002803 3.5306995266682661 2.8839866877433029]), 'symetrique');
N = [1 2 0; 0 3 1; 1 0 -2];
C = 2 ^ N;
assert(isreal(C) && pres(C, ...
    [2.2168041791786282 6.1002911829401851 0.97642048001015315; ...
     0.48821024000507658 8.3170953621188133 1.5855148714548628; ...
     0.60909439144470968 0.97642048001015315 0.38952100484449912]), 'non symetrique');
[V, D] = eig(N);
assert(pres(C, V * diag(2 .^ diag(D)) / V) && pres(C, expm(log(2) * N)));
% Des valeurs propres complexes : exp(log(2)*[0 -1; 1 0]) est une rotation.
C = 2 ^ [0 -1; 1 0];
assert(isreal(C) && pres(C, [cos(log(2)) -sin(log(2)); sin(log(2)) cos(log(2))]));
% Défectives : pas de base de vecteurs propres, V*2^D/V ne vaut rien.
assert(pres(2 ^ [3 1; 0 3], 8 * [1 log(2); 0 1]), 'un bloc de Jordan');
Def = [1 1 1; -1 3 1; 0 0 2];
C = 2 ^ Def;
assert(isreal(C) && pres(C, [1.2274112777602188 2.7725887222397812 2.7725887222397812; ...
                             -2.7725887222397812 6.7725887222397812 2.7725887222397812; 0 0 4]));
% Une base négative ou complexe, et les bases 0 et 1.
R = [-1.409428248722003+0.97494835336427026i, -5.5955061928131855-5.0832585279987432i, ...
     -0.91323588309548082-1.1700191999179993i; ...
     -0.45661794154774041-0.58500959995899965i, -7.0049344415351885-4.108310174634473i, ...
     -1.4278992717633715-0.78660046412237268i; ...
     -0.51466338866789069+0.38341873579562662i, -0.91323588309548082-1.1700191999179993i, ...
     0.13456191728166907-0.17530785402260959i];
assert(pres((-2) ^ N, R), 'base negative');
assert(pres((1+2i) ^ Def, expm(log(1+2i) * Def)), 'base complexe');
assert(pres(2 ^ [1 1i; -1i 1], [2.5 1.5i; -1.5i 2.5]), 'hermitienne');
assert(isequal(1 ^ N, eye(3)) && isequal(0 ^ [2 0; 0 0], [0 0; 0 1]));
assert(isequal(size(2 ^ zeros(0, 0)), [0 0]) && all(all(isnan(2 ^ [NaN 1; 1 2]))));
assert(isa(single(2) ^ [1 2; 3 4], 'single') && isa(single(-2) ^ [1 2; 3 4], 'single'));
% Ni une matrice non carrée, ni deux matrices.
mauvais = {@() 2 ^ [1 2 3], @() [1 2 3] ^ 2, @() [1 2; 3 4] ^ [1 2; 3 4]};
for k = 1:numel(mauvais)
    message = '';
    try
        mauvais{k}();
    catch e
        message = e.message;
    end
    assert(startsWith(message, 'Incorrect dimensions for raising a matrix to a power.'));
end

% A^p : un exposant complexe garde sa partie imaginaire, et une matrice
% défective passe par la forme de Schur, comme le dit la page.
assert(pres(Def ^ 0.5, [1.0606601717798213 0.35355339059327376 0.35355339059327376; ...
                        -0.35355339059327376 1.7677669529663688 0.35355339059327376; ...
                        0 0 1.414213562373095]) && isreal(Def ^ 0.5));
assert(pres([4 1; 0 4] ^ 0.5, [2 0.25; 0 2]) && pres([-1 1; 0 -1] ^ 0.5, [1i -0.5i; 0 1i]));
assert(pres([1 1; 0 1] ^ -2.5, [1 -2.5; 0 1]) && isequal([1 1; 0 1] ^ 1e7, [1 1e7; 0 1]));
assert(pres(Def ^ (0.5+1i), ...
    [1.2677149166574142+0.13378673358851929i, -0.17984682964350527+0.7698409692054457i, ...
     -0.17984682964350527+0.7698409692054457i; ...
     0.17984682964350527-0.7698409692054457i, 0.90802125737040364+1.6734686719994107i, ...
     -0.17984682964350527+0.7698409692054457i; 0, 0, 1.0878680870139089+0.90362770279396499i]));
assert(pres([2 1; 1 2] ^ 1i, [1+3^1i, 3^1i-1; 3^1i-1, 1+3^1i] / 2), 'symetrique, exposant 1i');
assert(all(all(isnan([0 1; 0 0] ^ 0.5))), 'singuliere et defective');

% sqrtm et logm. Une matrice singulière n'a pas d'inverse, dont l'itération a
% besoin : sqrtm(zeros(2)) rendait eye(2). Et une matrice défective à valeur
% propre négative perdait dans logm ce qui n'est pas sur la diagonale. Les
% valeurs sont de scipy et de mpmath.
assert(isequal(sqrtm(zeros(2)), zeros(2)) && isequal(sqrtm([1 0; 0 0]), [1 0; 0 0]));
assert(pres(sqrtm([1 1; 0 0]), [1 1; 0 0]));
covariance = [4 2; 2 1];
assert(isreal(sqrtm(covariance)) && norm(sqrtm(covariance) - covariance / sqrt(5)) < 1e-7);
% Ses valeurs propres nulles sortent à +-1e-16 : le signe moins, qui n'est que
% de l'arrondi, la rendait complexe. D'une matrice diagonale, c'est une donnée.
covariance = [1 2 3 4; 2 1 0 1]' * [1 2 3 4; 2 1 0 1];
R = sqrtm(covariance);
assert(isreal(R) && isreal(covariance^0.5) && norm(R*R - covariance) < 1e-12 * norm(covariance));
assert(pres(sqrtm(diag([4 -1e-20])), diag([2 1e-10i])));
assert(all(all(isnan(sqrtm([0 1; 0 0])))), 'cette matrice n''a pas de racine');
assert(pres(sqrtm([4 1; 0 4]), [2 0.25; 0 2]) && pres(sqrtm([-1 1; 0 -1]), [1i -0.5i; 0 1i]));
assert(pres(logm([-1 1; 0 -1]), [1i*pi -1; 0 1i*pi]), 'logm, defective et negative');
L = [log(2)-0.5 0.5 0.5; -0.5 log(2)+0.5 0.5; 0 0 log(2)];
assert(pres(logm(-Def), L + 1i*pi*eye(3)) && pres(logm(Def), L));
A = [-2 1 0; 0 -2 5; 0 0 3];
assert(pres(expm(logm(A)), A));
assert(pres(logm([-1 0; 0 2]), diag([1i*pi log(2)])));

% Une valeur propre négative multiple sort de part et d'autre de la coupure de
% la racine et du logarithme, l'axe réel négatif : -3, double, en -3 +- 3e-8i.
% Ses deux moitiés prenaient des racines opposées ; le résultat était presque
% nul, faux à 1e-8 près, ou de l'ordre de 1e10. Les valeurs attendues sont
% celles d'un bloc de Jordan, f(l)*I + f'(l)*N + f''(l)/2*N^2, N = A - l*I.
A = [-5 4; -1 -1];
N = A + 3*eye(2);
R = 1i*sqrt(3) * (eye(2) - N/6);
assert(pres(A^0.5, R) && pres(sqrtm(A), R) && pres(logm(A), (log(3)+1i*pi)*eye(2) - N/3));
A = [0 -1 0; 1 -1 -1; 1 0 -2];
N = A + eye(3);
R = 1i * (eye(3) - N/2 - N^2/8);
L = 1i*pi*eye(3) - N - N^2/2;
assert(pres(A^0.5, R) && pres(sqrtm(A), R) && pres(logm(A), L));
assert(pres(A^-2.5, -1i * (eye(3) + 5/2*N + 35/8*N^2)) && pres(A^(1+2i), A*expm(2i*L)));
R = blkdiag(1i*sqrt(3) * (eye(2) - [-2 4; -1 2]/6), 0);
assert(pres(sqrtm(blkdiag([-5 4; -1 -1], 0)), R), 'singuliere aussi');
% Un bloc d'ordre 4, dans une matrice d'entiers, réelle puis complexe.
bloc = @(f) f(1)*eye(4) + f(2)*diag([1 1 1], 1) + f(3)*diag([1 1], 2) + f(4)*diag(1, 3);
p = 1/3;
c = (-2)^p * [1, -p/2, p*(p-1)/8, -p*(p-1)*(p-2)/48];
l = [log(-2), -1/2, -1/8, -1/24];
M = {[1 2 0 1; 0 1 1 0; 1 2 1 1; 0 0 1 1], [1 2i 0 1; 0 1 1i 0; 1i -2 1 1i; 0 0 1 1]};
for k = 1:2
    A = M{k} * bloc([-2 1 0 0]) * inv(M{k});
    A = complex(round(real(A)), round(imag(A)));
    if k == 1, A = real(A); end
    assert(pres(A^p, M{k}*bloc(c)*inv(M{k})) && pres(logm(A), M{k}*bloc(l)*inv(M{k})));
end
% Une triple parmi d'autres, dont la racine coupée en deux sortait à 1e10 : une
% estimation trop rapide de l'effet de l'arrondi la croyait bonne.
A = [-1 4 2 -1 0 -8; 0 -1 0 0 1 0; 0 -4 -3 1 0 8; 0 9 0 -3 5 -18; 0 -2 0 0 -4 4; 0 0 0 0 0 -1];
R = sqrtm(A);
assert(norm(R) < 10 && norm(R*R - A) < 1e-9 && norm(A^0.5 - R) < 1e-9);
assert(norm(expm(logm(A)) - A) < 1e-9);
% Une partie imaginaire négative est une donnée, aussi petite soit-elle : le
% scalaire et la matrice sont du même côté.
z = -1-1e-8i;
r = z^0.5;
assert(imag(r) < 0 && pres([z 1; 0 z]^0.5, [r 1/(2*r); 0 r]));
assert(pres(sqrtm([z 1; 0 z]), [r 1/(2*r); 0 r]) && pres(logm([z 1; 0 z]), [log(z) 1/z; 0 log(z)]));
M = [1 0; 2 1];
assert(pres([z-2 1; -4 z+2]^0.5, M * [r 1/(2*r); 0 r] / M), 'pas encore triangulaire');
% Une paire conjuguée proche de l'axe reste une paire : sa racine est réelle,
% même à côté d'un bloc défectif.
r = sqrt(complex(-5, 2^-20));
paire = [-5 2^-20; -2^-20 -5];
attendue = [real(r) imag(r); -imag(r) real(r)];
proche = @(X, R) norm(X - R) < 1e-6 * norm(R);
assert(isreal(sqrtm(paire)) && proche(sqrtm(paire), attendue) && proche(paire^0.5, attendue));
T = [0 -1 0; 1 -1 -1; 1 0 -2];
M = [1 0 2 0 1; 0 1 0 0 1; 0 0 1 1 0; 1 0 2 1 1; 0 1 0 0 2];
R = M * blkdiag(attendue, sqrtm(T)) / M;
assert(proche(sqrtm(M * blkdiag(paire, T) / M), R) && isreal(logm([-1 5; -5 -1])));
% La même, défective : son logarithme gardait une partie imaginaire de 1e-5.
M = [1 0 2 0; 0 1 0 1; 0 1 1 0; 1 0 2 1];
paire = [-1 2^-12; -2^-12 -1];
A = M * [paire eye(2); zeros(2) paire] / M;
assert(isreal(logm(A)) && norm(expm(logm(A)) - A) < 1e-9);
% Un exposant à grande partie imaginaire, sur une matrice défective.
p = 0.5+300i;
assert(norm([4 1; 0 4]^p - 4^p * [1 p/4; 0 1]) < 1e-10 * norm(4^p * [1 p/4; 0 1]));
% La page « mpower » admet les entiers ; leur classe arrondissait log(2)*B.
C = 2 ^ int32([3 1; 0 3]);
assert(pres(C, [8 8*log(2); 0 8]) && isa(C, 'double') && pres(2^int8([3 1; 1 3]), [10 6; 6 10]));
assert(pres(expm(int32([3 1; 0 3])), exp(3) * [1 1; 0 1]));

% D'une matrice single, le calcul se fait en double et s'arrondit une fois, à
% la fin : arrondir chaque produit ôtait tout chiffre juste à l'inverse d'un cube.
A = single([1 1; 1 1.01]);
R = double(A)^-3;
assert(isa(A^-3, 'single') && norm(double(A^-3) - R) < 1e-6 * norm(R));
A = single(10i * [0 1; 1 0]);
assert(norm(double(expm(A)) - expm(double(A))) < 3e-7);

% Les vecteurs propres d'une matrice défective en sont quand même, et deux
% valeurs propres voisines d'une matrice normale gardent leur écart (le code
% d'algèbre écrit à la main, sans LAPACK, perdait l'un et l'autre).
A = [-11+19i -9-40i; -8+6i 3-19i];
[V, D] = eig(A);
assert(norm(A*V - V*D) < 1e-6 * norm(A));
M = [1 0 2; 1 1 2; 0 1 1];
l = eig(M * blkdiag([-5 2^-20; -2^-20 -5], 3) / M);
assert(abs(max(imag(l)) - 2^-20) < 1e-3 * 2^-20);

% « The result is of type single » quand un opérande l'est (page
% « Floating-Point Numbers ») : un complexe aussi, et le produit de matrices.
x = single(0.1+2i);
assert(isa(x+1, 'single') && isa(x*2, 'single') && isa(x/3, 'single') && isa(3\x, 'single'));
assert(isa(x-(2-1i), 'single') && isa(x.^2, 'single') && isa(single(-2)^0.5, 'single'));
assert(isa([x x]*[x; x], 'single') && isa([x 1; 1 x]^2, 'single') && isa(x == x, 'logical'));
assert(isequal(real(x/3), real(x)/3) && isequal(imag(x/3), imag(x)/3), 'arrondi en single');
assert(isa(abs(x), 'single') && isa(imag(x), 'single') && isa(angle(x), 'single'));
p = single([0.1 0.2; 0.3 0.4]) * single([0.1; 0.2]);
assert(isequal(double(p), double(single(double(p)))), 'un single n''a pas plus de chiffres');

% Normes.
assert(abs(norm([3 4]) - 5) < 1e-12);
assert(abs(norm([1 2; 3 4], 'fro') - sqrt(30)) < 1e-12);
assert(abs(norm([1 -2 3], 1) - 6) < 1e-12);
assert(abs(norm([1 -2 3], inf) - 3) < 1e-12);

% Polynômes.
assert(abs(polyval([1 2 3], 2) - 11) < 1e-12);
r = sort(roots([1 -3 2]));
assert(max(abs(r - [1; 2])) < 1e-10);
assert(max(abs(poly([1 2]) - [1 -3 2])) < 1e-12);
p = polyfit([1 2 3], [2 4 6], 1);
assert(abs(p(1) - 2) < 1e-10);
assert(max(abs(polyder([3 2 1]) - [6 2])) < 1e-12);
assert(max(abs(conv([1 1], [1 -1]) - [1 0 -1])) < 1e-12);

% Interpolation.
assert(abs(interp1([1 2 3], [10 20 30], 2.5) - 25) < 1e-12);
% Hors de l'intervalle : NaN, sauf si on donne 'extrap' ou une valeur.
assert(isnan(interp1([1 2 3], [10 20 30], 4)));
assert(interp1([1 2 3], [10 20 30], 4, 'linear', 0) == 0);
assert(interp1([1 2 3], [10 20 30], 0, 'linear', -1) == -1);
assert(abs(interp1([1 2 3], [10 20 30], 4, 'linear', 'extrap') - 40) < 1e-12);
assert(isnan(interp1([1 2 3], [10 20 30], 0.5, 'nearest')));
assert(interp1([1 2 3], [10 20 30], 0.5, 'nearest', 7) == 7);
assert(interp1([1 2 3], [10 20 30], 1.4, 'nearest') == 10);
assert(abs(spline([0 1 2 3], [0 1 4 9], 1.5) - 2.25) < 0.2);

% Zéros et minimisation.
assert(abs(fzero(@(x) x^2 - 2, [0 2]) - sqrt(2)) < 1e-8);
assert(abs(fminbnd(@(x) (x - 3)^2, 0, 10) - 3) < 1e-6);
xm = fminsearch(@(v) (v(1) - 1)^2 + (v(2) + 2)^2, [0 0]);
assert(abs(xm(1) - 1) < 1e-4 && abs(xm(2) + 2) < 1e-4);

% Intégration.
assert(abs(integral(@(x) x.^2, 0, 3) - 9) < 1e-8);
assert(abs(integral(@(x) sin(x), 0, pi) - 2) < 1e-8);
assert(abs(trapz([0 1 2], [0 1 2]) - 2) < 1e-12);
% Bornes infinies : MATLAB les accepte, par changement de variable. Sans
% cela le milieu de [-Inf, Inf] valait NaN, et la subdivision ne
% s'arretait jamais.
assert(abs(integral(@(x) exp(-x.^2), -Inf, Inf) - sqrt(pi)) < 1e-6);
assert(abs(integral(@(x) 1./(1+x.^2), -Inf, Inf) - pi) < 1e-5);
assert(abs(integral(@(x) exp(-x), 0, Inf) - 1) < 1e-6);
assert(abs(integral(@(x) exp(x), -Inf, 0) - 1) < 1e-6);
assert(abs(quadgk(@(x) exp(-x.^2), -Inf, Inf) - sqrt(pi)) < 1e-6);
% Les bornes finies n'ont pas change.
assert(abs(integral(@sin, 0, pi) - 2) < 1e-8);
assert(abs(integral(@(x) x.^2, 3, 0) + 9) < 1e-8);   % bornes inversees

% Équations différentielles.
[t, y] = ode45(@(t, y) -y, [0 1], 1);
assert(abs(y(end) - exp(-1)) < 1e-5);
[t2, y2] = ode45(@(t, y) [y(2); -y(1)], [0 pi], [0; 1]);
assert(abs(y2(end, 1) - sin(pi)) < 1e-4);

%% ------------------------------------------- equations raides
% Un probleme raide dont on connait la solution exacte : pour
%    y' = L (y - sin t) + cos t,  y(0) = 0,
% la solution est y(t) = sin t quel que soit L. Avec L = -1e4 le probleme
% est franchement raide : un solveur explicite y prend des pas dictes par
% la stabilite, pas par la precision.
L = -1e4;
raide = @(t, y) L * (y - sin(t)) + cos(t);
for nomSolveur = {'ode15s', 'ode23s', 'ode23t', 'ode23tb'}
    [tr, yr] = feval(nomSolveur{1}, raide, [0 2*pi], 0);
    assert(tr(1) == 0 && abs(tr(end) - 2*pi) < 1e-12);
    assert(max(abs(yr - sin(tr))) < 1e-5);
    % Un solveur implicite doit y arriver en bien moins de pas qu'ode45.
    assert(numel(tr) < 6000);
end
% ode45 sur le meme probleme prend des milliers de pas : c'est la
% definition d'un probleme raide.
[t45, y45] = ode45(raide, [0 2*pi], 0);
assert(numel(t45) > 10000);
[t15, ~] = ode15s(raide, [0 2*pi], 0);
assert(numel(t15) < numel(t45) / 10);

% Systeme lineaire 2x2 a solution exacte : y' = [-2 1; 1 -2] y,
% y(0) = [1;0] donne y = [(e^-t + e^-3t)/2 ; (e^-t - e^-3t)/2].
A = [-2 1; 1 -2];
for nomSolveur = {'ode15s', 'ode23s', 'ode23t', 'ode23tb'}
    [tl, yl] = feval(nomSolveur{1}, @(t, y) A * y, [0 5], [1; 0]);
    exact1 = 0.5 * (exp(-tl) + exp(-3*tl));
    exact2 = 0.5 * (exp(-tl) - exp(-3*tl));
    assert(max(abs(yl(:, 1) - exact1)) < 1e-4);
    assert(max(abs(yl(:, 2) - exact2)) < 1e-4);
end

% Instants demandes : la sortie suit exactement le vecteur donne.
[td, yd] = ode15s(@(t, y) -y, [0 0.25 0.5 1], 1);
assert(isequal(size(yd), [4 1]));
assert(max(abs(td(:) - [0; 0.25; 0.5; 1])) < 1e-12);
assert(abs(yd(end) - exp(-1)) < 1e-4);

% Sortie a une seule variable : la structure de solution de MATLAB.
sol = ode23s(@(t, y) -y, [0 1], 1);
assert(isfield(sol, 'x') && isfield(sol, 'y'));
assert(abs(sol.y(end) - exp(-1)) < 1e-5);

% Les tolerances passees par odeset sont prises en compte : plus lache,
% moins de pas.
lache = odeset('RelTol', 1e-3, 'AbsTol', 1e-5);
[tLache, ~] = ode15s(raide, [0 2*pi], 0, lache);
[tSerre, ~] = ode15s(raide, [0 2*pi], 0, odeset('RelTol', 1e-9, 'AbsTol', 1e-12));
assert(numel(tLache) < numel(tSerre));
assert(abs(odeget(lache, 'RelTol') - 1e-3) < 1e-15);
assert(isempty(odeget(lache, 'MaxStep')));
assert(odeget(lache, 'MaxStep', 7) == 7);

% Robertson : cinetique chimique tres raide. La somme des especes est un
% invariant exact du systeme ; on la verifie sur toute la trajectoire.
robertson = @(t, y) [-0.04*y(1) + 1e4*y(2)*y(3);
                      0.04*y(1) - 1e4*y(2)*y(3) - 3e7*y(2)^2;
                      3e7*y(2)^2];
[tRob, yRob] = ode15s(robertson, [0 1e5], [1; 0; 0]);
assert(max(abs(sum(yRob, 2) - 1)) < 1e-6);
assert(all(diff(yRob(:, 3)) >= -1e-12));      % y3 ne peut que croitre
assert(all(yRob(:, 2) >= -1e-12));            % ni y2 devenir negatif
assert(yRob(end, 3) > 0.98 && yRob(end, 1) < 0.02);

% Van der Pol raide, mu = 1000 : l'exemple de reference. Deux solveurs
% independants doivent tomber sur la meme valeur finale.
mu = 1000;
vdp = @(t, y) [y(2); mu*(1 - y(1)^2)*y(2) - y(1)];
[~, yv] = ode15s(vdp, [0 3000], [2; 0]);
[~, yv2] = ode23s(vdp, [0 3000], [2; 0]);
assert(abs(yv(end, 1) - yv2(end, 1)) < 1e-2);
assert(abs(yv(end, 1) + 1.5106) < 1e-2);

%% ------------------------------------------- options des solveurs d'EDO
% odeset accepte n'importe quelle casse, et fusionne avec des options
% existantes ; odeget lit de même.
optionsCasse = odeset('reltol', 1e-8, 'ABSTOL', 1e-10);
assert(isfield(optionsCasse, 'RelTol') && isfield(optionsCasse, 'AbsTol'));
assert(odeget(optionsCasse, 'reltol') == 1e-8);
optionsFusion = odeset(optionsCasse, 'MaxStep', 0.01);
assert(odeget(optionsFusion, 'RelTol') == 1e-8);
assert(odeget(optionsFusion, 'MaxStep') == 0.01);
assert(odeget(optionsFusion, 'Refine', 4) == 4);

%% ------------------------------------------------ sortie dense et deval
% Le pas interne d'ode45 est raffiné : les points intermédiaires sont
% aussi justes que les extrémités, ce qu'une corde ne donnerait pas.
[tDense, yDense] = ode45(@(t, y) -y, [0 1], 1);
assert(max(abs(yDense - exp(-tDense))) < 1e-7);
[tBrut, yBrut] = ode45(@(t, y) -y, [0 1], 1, odeset('Refine', 1));
assert(numel(tDense) > 3 * numel(tBrut));
assert(max(abs(yBrut - exp(-tBrut))) < 1e-7);
% Instants imposés : la solution y est interpolée, pas recalculée.
[tImposes, yImposes] = ode45(@(t, y) -y, [0 0.25 0.5 0.75 1], 1);
assert(isequal(size(yImposes), [5 1]));
assert(max(abs(yImposes - exp(-tImposes))) < 1e-7);
% deval évalue la solution partout, à la précision de l'intégration.
solutionDense = ode45(@(t, y) -y, [0 1], 1);
instantsFins = linspace(0, 1, 17);
assert(max(abs(deval(solutionDense, instantsFins) - exp(-instantsFins))) < 1e-7);
assert(abs(deval(solutionDense, 0.5) - exp(-0.5)) < 1e-7);
solutionSysteme = ode45(@(t, y) [y(2); -y(1)], [0 2*pi], [0; 1]);
assert(max(abs(deval(solutionSysteme, pi/2) - [1; 0])) < 1e-6);
assert(abs(deval(solutionSysteme, pi/2, 1) - 1) < 1e-6);
% Même chose pour un solveur implicite, par interpolation d'Hermite.
solutionRaide = ode15s(@(t, y) -y, [0 1], 1, odeset('RelTol', 1e-10, 'AbsTol', 1e-12));
assert(max(abs(deval(solutionRaide, instantsFins) - exp(-instantsFins))) < 1e-8);
[tRaideImposes, yRaideImposes] = ode15s(@(t, y) -y, linspace(0, 1, 11), 1, ...
                                        odeset('RelTol', 1e-10, 'AbsTol', 1e-12));
assert(max(abs(yRaideImposes - exp(-tRaideImposes))) < 1e-8);

%% ---------------------------------------------------------- événements
% Chute libre : la balle touche le sol à sqrt(2h/g), et l'intégration
% s'arrête là. L'instant est trouvé sur l'interpolant, pas au pas près.
optionsChute = odeset('Events', @evenementSol, 'RelTol', 1e-9, 'AbsTol', 1e-12);
[tChute, ~, tContact, yContact, iContact] = ode45(@(t, y) [y(2); -9.81], [0 10], [10; 0], optionsChute);
assert(abs(tContact - sqrt(2 * 10 / 9.81)) < 1e-8);
assert(abs(yContact(1)) < 1e-9);
assert(abs(yContact(2) + sqrt(2 * 9.81 * 10)) < 1e-6);
assert(iContact == 1);
assert(abs(tChute(end) - tContact) < 1e-12);
% Événement non terminal : les passages par zéro d'un sinus sont tous
% relevés, et seulement eux.
optionsZero = odeset('Events', @evenementZero, 'RelTol', 1e-10, 'AbsTol', 1e-12);
[~, ~, instantsZero] = ode45(@(t, y) [y(2); -y(1)], [0 10], [0; 1], optionsZero);
assert(numel(instantsZero) == 3);
assert(max(abs(instantsZero' - [pi 2*pi 3*pi])) < 1e-7);
% Le sens de traversée filtre : une fois sur deux.
[~, ~, instantsMontants] = ode45(@(t, y) [y(2); -y(1)], [0 10], [0; 1], ...
                                 odeset('Events', @evenementMontant, 'RelTol', 1e-10));
assert(numel(instantsMontants) == 1);
assert(abs(instantsMontants - 2*pi) < 1e-6);
% Les solveurs implicites détectent les événements de la même façon.
optionsSeuil = odeset('Events', @evenementSeuil, 'RelTol', 1e-9, 'AbsTol', 1e-12);
for nomSolveurEvenement = {'ode15s', 'ode23t', 'ode23tb'}
    [tSeuil, ~, tDemi, yDemi] = feval(nomSolveurEvenement{1}, @(t, y) -y, [0 5], 1, optionsSeuil);
    assert(abs(tDemi - log(2)) < 1e-7);
    assert(abs(yDemi - 0.5) < 1e-8);
    assert(abs(tSeuil(end) - tDemi) < 1e-12);
end

%% --------------------------------------- masse, jacobienne, motif creux
% M y' = f : la solution est y = exp(-t/M) composante par composante.
matriceMasse = [2 0; 0 4];
solutionMasse = ode45(@(t, y) [-y(1); -y(2)], [0 1], [1; 1], ...
                      odeset('Mass', matriceMasse, 'RelTol', 1e-10, 'AbsTol', 1e-12));
valeurMasse = deval(solutionMasse, 1);
assert(max(abs(valeurMasse - [exp(-0.5); exp(-0.25)])) < 1e-8);
[~, yMasseRaide] = ode15s(@(t, y) [-y(1); -y(2)], [0 1], [1; 1], ...
                          odeset('Mass', matriceMasse, 'RelTol', 1e-10, 'AbsTol', 1e-12));
assert(max(abs(yMasseRaide(end, :) - [exp(-0.5) exp(-0.25)])) < 1e-8);
% Jacobienne fournie, en fonction ou en constante : même solution.
coefficientRaide = -1e4;
problemeRaide = @(t, y) coefficientRaide * (y - sin(t)) + cos(t);
[tJacobienne, yJacobienne] = ode15s(problemeRaide, [0 2*pi], 0, ...
                                    odeset('Jacobian', @(t, y) coefficientRaide));
assert(max(abs(yJacobienne - sin(tJacobienne))) < 1e-5);
[tConstante, yConstante] = ode15s(problemeRaide, [0 2*pi], 0, ...
                                  odeset('Jacobian', coefficientRaide));
assert(max(abs(yConstante - sin(tConstante))) < 1e-5);
% JPattern : le résultat ne change pas, mais la jacobienne se calcule par
% groupes de colonnes disjointes. Sur un tridiagonal, trois groupes
% suffisent pour vingt colonnes.
tailleTridiagonale = 20;
matriceTridiagonale = -2 * eye(tailleTridiagonale) + ...
                      diag(ones(tailleTridiagonale - 1, 1), 1) + ...
                      diag(ones(tailleTridiagonale - 1, 1), -1);
motifCreux = double(matriceTridiagonale ~= 0);
etatInitialTridiagonal = sin((1:tailleTridiagonale)' * pi / (tailleTridiagonale + 1));
optionsSerrees = odeset('RelTol', 1e-8, 'AbsTol', 1e-10);
[~, ySansMotif] = ode15s(@(t, y) matriceTridiagonale * y, [0 1], etatInitialTridiagonal, optionsSerrees);
[~, yAvecMotif] = ode15s(@(t, y) matriceTridiagonale * y, [0 1], etatInitialTridiagonal, ...
                         odeset(optionsSerrees, 'JPattern', motifCreux));
assert(max(abs(ySansMotif(end, :) - yAvecMotif(end, :))) < 1e-12);
solutionExacte = expm(matriceTridiagonale) * etatInitialTridiagonal;
assert(max(abs(yAvecMotif(end, :)' - solutionExacte)) < 1e-7);

%% ------------------------------------------- racine d'un nombre negatif
% Exacte partout : la libc++ de macOS donnait à sqrt(-36) une partie réelle de
% 3.7e-16, et verifyEqual de l'exemple SolverTest des pages y échouait.
assert(isequal(sqrt(-36), 6i) && isequal(sqrt([-4 9 -1]), [2i 3 1i]), 'sqrt, négatif');
assert(isequal(sqrt(-5 + 12i), 2 + 3i) && isequal(sqrt(-5 - 12i), 2 - 3i), 'sqrt, complexe');

%% ------------------------------------------------- operations binaires
% Un decalage perd les bits qui sortent de la largeur du type, et le
% complement se prend dans cette meme largeur : sans cela, la saturation
% du type rendait bitshift(uint8(255),1) inchange et bitcmp(uint8(15))
% egal a 255.
assert(bitshift(uint8(255), 1) == 254);
assert(bitshift(uint8(1), 7) == 128);
assert(bitshift(uint8(1), 8) == 0);
assert(bitcmp(uint8(0)) == 255);
assert(bitcmp(uint8(15)) == 240);
assert(bitcmp(uint16(0)) == 65535);
assert(bitcmp(bitcmp(uint8(42))) == 42);
% Un double se lit comme un uint64 (page bitcmp) : son complement a 64 bits.
assert(bitcmp(0) == double(intmax('uint64')));
assert(bitshift(1, 3) == 8 && bitshift(12, -2) == 3);

% BITGET lit un bit, BITSET en pose un : poser puis lire redonne ce qu'on
% a pose, et l'ecriture binaire complete se relit rang par rang.
assert(bitget(5, 1) == 1 && bitget(5, 2) == 0 && bitget(5, 3) == 1);
assert(isequal(bitget(5, 1:3), [1 0 1]));
assert(isequal(bitget(uint8(160), 1:8), uint8([0 0 0 0 0 1 0 1])));
assert(bitset(4, 1) == 5);
assert(bitset(5, 1, 0) == 4);
assert(bitset(5, 1, 1) == 5, 'poser un bit deja pose ne change rien');
assert(isequal(bitset(0, 1:4), [1 2 4 8]));
for rang = 1:8
    assert(bitget(bitset(0, rang), rang) == 1, 'on relit ce qu''on a pose');
    assert(bitget(bitset(255, rang, 0), rang) == 0);
end
% Le resultat garde la classe de son premier argument.
assert(isa(bitget(uint8(5), 1), 'uint8'));
assert(isa(bitset(uint8(4), 1), 'uint8'));
% Un rang hors de la largeur du type est refuse, non rendu nul : un
% decalage au-dela de la largeur n'a pas de valeur definie.
leve = false;
try
    bitget(uint8(1), 9);
catch
    leve = true;
end
assert(leve, 'le neuvieme bit d''un uint8 n''existe pas');
% « zero turns the bit off and nonzero turns it on » (page bitset).
assert(bitset(1, 2, 3) == 3 && bitset(3, 2, 0) == 1, 'V non nul pose le bit');
% Le type suppose peut etre impose.
assert(bitget(255, 8, 'uint8') == 1);
% BITGET et DEC2BIN disent la meme chose, dans l'ordre inverse.
for n = [0 1 5 42 255]
    ecriture = dec2bin(n, 8);
    assert(isequal(bitget(n, 8:-1:1), double(ecriture) - double('0')));
end

%% --------------------------------------------- log2 et gcd, deuxieme forme
% [F,E] = LOG2(X) rend la forme normalisee du flottant.
[f, e] = log2(8);
assert(f == 0.5 && e == 4 && f * 2^e == 8);
[f, e] = log2([1 2 3]);
assert(max(abs(f .* 2.^e - [1 2 3])) < 1e-15);
% [G,U,V] = GCD(A,B) rend les coefficients de Bezout.
[g, u, v] = gcd(12, 18);
assert(g == 6 && u * 12 + v * 18 == 6);
[g, u, v] = gcd([12 15], [18 25]);
assert(isequal(g, [6 5]));
assert(isequal(u .* [12 15] + v .* [18 25], [6 5]));

%% ------------------------------- extrema locaux, ruptures, fenetres
% ISLOCALMAX marque les points strictement plus hauts que leurs deux
% voisins ; les extremites n'en sont jamais, faute d'un voisin d'un cote.
assert(isequal(islocalmax([1 3 2 5 4]), logical([0 1 0 1 0])));
assert(isequal(islocalmin([3 1 2 0 4]), logical([0 1 0 1 0])));
assert(~any(islocalmax([1 2 3 4])), 'une montee n''a pas de sommet');
assert(~any(islocalmax([1 2])), 'deux points n''en ont pas non plus');
% Un plateau ne compte que pour un maximum, pose sur son premier point.
assert(isequal(islocalmax([1 2 2 1]), logical([0 1 0 0])));
% La proeminence : hauteur au-dessus du col le plus haut qui separe d'un
% sommet plus eleve. Le grand pic domine le petit.
[marque, proeminence] = islocalmax([0 1 0 5 0]);
assert(isequal(marque, logical([0 1 0 1 0])));
assert(proeminence(4) == 5 && proeminence(2) == 1);
assert(all(proeminence(~marque) == 0), 'ailleurs elle est nulle');
% Un seuil de proeminence ecarte les ondulations.
assert(~any(islocalmax([1 3 2 5 4], 'MinProminence', 2)));
assert(sum(islocalmax([1 5 1 4 1], 'MaxNumExtrema', 1)) == 1);
% Un minimum de A est un maximum de -A : rien d'autre ne les separe.
rng(3);
bruit = randn(1, 60);
assert(isequal(islocalmin(bruit), islocalmax(-bruit)));

% ISCHANGE decoupe la serie au moindre cout, penalise : le decoupage est
% optimal, non glouton.
assert(isequal(find(ischange([ones(1, 20), 5 * ones(1, 20)])), 21));
assert(isequal(find(ischange([ones(1, 10), 5 * ones(1, 10), ones(1, 10)])), [11 21]));
assert(isequal(find(ischange([1:20, 20:-1:1], 'linear')), 21), ...
       'la rupture de pente est au sommet du toit');
% Sur du bruit pur, il ne trouve rien : c'est la penalite qui l'en empeche.
rng(2);
assert(~any(ischange(randn(1, 80))));
% Une marche noyee dans le bruit se retrouve quand meme.
rng(1);
assert(isequal(find(ischange([randn(1, 60), randn(1, 60) + 4])), 61));
% Les parametres de segment suivent le modele choisi.
[~, s1] = ischange([ones(1, 10), 5 * ones(1, 10)]);
assert(s1(1) == 1 && s1(20) == 5);
[~, ~, s2] = ischange([1:10, 30:-1:21], 'linear');
assert(abs(s2(1) - 1) < 1e-10 && abs(s2(end) + 1) < 1e-10);
assert(sum(ischange([ones(1, 20), 5 * ones(1, 20)], 'MaxNumChanges', 1)) == 1);

% MOVMAD : l'ecart absolu median glissant ne bouge pas pour une valeur
% isolee, la ou l'ecart type glissant s'envole.
assert(max(movmad([1 1 1 100 1 1 1], 3)) < max(movstd([1 1 1 100 1 1 1], 3)));
assert(all(movmad(ones(1, 10), 3) == 0), 'un plateau n''a pas de dispersion');
assert(numel(movmad(1:10, 3, 'Endpoints', 'discard')) == 8);

% TOPKROWS : le sommet du tri, sans trier plus qu'il ne faut.
assert(isequal(topkrows([3 1; 1 2; 2 3], 2), [3 1; 2 3]));
assert(isequal(topkrows([3 1; 1 2; 2 3], 2, 2), [2 3; 1 2]));
assert(isequal(topkrows([3 1; 1 2; 2 3], 2, 1, 'ascend'), [1 2; 2 3]));
[dessus, rangs] = topkrows([3 1; 1 2; 2 3], 1);
assert(rangs == 1 && isequal(dessus, [3 1]));
assert(size(topkrows([3 1; 1 2], 10), 1) == 2, 'K trop grand rend tout');

%% ------------------------------------------- quadrature en dimension
% La regle de Gauss-Legendre a n points integre exactement tout polynome
% de degre 2n-1 : c'est la propriete qui la definit, et elle se verifie
% directement.
assert(abs(integral2(@(x, y) ones(size(x)), 0, 2, 0, 3) - 6) < 1e-10);
assert(abs(integral2(@(x, y) x .* y, 0, 1, 0, 1) - 0.25) < 1e-12);
assert(abs(integral2(@(x, y) x .^ 5 .* y .^ 5, 0, 1, 0, 1) - 1/36) < 1e-12, ...
       'un polynome de degre cinq passe exactement');
assert(abs(integral2(@(x, y) sin(x) .* cos(y), 0, pi, 0, pi/2) - 2) < 1e-10);
% L'integrale d'une gaussienne sur un grand carre approche pi.
assert(abs(integral2(@(x, y) exp(-(x.^2 + y.^2)), -6, 6, -6, 6) - pi) < 1e-8);

assert(abs(integral3(@(x, y, z) ones(size(x)), 0, 1, 0, 1, 0, 1) - 1) < 1e-10);
assert(abs(integral3(@(x, y, z) x .* y .* z, 0, 1, 0, 1, 0, 1) - 0.125) < 1e-12);
assert(abs(integral3(@(x, y, z) x + y + z, 0, 1, 0, 1, 0, 1) - 1.5) < 1e-10);
% Le volume d'un pave se lit dans les bornes.
assert(abs(integral3(@(x, y, z) ones(size(x)), 0, 2, 0, 3, 0, 4) - 24) < 1e-9);

% QUAD2D est l'ancien nom d'INTEGRAL2 : les deux doivent coincider.
assert(abs(quad2d(@(x, y) x .* y, 0, 1, 0, 1) - ...
           integral2(@(x, y) x .* y, 0, 1, 0, 1)) < 1e-14);

%% ------------------------------------------------------------- FACTOR
% La décomposition en facteurs premiers se vérifie sur elle-même : le
% produit des facteurs vaut le nombre, et chacun est premier. Aucune table
% n'est nécessaire.
for n = [2 3 4 60 97 1024 1234567 999983 2^20 123456789]
    f = factor(n);
    assert(prod(f) == n);
    assert(all(isprime(f)));
    assert(all(diff(f) >= 0));          % rendus en ordre croissant
end
% Un nombre premier n'a que lui-même pour facteur.
assert(isequal(factor(97), 97));
assert(isequal(factor(999983), 999983));
% Un carré parfait a ses facteurs deux fois.
assert(isequal(factor(36), [2 2 3 3]));
% Un n'a aucun facteur : le produit d'une liste vide vaut un.
assert(isempty(factor(1)));
assert(prod(factor(1)) == 1);
% Ce qui n'est pas un entier positif est refusé.
for mauvais = {0, -5, 2.5, [2 3]}
    refuse = false;
    try
        factor(mauvais{1});
    catch
        refuse = true;
    end
    assert(refuse);
end
% Le plus grand facteur d'un produit de deux premiers est le plus grand
% des deux : la division d'essai ne s'arrête pas trop tôt.
assert(isequal(factor(7919 * 7907), [7907 7919]));

% interpn : l'interpolation sur une grille à N dimensions. Une fonction
% affine est rendue exactement ; hors de la grille, NaN ou EXTRAPVAL.
[x1, x2, x3] = ndgrid(0:1, 0:2, 0:3);
Vn = x1 + 10 * x2 + 100 * x3;
assert(abs(interpn(0:1, 0:2, 0:3, Vn, 0.5, 1.5, 2) - 215.5) < 1e-12);
assert(isnan(interpn(0:1, 0:2, 0:3, Vn, 2, 0, 0)));
assert(interpn(0:1, 0:2, 0:3, Vn, 2, 0, 0, 'linear', -1) == -1);
assert(max(abs(interpn(x1, x2, x3, Vn, [0.25 0.75], [1 2], [3 0]) - [310.25 20.75])) < 1e-12);
assert(abs(interpn(Vn, 1.5, 2, 3) - 210.5) < 1e-12);
assert(interpn(0:1, 0:2, 0:3, Vn, 0.4, 1.6, 2.5, 'nearest') == 320);
assert(isequal(size(interpn(0:1, 0:2, 0:3, Vn, [0 1], [0 1 2], 0)), [2 3]));
assert(abs(interpn([1 2 3], [10 20 30], 2.5) - 25) < 1e-12);
assert(abs(interpn([10 20 30], 2.5) - 25) < 1e-12);
q = interpn(0:2, [0 10 20], [0.5 1.5 3]);
assert(isequal(q(1:2), [5 15]) && isnan(q(3)));
assert(strcmp(identifiantErreur(@() interpn(0:1, 0:2, Vn(:, :, 1), 0, 0, 'bicubique')), ...
              'MATLAB:interpn:InvalidMethod'));
assert(strcmp(identifiantErreur(@() interpn(0:1, [0 2 1], zeros(2, 3), 0, 0)), ...
              'MATLAB:interpn:GridNotMonotonic'));
assert(strcmp(identifiantErreur(@() interpn(0:1, 0:2, zeros(2, 4), 0, 0)), ...
              'MATLAB:interpn:GridSize'));
% Les méthodes d'ordre trois s'appliquent dimension après dimension : la
% spline et la convolution cubique rendent exactement un polynôme de
% degré trois en x1 et deux en x2.
[g1, g2] = ndgrid(0:5, 0:4);
F = g1.^3 - 2 * g2.^2 + g1 .* g2;
exact = 2.5^3 - 2 * 1.5^2 + 2.5 * 1.5;
assert(abs(interpn(0:5, 0:4, F, 2.5, 1.5, 'spline') - exact) < 1e-10);
assert(abs(interpn(0:5, 0:4, F, 2.5, 1.5, 'cubic') - exact) < 1e-10);
assert(abs(interpn(0:5, 0:4, F, 2.5, 1.5, 'makima') - exact) < 0.1);
assert(abs(interpn(0:5, 0:4, F, 6, 1.5, 'spline', 'extrap') - (216 - 4.5 + 9)) < 1e-9);
% interp2 : la grille de MESHGRID, en vecteurs ligne ou colonne, ou en
% tableaux ; NaN hors de la grille ; interp2(V, K) raffine la grille.
[X2, Y2] = meshgrid(0:2, 0:1);
V2 = X2 + 10 * Y2;
assert(abs(interp2(X2, Y2, V2, 1.5, 0.5) - 6.5) < 1e-12);
assert(isnan(interp2(X2, Y2, V2, 3, 0)) && interp2(X2, Y2, V2, 3, 0, 'linear', -7) == -7);
assert(abs(interp2(1:3, 1:3, magic(3), 2.5, 1.5) - 4.75) < 1e-12);
T2 = sqrt((1:11)' * (1:11));
assert(abs(interp2(10:10:110, (10:10:110)', T2, 42, 25) - interp2(T2, 4.2, 2.5)) < 1e-12);
assert(isequal(interp2(0:2, 0:1, V2, [0 1 2], [0; 1]), [0 1 2; 10 11 12]));
assert(isequal(size(interp2(magic(4))), [7 7]) && isequal(size(interp2(magic(4), 2)), [13 13]));
assert(interp2(X2, Y2, V2, 1.4, 0.6, 'nearest') == 11);
assert(strcmp(identifiantErreur(@() interp2(X2, Y2, V2, 1, 1, 'bilineaire')), ...
              'MATLAB:interp2:InvalidMethod'));
% interp1 : à égale distance de deux points, le plus proche est le plus
% grand.
assert(interp1([0 1], [0 10], 0.5, 'nearest') == 10);
% interp3 suit l'ordre de MESHGRID : les colonnes portent X, les lignes Y.
[X3, Y3, Z3] = meshgrid(0:2, 0:1, 0:3);
W3 = X3 + 10 * Y3 + 100 * Z3;
assert(abs(interp3(X3, Y3, Z3, W3, 1.5, 0.5, 2) - 206.5) < 1e-12);
assert(abs(interp3(W3, 2.5, 1.5, 3) - 206.5) < 1e-12);
assert(isequal(size(interp3(0:2, 0:1, 0:3, W3, [0 1 2], [0 1], 1)), [2 3]));

% num2cell(A, DIMS) : une cellule par position des dimensions non réunies.
A = magic(3);
C = num2cell(A, 1);
assert(isequal(size(C), [1 3]) && isequal(C{2}, A(:, 2)));
C = num2cell(A, 2);
assert(isequal(size(C), [3 1]) && isequal(C{3}, A(3, :)));
C = num2cell(A, [1 2]);
assert(isequal(size(C), [1 1]) && isequal(C{1}, A));
C = num2cell(reshape(1:8, 2, 2, 2), 3);
assert(isequal(size(C), [2 2]) && isequal(C{2, 1}(:)', [2 6]));
C = num2cell(zeros(0, 3), 1);
assert(isequal(size(C), [1 3]) && isequal(size(C{1}), [0 1]));
C = num2cell({1, 'a'; 2, 'b'}, 1);
assert(iscell(C{2}) && isequal(C{2}, {'a'; 'b'}));
assert(strcmp(identifiantErreur(@() num2cell(A, 0)), 'MATLAB:num2cell:InvalidDimension'));

% interp1 interpole chaque colonne d'une matrice d'ordonnées : une ligne
% par point demandé, une colonne par jeu de valeurs.
assert(isequal(interp1([0 2], [1 10; 3 30], 1), [2 20]));
assert(isequal(interp1([0 2], [1 10; 3 30], [0.5; 1]), [1.5 15; 2 20]));
assert(isequal(interp1([0; 1; 2], [0 0; 1 10; 4 40], 1.5, 'previous'), [1 10]));
assert(isequal(size(interp1([0 1], [1 2 3; 4 5 6], [0 0.5 1])), [3 3]));

%% --------------------------------------------- le generateur de MATLAB
% rng(0) doit rendre les nombres de MATLAB : ceux des exemples de sa
% documentation. MT19937 (la graine 0 vaut 5489), doubles sur 53 bits,
% randn par le ziggurat a 256 bandes de Marsaglia et Tsang.
rng(0);
assert(max(abs(rand(1, 5) - [0.8147 0.9058 0.1270 0.9134 0.6324])) < 5e-5);
rng default;
assert(isequal(randi(10, 1, 5), [9 10 2 10 7]));
rng default;
assert(isequal(randperm(8), [6 3 7 8 5 1 2 4]));
rng(0);
assert(max(abs(randn(1, 10) - [0.5377 1.8339 -2.2588 0.8622 0.3188 -1.3077 ...
                               -0.4336 0.3426 3.5784 2.7694])) < 5e-5);
rng(1);
assert(abs(rand - 0.417022004702574) < 1e-15);
etatAleatoire = rng;
premiers = rand(1, 3);
rng(etatAleatoire);
assert(isequal(rand(1, 3), premiers) && isequal(size(etatAleatoire.State), [625 1]));
% Les branches de rejet du ziggurat (queue, coins), que la documentation
% ne couvre pas, donnent bien une loi normale : ecart de Kolmogorov.
rng(5);
tirages = sort(randn(2e5, 1));
cdfEmpirique = (1:2e5)' / 2e5;
assert(max(abs(cdfEmpirique - 0.5 * erfc(-tirages / sqrt(2)))) < 4e-3);
refusGenerateur = false;
try
    rng(0, 'philox');
catch
    refusGenerateur = true;
end
assert(refusGenerateur);

% --- int64 et uint64 exacts (P43, premiere etape) ---------------------------
% Un double ne tient que 53 bits : les valeurs exactes vont a cote. On
% verifie la propriete qui definit chaque operation, au dernier chiffre.
grand = intmax('int64');
assert(strcmp(sprintf('%d', grand), '9223372036854775807'), 'intmax exact');
assert(strcmp(sprintf('%d', intmin('int64')), '-9223372036854775808'), 'intmin exact');
assert(strcmp(sprintf('%u', intmax('uint64')), '18446744073709551615'), 'intmax uint64');
assert(strcmp(strtrim(evalc('disp(grand)')), '9223372036854775807'), 'affichage exact');
% La somme, la difference, le produit se font sur 128 bits et saturent a la
% fin : 2^62 + 1 garde son dernier chiffre, que le double perdait.
p = int64(2)^62 + 1;
assert(strcmp(num2str(p), '4611686018427387905'), 'int64(2)^62 + 1 exact');
assert(p ~= int64(2)^62 && p - 1 == int64(2)^62, 'et distinct de 2^62');
assert(grand - 1 < grand && ~isequal(grand, grand - 1), 'intmax - 1 differe de intmax');
assert(grand + 1 == grand && intmin('int64') - 1 == intmin('int64'), 'saturation');
assert(-intmin('int64') == grand, 'l''oppose de intmin sature');
assert(uint64(5) - 10 == 0 && ...
       strcmp(sprintf('%u', intmax('uint64') - 5), '18446744073709551610'), 'uint64');
assert(int64(-7) / 2 == -4 && int64(7) / int64(2) == 4, 'division arrondie loin de zero');
assert(int64(5) / 0 == grand && int64(5) + NaN == 0, 'division par zero, NaN');
assert(strcmp(sprintf('%d', p + 0.5), '4611686018427387906'), 'un demi s''arrondit exactement');
assert(strcmp(sprintf('%d', int64(3)^39), '4052555153018976267'), 'puissance exacte');
% Indexer, ecrire, supprimer, concatener, transposer deplacent les valeurs
% exactes.
v = [grand grand-1 grand-2];
assert(v(2) == grand - 1 && v(end) == grand - 2, 'indexation');
v(5) = grand - 3;
assert(v(4) == 0 && v(5) == grand - 3, 'ecriture qui fait grandir');
v(1) = [];
assert(v(1) == grand - 1, 'suppression');
m = [v; v]';
assert(m(4, 2) == grand - 3 && size(m, 1) == 4, 'concatenation et transposee');
assert(strcmp(mat2str(v(1:2)), '[9223372036854775806 9223372036854775805]'), 'mat2str');
% Un fichier MAT garde les 64 bits.
fichier = [tempname '.mat'];
save(fichier, 'v');
relu = load(fichier);
delete(fichier);
assert(isequal(relu.v, v) && strcmp(class(relu.v), 'int64'), 'aller-retour MAT');
% sum et prod : un single reste single ; un entier donne un double par
% defaut, comme dans MATLAB (sum d'une image uint8 ne sature pas), et
% 'native' garde sa classe, sature, et calcule exactement.
assert(isa(sum(int8([100 100])), 'double') && sum(int8([100 100])) == 200, 'entiers : double');
s = sum(int8([100 100]), 'native');
assert(isa(s, 'int8') && s == 127, '''native'' : classe gardee, saturation');
assert(isa(sum(single([1 2])), 'single') && isa(sum(true(1, 3)), 'double'), 'single, logique');
assert(isa(sum(single([1 2]), 'double'), 'double'), '''double''');
assert(strcmp(sprintf('%d', sum(int64([2^62 1]), 'native')), '4611686018427387905'), ...
       'sum native exacte');
assert(strcmp(sprintf('%d', prod(int64(3) * ones(1, 39), 'native')), '4052555153018976267'), ...
       'prod native exact');
assert(isequal(sum(int16([1 2; 3 4]), 2, 'native'), int16([3; 7])), 'selon une dimension');
% max, min et abs departagent ce que les doubles confondent.
[plusGrand, ou] = max([grand-1 grand grand-2]);
assert(plusGrand == grand && ou == 2, 'max exact');
[plusPetit, ou] = min([grand-1 grand grand-2]);
assert(plusPetit == grand - 2 && ou == 3, 'min exact');
assert(max(grand - 1, grand) == grand && min(int64(5), NaN) == 5, 'max de deux');
assert(abs(intmin('int64')) == grand && abs(-(grand - 1)) == grand - 1, 'abs exact');
% cumsum, cumprod, cummax, cummin : la classe de l'entree (un logique
% donne un double), saturee a chaque pas, dans l'ordre ; exacte au-dela de
% 2^53. Valeurs confrontees a NumPy (cumuls sans saturation) et a une
% boucle sur des entiers Python bornes (cumuls satures).
c = cumsum(int8([100 100 -100]));
assert(isa(c, 'int8') && isequal(c, int8([100 127 27])), 'cumsum int8 sature pas a pas');
assert(isequal(cumprod(int8([100 2 -1])), int8([100 127 -127])), 'cumprod int8');
attendu = ['9223372036854775806 9223372036854775807 9223372036854775807 ' ...
           '9223372036854775802 '];
assert(strcmp(sprintf('%d ', cumsum([grand-1 int64(1) int64(1) int64(-5)])), attendu), ...
       'cumsum int64 sature pas a pas');
assert(strcmp(sprintf('%d ', cumsum(int64(2)^60 + int64([1 2 3]))), ...
              '1152921504606846977 2305843009213693955 3458764513820540934 '), 'cumsum exact');
assert(strcmp(sprintf('%d ', cumprod(int64([2^31 2^31 3]))), ...
              '2147483648 4611686018427387904 9223372036854775807 '), 'cumprod int64');
assert(strcmp(sprintf('%u ', cumprod(uint64([2^32 2^32-1 2]))), ...
              '4294967296 18446744069414584320 18446744073709551615 '), 'cumprod uint64');
assert(isequal(cumsum(int64([1 2; 3 4]), 2), int64([1 3; 3 7])), 'cumsum selon dim');
assert(strcmp(sprintf('%d ', cummax([grand-2 grand grand-1])), ...
              '9223372036854775805 9223372036854775807 9223372036854775807 '), 'cummax exact');
assert(isa(cummax(int8(1)), 'int8') && isequal(cummin(uint8([5 3 9])), uint8([5 3 3])), ...
       'cummax, cummin : classe gardee');
assert(isa(cumsum(true(1, 3)), 'double') && isa(cumsum(single([1 2])), 'single'), ...
       'cumsum : logique et single');
% Pas a pas, 1e8 + 4 se perd en simple precision ; un arrondi final
% unique donnerait 100000008 au dernier element.
assert(isequal(cumsum(single([1e8 4 4])), single([1e8 1e8 1e8])), ...
       'cumsum single en simple precision, pas a pas');
% sum et prod 'native' saturent pas a pas, comme cumsum.
assert(sum(int8([100 100 -100]), 'native') == 27, 'sum native pas a pas');
assert(prod(int8([100 2 -1]), 'native') == -127, 'prod native pas a pas');
% sort, sortrows, unique et les ensembles comparent les valeurs exactes
% (verifie contre np.argsort stable, np.unique, np.intersect1d).
M = intmax('uint64');
[t, i] = sort([grand grand-2 grand-1 grand-2]);
assert(isequal(t, [grand-2 grand-2 grand-1 grand]) && isequal(i, [2 4 3 1]), 'sort exact');
[t, i] = sort([grand grand-2 grand-1 grand-2], 'descend');
assert(isequal(t, [grand grand-1 grand-2 grand-2]) && isequal(i, [1 3 2 4]), 'sort descend');
[c, ia, ic] = unique(M - uint64([0 3 1 3]));
assert(isequal(c, [M-3 M-1 M]) && isequal(ia, [2; 3; 1]) && isequal(ic, [3; 1; 2; 1]), ...
       'unique exact');
assert(isequal(unique(M - uint64([0 3 1 3]), 'stable'), [M M-3 M-1]), 'unique stable');
assert(isequal(unique([grand 1; grand-1 2; grand 1], 'rows'), [grand-1 2; grand 1]), ...
       'unique rows');
[t, k] = sortrows([grand 1; grand-1 2]);
assert(isequal(t, [grand-1 2; grand 1]) && isequal(k, [2; 1]), 'sortrows exact');
for colonne = {0, 3, 1e6, 1.5}
    leve = false;
    try
        sortrows(int64([1 2; 3 4]), colonne{1});
    catch
        leve = true;
    end
    assert(leve, 'sortrows refuse une colonne hors du tableau');
end
[tf, loc] = ismember(grand-1, [grand grand-1]);
assert(~ismember(grand-1, grand) && tf && loc == 2, 'ismember exact');
assert(~ismember(int64(2)^53 + 1, 2^53), 'ismember : int64 face a un double');
[c, ia, ib] = intersect([grand-1 grand], [grand grand-2 grand-1]);
assert(isequal(c, [grand-1 grand]) && isequal(ia, [1; 2]) && isequal(ib, [3; 1]), 'intersect');
assert(numel(union(grand-1, grand)) == 2 && isequal(setdiff([grand-1 grand], grand), grand-1), ...
       'union, setdiff');
% Un NaN n'est egal a rien, pas meme a un autre NaN (« treats NaN values
% as distinct », pages union, intersect, setdiff, unique, ismember) : les
% exemples des pages.
assert(isequaln(unique([1 NaN NaN 2]), [1 2 NaN NaN]), 'unique : NaN distincts');
% unique d'un complexe : l'ordre de sort (module, puis angle), l'egalite
% sur les deux parties, la partie imaginaire gardee (verifie contre une
% deduplication Python sur la cle (abs, phase)).
assert(isequal(unique([1+2i 1+3i]), [1+2i 1+3i]), 'unique complexe : parties imaginaires');
[c, ia, ic] = unique([2 1i -1 1i 2]);
assert(isequal(c, [1i -1 2]) && isequal(ia, [2; 3; 1]) && isequal(ic, [3; 1; 2; 1; 3]), ...
       'unique complexe : ordre de sort');
[c, ia, ic] = unique([1i -1 1i NaN]);
assert(isequaln(c, [1i -1 NaN]) && isequal(ia, [1; 2; 4]) && isequal(ic, [1; 2; 1; 3]), ...
       'unique complexe : NaN en queue');
assert(isequal(unique([1+3i 1+2i 1+3i], 'stable'), [1+3i 1+2i]), 'unique complexe stable');
assert(isequal(unique([1+1i 2; 1+1i 2; 0 1i], 'rows'), [0 1i; 1+1i 2]), 'unique rows complexe');
% sort, MissingPlacement 'auto' : « Missing elements are placed last for
% ascending order and first for descending order » ; le tri reste stable.
[t, i] = sort([1 NaN 3], 'descend');
assert(isequaln(t, [NaN 3 1]) && isequal(i, [2 3 1]), 'sort descend : NaN en tete');
[t, i] = sort([NaN 1 NaN 3], 'descend');
assert(isequaln(t, [NaN NaN 3 1]) && isequal(i, [1 3 4 2]), 'sort descend : NaN stables');
[t, i] = sort([NaN 1 NaN 3]);
assert(isequaln(t, [1 3 NaN NaN]) && isequal(i, [2 4 1 3]), 'sort ascend : NaN en queue');
t = sort([1+1i NaN 2], 'descend');
assert(isnan(t(1)) && isequal(t(2:3), [2 1+1i]), 'sort descend complexe : NaN en tete');
% Un complexe se range par module, puis par angle dans ]-pi, pi]
% (verifie contre sorted(key=(abs, angle)) de Python).
[t, i] = sort([1i -1 1 -1i 2]);
assert(isequal(t, [-1i 1 1i -1 2]) && isequal(i, [4 3 1 2 5]), 'sort complexe : angle');
[t, i] = sort([1i -1 1 -1i 2], 'descend');
assert(isequal(t, [2 -1 1i 1 -1i]) && isequal(i, [5 2 1 3 4]), 'sort complexe descend');
[tf, loc] = ismember([NaN 2], [NaN 2]);
assert(isequal(tf, [false true]) && isequal(loc, [0 2]), 'ismember : NaN jamais membre');
assert(isequaln(union([5 NaN 1], [4 NaN NaN]), [1 4 5 NaN NaN NaN]), 'union : NaN distincts');
assert(isequal(intersect([5 NaN NaN], [5 NaN NaN]), 5), 'intersect : NaN distincts');
assert(isequaln(setdiff([5 NaN NaN], [5 NaN]), [NaN NaN]), 'setdiff : NaN distincts');
assert(isequaln(unique([1 NaN; 1 NaN; 0 2], 'rows'), [0 2; 1 NaN; 1 NaN]), ...
       'unique rows : une ligne a NaN est distincte');
[tf, loc] = ismember(int64([5 7]), [NaN 7 5]);
assert(all(tf) && isequal(loc, [3 2]), 'ismember int64 face a un NaN');
% Un entier mele a un double : le resultat est de la classe entiere, le
% double y est ramene avant la comparaison (pas de doublon).
c = union(int64([1 3]), [2.6 3.4]);
assert(isa(c, 'int64') && isequal(c, int64([1 3])), 'union entier et double');
assert(isequal(intersect(int64(3), 3.4), int64(3)) && isempty(setdiff(int64(3), 3.4)), ...
       'intersect, setdiff entier et double');
assert(setdiff(3.4, int64(3)) == 3.4, 'setdiff : la classe de A');
% mod, rem, idivide sur 128 bits (verifie contre np.mod, np.fmod et la
% division entiere de Python) ; idivide suit les regles d'operandes de
% sa page MathWorks et en reproduit les exemples.
p = int64(2)^62 + 1;
assert(mod(p, int64(10)) == 5 && rem(-p, int64(10)) == -5 && mod(-p, int64(10)) == 5, 'mod, rem');
assert(mod(p, -7) == -2 && rem(p, -7) == 5, 'mod, rem avec un double');
assert(mod(M, uint64(1000000007)) == 582344007, 'mod uint64');
assert(mod(p, int64(0)) == p && rem(p, int64(0)) == 0, 'mod(a,0) = a, rem(a,0) = 0');
q = idivide(p, int64(7));
assert(strcmp(sprintf('%d', q), '658812288346769700'), 'idivide fix exact');
assert(idivide(p, int64(7), 'ceil') == q + 1 && idivide(p, int64(7), 'round') == q + 1 && ...
       idivide(p, int64(7), 'floor') == q && idivide(-p, int64(7), 'floor') == -q - 1, ...
       'idivide : les quatre arrondis');
assert(idivide(intmin('int64'), int64(-1)) == grand, 'idivide sature');
assert(isequal(idivide(int64([5 -5 0]), int64(0)), [grand intmin('int64') 0]), 'division par 0');
assert(isequal(idivide(int16([-7 -4 7 11]), int16(10)), int16([0 0 0 1])), 'exemple MathWorks');
assert(isequal(idivide(2, int32([-3 3 4]), 'floor'), int32([-1 0 0])) && ...
       isequal(idivide(2, int32([-3 3 4]), 'round'), int32([-1 1 1])), 'double scalaire');
erreurs = {@() idivide(7, 2), @() idivide(int64(7), 2), @() idivide(int8(7), int8(2), 'x'), ...
           @() idivide(int8([7 8]), [2 2])};
for k = 1:numel(erreurs)
    leve = false;
    try
        erreurs{k}();
    catch
        leve = true;
    end
    assert(leve, sprintf('idivide refuse le cas %d', k));
end
% Les operations sur les bits, sur les 64 bits exacts (verifie contre
% np.bitwise_and/or/xor, np.left_shift, np.right_shift, np.invert en uint64
% et int64), et les exemples des pages MathWorks : un double se lit comme
% un uint64, un signe en complement a deux, un decalage a gauche perd ce
% qui deborde, y compris le bit de signe.
assert(bitand(p, int64(3)) == 1 && bitor(int64(2)^62, int64(1)) == p, 'bitand, bitor int64');
assert(strcmp(sprintf('%u', bitxor(M, uint64(2)^63)), '9223372036854775807'), 'bitxor');
assert(bitand(M, uint64(255)) == 255, 'bitand uint64');
assert(bitshift(uint64(1), 63) == uint64(2)^63 && bitshift(M, 1) == M - 1 && ...
       bitshift(M, -60) == 15 && bitshift(uint64(1), 64) == 0, 'bitshift uint64');
assert(strcmp(sprintf('%u', bitshift(uint64(3), 62)), '13835058055282163712'), 'bitshift 3<<62');
assert(bitshift(int64(-8), -1) == -4 && ...
       strcmp(sprintf('%d', bitshift(-(int64(2)^62) - 1, -3)), '-576460752303423489'), ...
       'bitshift arithmetique');
assert(isequal(bitshift(6, 5:7, 'uint8'), [192 128 0]) && ...
       isequal(bitshift(6, 5:7, 'int8'), [-64 -128 0]), 'exemple MathWorks');
assert(bitshift(int8(127), 1) == -2, 'le bit de signe n''est pas garde a gauche');
assert(bitcmp(uint64(0)) == M && bitcmp(int64(0)) == -1 && bitcmp(grand) == intmin('int64'), ...
       'bitcmp 64 bits');
assert(bitcmp(int8(-11)) == 10 && bitcmp(64, 'uint8') == 191, 'exemples MathWorks de bitcmp');
assert(bitand(-5, 6, 'int8') == 2 && bitor(-5, 6, 'int8') == -1 && ...
       bitxor(-5, 6, 'int8') == -3 && isa(bitand(-5, 6, 'int8'), 'double'), 'complement a deux');
assert(isequal(bitget(-29, 8:-1:1, 'int8'), [1 1 1 0 0 0 1 1]), 'bitget negatif');
assert(bitget(M, 64) == 1 && bitget(M, 1) == 1 && bitset(uint64(2)^63, 1) == uint64(2)^63 + 1, ...
       'bitget, bitset uint64');
assert(bitset(75, 5, 'int8') == 91 && isequal(bitset(0, 2:6, [1 0 0 1 1], 'int8'), ...
       [2 0 0 16 32]), 'exemples MathWorks de bitset');
assert(bitset(int8(0), 8) == -128, 'bitset : le bit de signe');
erreurs = {@() bitand(-1, 1), @() bitand(1.5, 1), @() bitshift(300, 1, 'int8'), ...
           @() bitcmp(int8(1), 'uint8'), @() bitand(1, 1, 'single')};
for k = 1:numel(erreurs)
    leve = false;
    try
        erreurs{k}();
    catch
        leve = true;
    end
    assert(leve, sprintf('operation sur les bits refusee, cas %d', k));
end
% typecast lit et ecrit les 64 bits exacts (verifie contre struct.pack et
% ndarray.view de NumPy) ; les exemples de sa page MathWorks.
assert(strcmp(sprintf('%u', typecast(pi, 'uint64')), '4614256656552045848'), 'typecast pi');
assert(typecast(typecast(pi, 'uint64'), 'double') == pi, 'aller-retour');
assert(typecast(int64(-2), 'uint64') == M - 1, 'complement a deux');
assert(isequal(typecast(uint64(2)^63 + 1, 'uint8'), uint8([1 0 0 0 0 0 0 128])) && ...
       typecast(uint8([1 0 0 0 0 0 0 128]), 'uint64') == uint64(2)^63 + 1, 'octets de 2^63 + 1');
assert(isequal(typecast(M, 'uint8'), uint8(255 * ones(1, 8))), 'intmax uint64');
assert(isequal(typecast(grand, 'uint32'), uint32([4294967295 2147483647])), 'int64 vers uint32');
assert(strcmp(sprintf('%d', typecast(uint8(1:8), 'int64')), '578437695752307201'), ...
       'uint8 vers int64');
assert(isequal(size(typecast(uint64([1; 2]), 'uint32')), [4 1]), 'une colonne reste colonne');
assert(typecast(int16(-1), 'uint16') == 65535 && ...
       isequal(typecast(uint32([1 255 256]), 'uint8'), uint8([1 0 0 0 255 0 0 0 0 1 0 0])), ...
       'exemples MathWorks');
% Les deux-points : une plage dont un operande est entier est de sa
% classe, et exacte (verifie contre range() de Python) ; la variable d'une
% boucle for garde la classe de la plage.
r = int64(2)^60 : int64(2)^60 + 5;
assert(numel(r) == 6 && isa(r, 'int64') && r(6) - r(1) == 5 && r(2) ~= r(1) && ...
       strcmp(sprintf('%d', r(end)), '1152921504606846981'), 'plage int64 exacte');
assert(numel(grand-2:grand) == 3 && numel(colon(int64(2)^60, 2, int64(2)^60 + 5)) == 3, ...
       'plage au bord, colon');
assert(isequal(uint8(5):-1:1, uint8([5 4 3 2 1])) && isequal(size(int64(5):int64(1)), [1 0]), ...
       'pas negatif, plage vide');
assert(isequal(int8(120):200, int8(120:127)), 'borne saturee dans la classe');
nTours = 0;
for k = int64(2)^60 : int64(2)^60 + 3
    nTours = nTours + 1;
end
assert(nTours == 4 && isa(k, 'int64') && strcmp(sprintf('%d', k), '1152921504606846979'), ...
       'boucle sur une plage int64');
for k = int8(1):int8(2)
end
assert(isa(k, 'int8'), 'la variable de boucle garde sa classe');
for k = single(1):2
end
assert(isa(k, 'single'), 'boucle single');
% Un element tire d'un tableau int64 garde sa valeur exacte : boucle sur un
% tableau, num2cell, parfor.
r = int64(2)^60 + int64([1 2 3]);
texte = '';
for e = r
    texte = [texte sprintf('%d ', e)]; %#ok<AGROW>
end
assert(strcmp(texte, '1152921504606846977 1152921504606846978 1152921504606846979 '), ...
       'for e = x sur un tableau int64');
morceaux = num2cell(r);
assert(morceaux{3} - morceaux{1} == 2, 'num2cell exact');
somme = int64(0);
parfor q = 1:3
    somme = somme + r(q);
end
assert(strcmp(sprintf('%d', somme), '3458764513820540934'), 'parfor exact');
% Un pas double au-dela de intmax('int64') dans une plage uint64, un pas
% infini (verifie contre range() de Python).
assert(isequal(uint64(0):1e19:M, [uint64(0) uint64(1e19)]) && ...
       isequal(M:-1e19:uint64(0), [M M - uint64(1e19)]), 'pas double au-dela de 2^63');
assert(isequal(uint64(0):Inf:M, uint64(0)) && numel(int64(-9e18):Inf:int64(9e18)) == 1, ...
       'pas infini : le seul debut');
nTours = 0;
for k = uint64(0):1e19:M
    nTours = nTours + 1;
end
assert(nTours == 2, 'boucle a pas double au-dela de 2^63');
% Une boucle single ne construit pas sa plage, et ses valeurs sont celles
% de la plage construite.
valeurs = [];
for k = single(0.1):single(0.1):single(0.3)
    valeurs(end + 1) = k; %#ok<AGROW>
end
assert(isequal(single(valeurs), single(0.1):single(0.1):single(0.3)), 'boucle single');
leve = false;
try
    int64(0):grand; %#ok<VUNUS>
catch err
    leve = strcmp(err.identifier, 'MATLAB:array:SizeLimitExceeded');
end
assert(leve, 'plage trop longue');
% diff : la soustraction de MATLAB, dans la classe de l'entree.
assert(diff([grand-5 grand]) == 5 && isa(diff([grand-5 grand]), 'int64'), 'diff int64');
assert(diff(int8([-100 100])) == 127 && diff(uint8([5 3])) == 0, 'diff sature');
assert(isequal(diff(int16([1 4 9 16]), 2), int16([2 2])) && isa(diff(single([1 3])), 'single'), ...
       'diff d''ordre 2, single');

disp('numerique : toutes les verifications passent');

function [valeur, arret, sens] = evenementSol(t, y)
%EVENEMENTSOL La balle touche le sol quand sa hauteur s'annule en
%   descendant.
    valeur = y(1);
    arret = 1;
    sens = -1;
end

function [valeur, arret, sens] = evenementZero(t, y)
    valeur = y(1);
    arret = 0;
    sens = 0;
end

function [valeur, arret, sens] = evenementMontant(t, y)
    valeur = y(1);
    arret = 0;
    sens = 1;
end

function [valeur, arret, sens] = evenementSeuil(t, y)
    valeur = y(1) - 0.5;
    arret = 1;
    sens = 0;
end

function id = identifiantErreur(f)
%IDENTIFIANTERREUR L'identifiant de l'erreur que leve F, '' s'il n'en leve pas.
    id = '';
    try
        f();
    catch err
        id = err.identifier;
    end
end
