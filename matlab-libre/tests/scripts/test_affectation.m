% L'affectation indexée : le tableau garde sa classe, et ce qu'on y écrit
% s'y convertit. « MATLAB converts the data type of the new values to match
% the data type of the existing array » (page « Indexed Assignment »).
A = int16([1 2; 3 4]);
A(1, 1) = 2.8;                      % l'exemple de la page
assert(isa(A, 'int16') && isequal(A, int16([3 2; 3 4])) && A(1, 1) == 3);

k = int8([1 2 3]);
k(2) = 200;
k(3) = int16(-300);
k(end + 1) = single(1.5);
assert(isa(k, 'int8') && isequal(double(k), [1 127 -128 2]));
k(:) = pi;
assert(isequal(double(k), [3 3 3 3]));

s = single([1 2]);
s(1) = 0.1;
s(4) = int8(7);
assert(isa(s, 'single') && isequal(double(s), [double(single(0.1)) 2 0 7]));

L = [true false false];
L(2) = 5;
assert(islogical(L) && isequal(L, [true true false]) && L(2) == 1);
masque = false(2, 3);
masque(2, :) = [0 1 2];
assert(islogical(masque) && isequal(masque, logical([0 0 0; 0 1 1])));

d = [1 2 3];
d(1) = int8(5);
d(2) = single(0.1);
d(3) = true;
d(4) = 'a';
d(5) = "2.5";
assert(isa(d, 'double') && isequal(d, [5 double(single(0.1)) 1 97 2.5]));
d(2) = sym(4);
assert(isa(d, 'double') && d(2) == 4);
c = 'abc';
c(2) = 90;
c(3) = "Y";
assert(ischar(c) && strcmp(c, 'aZY'));

% les entiers de 64 bits, exacts
g = int64([1 2 3]);
g(1) = 1e20;
g(2) = 2.6;
assert(g(1) == intmax('int64') && g(2) == 3);
d = [1 2];
d(2) = int64(7);
assert(isa(d, 'double') && isequal(d, [1 7]));

% dans un champ, dans une cellule, et sur une matrice qui grandit
t.a = uint8([1 2]);
t.a(2) = -3;
t.a(3) = 3.5;
assert(isa(t.a, 'uint8') && isequal(double(t.a), [1 0 4]));
v = {single(1)};
v{1}(2) = 0.1;
assert(isa(v{1}, 'single') && v{1}(2) == single(0.1));
M = [1 2; 3 4];
M(:, 3) = int8([5; 6]);
assert(isa(M, 'double') && isequal(M, [1 2 5; 3 4 6]));

% un tableau vide prend la classe de ce qu'on y met
e = [];
e(3) = int8(5);
assert(isa(e, 'int8') && isequal(double(e), [0 0 5]));
e = logical([]);
e(2) = 3;
assert(islogical(e) && isequal(e, [false true]));

% ce qui ne se convertit pas est refusé, et le tableau reste entier
refuse(@(x) ecrire(x, 1, {3}), [1 2], 'MATLAB:invalidConversion');
refuse(@(x) ecrire(x, 1, struct('a', 1)), [1 2], 'MATLAB:invalidConversion');
refuse(@(x) ecrire(x, 1, @sin), int8([1 2]), 'MATLAB:invalidConversion');
refuse(@(x) ecrire(x, 1, NaN), [true false], 'MATLAB:nologicalnan');
refuse(@(x) ecrire(x, 1, 1i), [true false], 'MATLAB:nologicalcomplex');
refuse(@(x) logical(x), NaN, 'MATLAB:nologicalnan');

