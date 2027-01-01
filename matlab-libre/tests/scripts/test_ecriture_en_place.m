% test_ecriture_en_place.m — écrire dans la variable même, sans la recopier.
%
% Une écriture à plusieurs indices dans une cellule, dans un tableau à trois
% dimensions ou au bout d'une suite d'accès se fait sur place. Ces contrôles
% disent que rien n'en paraît : les copies restent intactes, la croissance,
% les conversions et les erreurs sont celles d'avant.
disp('--- ecriture en place ---');

% Les cellules à deux indices, et leur copie qui ne bouge pas.
c = {1, 2; 3, 4};
copie = c;
c(1, :) = {9};
assert(isequal(copie, {1, 2; 3, 4}));
assert(isequal(c, {9, 9; 3, 4}));
c(:, 2) = {'a'; 'b'};
assert(isequal(c, {9, 'a'; 3, 'b'}));
c(3, 3) = {7};
assert(isequal(size(c), [3 3]) && isempty(c{3, 1}));
c{2, 2} = c;
assert(isequal(size(c{2, 2}), [3 3]) && strcmp(c{2, 2}{2, 2}, 'b'));
c(2, logical([1 0 1])) = {0};
assert(isequal(c([2 8]), {0, 0}));
r = cell(2, 2, 2);
r{2, 1, 2} = 3;
assert(r{6} == 3);

% Un tableau de structures : copies, croissance, champ nouveau.
s = struct('a', {1, 2, 3});
t = s;
s(2).a = 7;
assert(isequal([t.a], 1:3) && isequal([s.a], [1 7 3]));
s(end + 1).a = 4;
assert(numel(s) == 4);
s(2).b = 5;
assert(isempty(s(1).b) && s(2).b == 5);
s(end).a = 8;
assert(s(4).a == 8);

% Plusieurs étages, chacun partagé avec une copie.
u.t = s;
w = u;
u.t(2).a = 100;
assert(w.t(2).a == 7 && u.t(2).a == 100);
u.t(2).a(3) = 1;
assert(isequal(u.t(2).a, [100 0 1]) && w.t(2).a == 7);
k = {s, struct('x', 1)};
q = k;
k{2}.x = 5;
k{1}(1).a = -1;
assert(q{2}.x == 1 && k{2}.x == 5);
assert(q{1}(1).a == 1 && k{1}(1).a == -1);
k{2}.x(2, 2) = 3;
assert(isequal(k{2}.x, [5 0; 0 3]));
k{2}.y.z = 4;
assert(k{2}.y.z == 4);
k{3}.n = 1;
assert(k{3}.n == 1);
g = struct('l', {{1, 2}});
h = g;
g.l{2} = 'x';
assert(isequal(h.l, {1, 2}) && isequal(g.l, {1, 'x'}));
g(1).l{1} = g;
assert(isequal(g.l{1}.l, {1, 'x'}));
d = struct('p', {[1 2; 3 4], 5});
d(1).p(:, 1) = [];
assert(isequal(d(1).p, [2; 4]));
d(1).p = d;
assert(numel(d(1).p) == 2 && d(1).p(2).p == 5);

% Trois dimensions : sur place, avec croissance, avec conversion.
a = zeros(2, 3, 2);
b = a;
a(2, 3, 2) = 5;
a(1, 4) = 6;
assert(a(12) == 5 && a(1, 1, 2) == 6 && ~any(b(:)));
a(:, :, 1) = ones(2, 3);
assert(sum(a(:)) == 17);
a(3, 1, 1) = 2;
assert(isequal(size(a), [3 3 2]) && a(2, 3, 2) == 5);
i8 = zeros(2, 2, 2, 'int8');
i8(1, 1, 2) = 300;
assert(i8(1, 1, 2) == 127 && isa(i8, 'int8'));
m = int64([1 2; 3 4]);
m(2, 2) = int64(9007199254740993);
assert(m(2, 2) == int64(9007199254740993));
z = ["a" "b"; "c" "d"];
z(1, :) = ["x" "y"];
z(2, 2) = "w";
assert(isequal(z, ["x" "y"; "c" "w"]));

% Un indice qui agit ne s'évalue qu'une fois ; une carte reste partagée.
compter(0);
s2 = struct('a', {1, 2});
s2(compter()).a = 3;
assert(compter() == 2 && s2(1).a == 3);
v = containers.Map;
v('a') = 1;
st = struct('c', {v, v});
st(2).c('b') = 2;
assert(v.Count == 2);

% Les erreurs restent celles du chemin général.
x = s;
verifierErreur(@() ecrireChamp(x, 1:2), 'MATLAB:index:expected_one_output_from_expression');
verifierErreur(@() ecrireChamp(x, 0), 'MATLAB:badsubscript');
verifierErreur(@() ecrireChamp(x, 1.5), 'MATLAB:badsubscript');
verifierErreur(@() ecrireRangee({1, 2, 3}), 'MATLAB:subsassigndimmismatch');

% Le temps d'une écriture ne dépend pas de la taille : soixante-quatre fois
% plus de cases coûtaient soixante fois plus. Large, pour une machine chargée.
assert(dureeEcritures(64000) < 20 * max(dureeEcritures(1000), 2e-3));
disp('ecriture en place : ok');

function n = compter(ordre)
    persistent k
    if nargin && ordre == 0
        k = 0;
    else
        k = k + 1;
    end
    n = k;
end

function ecrireChamp(x, i)
    x(i).a = 1; %#ok<NASGU>
end

function ecrireRangee(x)
    x(1, :) = {1, 2}; %#ok<NASGU>
end

function verifierErreur(f, identifiant)
    obtenu = '';
    try
        f();
    catch e
        obtenu = e.identifier;
    end
    assert(strcmp(obtenu, identifiant), '%s au lieu de %s', obtenu, identifiant);
end

function t = dureeEcritures(n)
% La meilleure de trois : l'attente du système n'est pas celle de l'écriture.
    c = cell(n, 2);
    s = struct('a', num2cell(1:n));
    c{1, 1} = 0;
    s(1).a = 0;
    t = Inf;
    for essai = 1:3
        debut = tic;
        for k = 1:300
            c{k, 2} = k;
            c(k, :) = {k, k};
            s(k).a = k;
        end
        t = min(t, toc(debut));
    end
end
