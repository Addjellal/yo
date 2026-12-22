% Les expressions sur des scalaires se calculent sans fabriquer de valeurs
% (Interpreteur::reelDirect), et « return », « break » et « continue »
% remontent sans exception. Rien ne doit s'en voir : ni un type, ni un
% message, ni l'ordre des choses.

% --- le résultat et sa classe
a = 3;
b = -2;
assert(a ^ 2 + b / 4 - 1 == 7.5);
assert(isreal(b ^ 2) && b ^ 2 == 4);
d = b ^ 0.5;
assert(~isreal(d) && abs(d ^ 2 - b) < 1e-15);
r = a == 3;
assert(islogical(r) && r);
assert(islogical(~a) && ~a == false);
t = true;
assert(isa(t + t, 'double') && t + t == 2);
assert(isa(t * 1, 'double') && isa(-t, 'double') && -t == -1);
h = -0;
assert(1 / h == -Inf);
u = int8(100);
v = u + 100;
assert(isa(v, 'int8') && v == 127);
s = single(0.1);
assert(isa(s * a, 'single'));
c = 'a';
assert(c + 1 == 98 && isa(c + 1, 'double'));
z = 2 + 3i;
assert(z * z == -5 + 12i);
S = sparse([1 0 2]);
assert(full(S(3)) == 2);
assert(isnan(0 / 0) && 1 / 0 == Inf && ~(NaN == NaN) && NaN ~= NaN);

% --- les éléments d'un tableau
v = 1:5;
v(2) = v(1) + v(end);
assert(isequal(v, [1 6 3 4 5]));
w = v;
w(1) = 100;
assert(v(1) == 1 && w(1) == 100, 'ecrire dans une copie ne change pas l''original');
M = magic(3);
M(2, 3) = M(1, 1) * 2;
assert(M(2, 3) == 16 && M(8) == 16);
P = reshape(1:8, 2, 2, 2);
assert(P(2, 3) == 6, 'la seconde dimension parcourt les pages');
L = [true false];
assert(islogical(L(1)));
k = int8([1 2 3]);
k(2) = 5;
assert(isa(k, 'int8') && k(2) == 5);
v(8) = 2;
assert(numel(v) == 8 && v(7) == 0);
q = 0;
q(3) = 1;
assert(isequal(q, [0 0 1]));
f = @(x) x * 2 + a;
assert(f(2) == 7);
x = struct('y', 3);
x.y(2) = 5;
assert(x.y(2) == 5);
e = [];
e(1) = 4;
assert(e == 4);

% --- les refus, avec leurs messages
refuse(@() v(9), 'exceeds');
refuse(@() v(0), 'positive integers');
refuse(@() v(1.5), 'positive integers');
refuse(@() M(4, 1), 'exceeds');
refuse(@() inconnue_ + 1, 'inconnue_');
try
    v(0) = 1;
    error('test:manque', 'v(0) = 1 doit etre refuse');
catch err
    assert(contains(err.message, 'positive integers'), err.message);
end

% --- if, while, et leurs opérandes
n = 0;
if NaN
    n = 1;
end
if a > 2 && b < 0 || inconnue_
    n = n + 2;
end
if a > 5 && inconnue_
    n = 100;
end
if [1 1 0]
    n = 100;
end
if []
    n = 100;
end
assert(n == 2);
k = 0;
while true
    k = k + 1;
    if k > 4
        break
    end
    if k < 3
        continue
    end
    k = k + 1;
end
assert(k == 5);
n = 0;
do_ = 0;
while do_ < 3, do_ = do_ + 1; for i = 1:3, if i == 2, break, end, n = n + 1; end, end
assert(n == 3 && i == 2);
for i = single(1):3
    assert(isa(i, 'single'));
end
for i = int8(1):int8(3)
    assert(isa(i, 'int8'));
end
for i = 1:3
    i = i * 10; %#ok<FXSET>
end
assert(i == 30);

% --- return, à travers les blocs qui le contiennent
assert(somme() == 6);
assert(dansEssai(5) == 1 && dansEssai(-5) == 2);
assert(dansAttrape() == 3);
assert(dansChoix(2) == 20 && dansChoix(9) == -1);
assert(isequal(protege(true), [1 1]) && isequal(protege(false), [2 1]));
assert(parEval() == 1, 'un return passe a eval arrete la fonction');
n = 0;
for i = 1:5
    if i == 3
        eval('break');
    end
    n = n + 1;
end
assert(n == 2, 'un break passe a eval sort de la boucle');
n = 0;
for i = 1:5
    if i == 3
        eval('continue');
    end
    n = n + 1;
end
assert(n == 4, 'un continue passe a eval passe au tour suivant');
[compteur, lire] = partagee();
compteur(); compteur();
assert(lire() == 2, 'une fonction imbriquee ecrit la variable de son parent');
global gCalculDirect
gCalculDirect = 1;
gCalculDirect = gCalculDirect + 1;
incrementerGlobale();
assert(gCalculDirect == 3);
clear global gCalculDirect
assert(persistante() == 1 && persistante() == 2 && persistante() == 3);
disp('calcul direct : ok');

function refuse(f, morceau)
    try
        f();
    catch err
        assert(contains(err.message, morceau), err.message);
        return
    end
    error('test:manque', 'refus attendu : %s', morceau);
end

function r = somme()
    r = 0;
    for i = 1:10
        if i == 4, return, end
        for j = 1:3
            if j == 2, break, end
            r = r + i;
        end
    end
end

function r = dansEssai(x)
    r = 0;
    try
        if x > 0, r = 1; return, end
        r = 2;
    catch
    end
end

function r = dansAttrape()
    r = 0; %#ok<NASGU>
    while true
        try
            error('test:x', 'x');
        catch
            r = 3;
            return
        end
    end
end

function r = dansChoix(x)
    r = -1;
    while true
        switch x
            case {1, 2}
                r = x * 10;
                return
            otherwise
                break
        end
    end
end

function r = protege(oui)
    r = [0 0];
    fini = onCleanup(@() 0); %#ok<NASGU>
    for k = 1
        if oui
            r = [1 1];
            return
        end
    end
    r = [2 1];
end

function r = parEval()
    r = 1;
    eval('return');
    r = 2;
end

function [f, g] = partagee()
    n = 0;
    f = @ajouter;
    g = @lire;
    function ajouter()
        n = n + 1;
    end
    function r = lire()
        r = n;
    end
end

function incrementerGlobale()
    global gCalculDirect
    gCalculDirect = gCalculDirect + 1;
end

function r = persistante()
    persistent n
    if isempty(n), n = 0; end
    n = n + 1;
    r = n;
end