% moins d'indices que de dimensions : le dernier parcourt celles qui restent,
% à l'écriture comme à la lecture (« A(2,5), A(2,2,2), and A(10) all return
% the same element », page « Detailed Rules About Array Indexing »)
N = zeros(2, 3, 2);
N(2, 5) = 7;
assert(isequal(size(N), [2 3 2]) && N(2, 2, 2) == 7 && N(10) == 7 && nnz(N) == 1);
N(:, 4) = [8; 9];
assert(isequal(size(N), [2 3 2]) && isequal(N(:, 1, 2), [8; 9]));
N(1, :) = 1;
assert(isequal(size(N), [2 3 2]) && sum(N(1, :)) == 6);
refuse(@(x) ecrire2(x, 1, 7, 5), N, 'MATLAB:resizeMatrix');

% creux et plein : chacun garde son rangement
S = sparse([1 0 2]);
S(2) = 7;
S(1) = int8(3);
S(3) = sparse(0);
assert(issparse(S) && isa(S, 'double') && isequal(full(S), [3 7 0]) && nnz(S) == 2);
P = zeros(2, 3);
P(1, :) = sparse([1 0 2]);
assert(~issparse(P) && isequal(P, [1 0 2; 0 0 0]));
Q = [1 2; 3 4];
assert(isequal(Q(sparse([1 0; 0 1]) > 0), [1; 4]));
Q(sparse([1 0; 0 1]) > 0) = 9;
assert(isequal(Q, [9 2; 3 9]));

% un tableau de poignees se prepare avec gobjects, non avec zeros
figure('Visible', 'off');
courbe = plot(1:3);
refuse(@(x) ecrire(x, 1, courbe), zeros(1, 2), 'MATLAB:invalidConversion');
H = gobjects(1, 2);
H(1) = courbe;
assert(isequal(H(1), courbe) && isgraphics(H(1)) && ~isgraphics(H(2)));
assert(strcmp(class(H), 'matlab.graphics.Graphics') && isequal(isgraphics(H), [true false]));
assert(strcmp(class(H(2)), 'matlab.graphics.GraphicsPlaceholder'));
H(2) = title('essai');
assert(strcmp(get(H(2), 'Type'), 'text') && strcmp(get(H(1), 'Type'), 'line'));
set(H, 'Color', 'r');
assert(isequal(get(courbe, 'Color'), [1 0 0]));
hold on
H(2) = plot(4:6);                       % tous de la meme sorte
assert(strcmp(class(H), class(courbe)));
H(4) = gcf;                             % une autre sorte, et une case sautee
assert(isequal(isgraphics(H), [true true false true]) && isequal(H(4), gcf));
H(1) = gcf;                             % rien de la courbe ne reste
assert(isequal(H(1), gcf) && isequal(H(1), H(4)));
assert(isequal(size(gobjects(2)), [2 2]) && isequal(size(gobjects([2 3 4])), [2 3 4]));
assert(isequal(size(gobjects), [1 1]) && isequal(size(gobjects(-1, 2)), [0 2]));
montre = evalc('disp(gobjects(2, 1))');
assert(contains(montre, sprintf('GraphicsPlaceholder array:\n\n  GraphicsPlaceholder\n')));
assert(contains(evalc('G = gobjects(0)'), 'empty GraphicsPlaceholder array.'));
G = gobjects(0);
G(end + 1) = plot(1:2);
G(end + 1) = xlabel('x');
assert(numel(G) == 2 && strcmp(get(G(2), 'Type'), 'text'));
close all

% des fonctions qui comptaient sur l'ancienne regle
assert(isa(padarray(true(2), [1 1]), 'logical') && isa(padarray(uint8(1), [1 1]), 'uint8'));

disp('affectation indexee : ok');

function x = ecrire(x, k, v)
    x(k) = v;
end

function x = ecrire2(x, i, j, v)
    x(i, j) = v;
end

function refuse(f, x, identifiant)
    try
        f(x);
    catch erreur
        assert(strcmp(erreur.identifier, identifiant), ...
               sprintf('%s au lieu de %s', erreur.identifier, identifiant));
        return
    end
    error('test:pasDeRefus', 'l''affectation aurait du etre refusee (%s)', identifiant);
end
