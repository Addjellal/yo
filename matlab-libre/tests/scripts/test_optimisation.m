% test_optimisation.m — fzero, fminbnd, fminsearch, fsolve, fminunc,
% fmincon : resultats, sorties, options.
%
% Valeurs des pages fzero, fminbnd, fminsearch, fsolve et fmincon de
% MathWorks ; probleme 71 de Hock et Schittkowski.
disp('--- optimisation ---');

%% fzero : les comptes de la page
[x, fx, drapeau, compte] = fzero(@(x) exp(-exp(-x)) - x, [0 1]);
assert(abs(x - 0.567143290409784) < 1e-12 && abs(fx) < 1e-14 && drapeau == 1);
assert(isequal(fieldnames(compte).', {'intervaliterations', 'iterations', 'funcCount', ...
                                      'algorithm', 'message'}));
assert(compte.iterations == 5 && compte.funcCount == 7 && compte.intervaliterations == 0);
assert(strcmp(compte.algorithm, 'bisection, interpolation') && ...
       strcmp(compte.message, 'Zero found in the interval [0, 1]'));
[~, ~, ~, compte] = fzero(@(x) cosh(x) - 2 * sinh(x), [-1 1]);
assert(compte.iterations == 7 && compte.funcCount == 9);
[x, ~, drapeau, compte] = fzero(@sin, 3);
assert(abs(x - pi) < 1e-14 && drapeau == 1 && compte.intervaliterations > 0);
discret = optimset('Display', 'off');
[~, ~, drapeau] = fzero(@tan, [1 2], discret);
assert(drapeau == -5, 'un pole n''est pas une racine');
[x, fx, drapeau] = fzero(@(x) 1 + exp(-x ^ 2), 1, discret);
assert(isnan(x) && isnan(fx) && drapeau == -6, 'pas de changement de signe');
[~, ~, drapeau] = fzero(@(x) sqrt(x - 1) + 1, 2, discret);
assert(drapeau == -4, 'une valeur complexe');
assert(strcmp(refus(@() fzero(@(x) x ^ 2 + 1, [0 1])), 'MATLAB:fzero:ValuesAtEndPtsSameSign'));
probleme = struct('objective', @cos, 'x0', [1 2], 'solver', 'fzero', 'options', discret);
assert(abs(fzero(probleme) - pi / 2) < 1e-14);
grossier = fzero(@(x) x ^ 3 - 2, [0 3], optimset('TolX', 0.1));
assert(abs(grossier - 2 ^ (1 / 3)) < 0.2 && abs(grossier - 2 ^ (1 / 3)) > 1e-12);

%% fminbnd
[x, fx, drapeau, compte] = fminbnd(@sin, 0, 2 * pi);
assert(abs(x - 4.71242) < 1e-4 && abs(fx + 1) < 1e-8 && drapeau == 1);
assert(compte.iterations == 8 && compte.funcCount == 9 && ...
       strcmp(compte.algorithm, 'golden section search, parabolic interpolation'));
[x, fx, drapeau] = fminbnd(@sin, 5, 2, discret);
assert(isempty(x) && isempty(fx) && drapeau == -2);
[~, ~, drapeau, compte] = fminbnd(@(x) (x - 3) ^ 4, 0, 10, optimset(discret, 'MaxIter', 3));
assert(drapeau == 0 && compte.iterations == 3);

%% fminsearch
rosenbrock = @(x) 100 * (x(2) - x(1) ^ 2) ^ 2 + (1 - x(1)) ^ 2;
[x, fx, drapeau, compte] = fminsearch(rosenbrock, [-1.2; 1]);
assert(isequal(size(x), [2 1]) && norm(x - 1) < 1e-4 && fx < 1e-8 && drapeau == 1);
assert(strcmp(compte.algorithm, 'Nelder-Mead simplex direct search') && compte.funcCount < 200);
[~, ~, drapeau] = fminsearch(rosenbrock, [-1.2 1], optimset(discret, 'MaxFunEvals', 20));
assert(drapeau == 0);
arret = optimset('Display', 'off', 'OutputFcn', @(x, v, etat) v.iteration >= 4);
[~, ~, drapeau, compte] = fminsearch(rosenbrock, [-1.2 1], arret);
assert(drapeau == -1 && compte.iterations == 4);
suivi = evalc('fminsearch(rosenbrock, [-1.2 1], optimset(''Display'', ''iter''));');
assert(contains(suivi, 'Func-count') && contains(suivi, 'contract inside'));

%% optimset et optimget
o = optimset('tolx', 1e-3, 'MaxFun', 7);
assert(o.TolX == 1e-3 && o.MaxFunEvals == 7);
o = optimset(o, 'TolX', 1e-5);
assert(o.TolX == 1e-5 && o.MaxFunEvals == 7 && optimget(o, 'tolx') == 1e-5);
o = optimset(o, optimset('MaxIter', 9));
assert(o.MaxIter == 9 && o.TolX == 1e-5 && optimget(o, 'TolFun', 3) == 3);
o = optimset('fminsearch');
assert(o.TolX == 1e-4 && strcmp(o.MaxIter, '200*numberofvariables'));
fminsearch(rosenbrock, [-1.2 1], o);

%% fsolve
systeme = @(x) [exp(-exp(-(x(1) + x(2)))) - x(2) * (1 + x(1) ^ 2); ...
                x(1) * cos(x(2)) + x(2) * sin(x(1)) - 0.5];
[x, fx, drapeau, compte, J] = fsolve(systeme, [0 0]);
assert(norm(x - [0.3532 0.6061]) < 1e-4 && norm(fx) < 1e-10 && drapeau == 1);
assert(isequal(size(J), [2 2]) && compte.iterations < 10 && compte.firstorderopt < 1e-6);
o = optimoptions('fsolve', 'SpecifyObjectiveGradient', true, 'Display', 'off');
[x, ~, drapeau, compte] = fsolve(@(x) deal(x ^ 2 - 2, 2 * x), 1, o);
assert(abs(x - sqrt(2)) < 1e-12 && drapeau == 1 && compte.funcCount <= compte.iterations + 1);
[~, ~, drapeau] = fsolve(@(x) x ^ 2 + 1, 1);
assert(drapeau == -2);

%% fminunc
[x, fx, drapeau, compte, g, H] = fminunc(@(x) 3 * x(1) ^ 2 + 2 * x(1) * x(2) + x(2) ^ 2 - ...
                                         4 * x(1) + 5 * x(2), [1 1]);
assert(norm(x - [2.25 -4.75]) < 1e-6 && abs(fx + 16.375) < 1e-10 && drapeau == 1);
assert(norm(g) < 1e-5 && norm(H - [6 2; 2 2]) < 0.05 && strcmp(compte.algorithm, 'quasi-newton'));
assert(norm(fminunc(rosenbrock, [-1.2 1]) - 1) < 1e-5);

%% fmincon : les exemples de la page
x = fmincon(rosenbrock, [-1 2], [1 2], 1);
assert(norm(x - [0.5022 0.2489]) < 1e-4);
x = fmincon(rosenbrock, [0.5 0], [1 2], 1, [2 1], 1);
assert(norm(x - [0.4149 0.1701]) < 1e-4 && abs(2 * x(1) + x(2) - 1) < 1e-10);
[x, fx, ~, ~, lambda] = fmincon(@(x) 1 + x(1) / (1 + x(2)) - 3 * x(1) * x(2) + ...
                                x(2) * (1 + x(1)), [0.5 1], [], [], [], [], [0 0], [1 2]);
assert(norm(x - [1 2]) < 1e-8 && abs(fx + 2 / 3) < 1e-8);
assert(all(lambda.upper > 0) && isequal(lambda.lower, [0; 0]) && isempty(lambda.ineqnonlin));
cercle = @(x) deal((x(1) - 1 / 3) ^ 2 + (x(2) - 1 / 3) ^ 2 - (1 / 3) ^ 2, []);
x = fmincon(rosenbrock, [1/4 1/4], [], [], [], [], [0 0.2], [0.5 0.8], cercle);
assert(norm(x - [0.5 0.25]) < 1e-4);
disque = @(x) deal(x(1) ^ 2 + x(2) ^ 2 - 1, []);
[x, fx, drapeau, compte, lambda, g, H] = fmincon(rosenbrock, [0 0], [], [], [], [], [], [], disque);
assert(norm(x - [0.7864 0.6177]) < 1e-4 && abs(fx - 0.0457) < 1e-4 && drapeau == 1);
assert(abs(lambda.ineqnonlin - 0.1215) < 1e-4 && norm(g - [-0.1911; -0.1501]) < 1e-4);
assert(norm(H - [497.2 -314.6; -314.6 200.2]) < 1 && compte.constrviolation < 1e-6);
% Le probleme 71 : bornes, inegalite, egalite, et leurs multiplicateurs.
critere = @(x) x(1) * x(4) * (x(1) + x(2) + x(3)) + x(3);
contraintes = @(x) deal(25 - prod(x), sum(x .^ 2) - 40);
[x, fx, drapeau, ~, lambda] = fmincon(critere, [1; 5; 5; 1], [], [], [], [], ones(4, 1), ...
                                      5 * ones(4, 1), contraintes);
assert(norm(x - [1; 4.742994; 3.8211503; 1.3794082]) < 1e-4 && abs(fx - 17.0140173) < 1e-6);
assert(drapeau == 1 && abs(lambda.lower(1) - 1.0879) < 1e-3 && ...
       abs(lambda.ineqnonlin - 0.5523) < 1e-3 && abs(lambda.eqnonlin - 0.1615) < 1e-3);
% La structure de probleme, et les gradients que donne l'utilisateur.
avecGradient = @(x) deal(sum((x - 3) .^ 2), 2 * (x - 3));
probleme = struct('objective', avecGradient, 'x0', [0; 0], 'Aineq', [1 1], 'bineq', 2, ...
                  'solver', 'fmincon', 'options', ...
                  optimoptions('fmincon', 'SpecifyObjectiveGradient', true));
[x, ~, ~, compte, lambda] = fmincon(probleme);
assert(norm(x - 1) < 1e-8 && abs(lambda.ineqlin - 4) < 1e-6 && compte.funcCount < 12);
% Partir d'un point ou la contrainte n'est pas derivable.
cone = @(x) deal(norm(x(1:2)) - x(3), []);
[x, fx, drapeau] = fmincon(@(x) x(3), [0; 0; 0], [], [], [1 0 0], 1, [], [], cone);
assert(norm(x - [1; 0; 1]) < 1e-5 && abs(fx - 1) < 1e-8 && drapeau > 0);
% Des contraintes redondantes, ou contradictoires.
x = fmincon(@(x) sum(x .^ 2), [3; 3], [-1 -1; -1 -1; -2 -2], [-2; -2; -4], [1 -1; 2 -2], [0; 0]);
assert(norm(x - 1) < 1e-8);
[~, ~, drapeau] = fmincon(@(x) x, 0, [1; -1], [-1; -1]);
assert(drapeau == -2);
[~, ~, drapeau] = fmincon(@(x) x, 0, [], []);
assert(drapeau == -3, 'sans limite');
assert(strcmp(refus(@() fmincon(@(x) x, 0, [], [], [], [], 2, 1)), ...
              'optim:fmincon:InconsistentBounds'));

%% le programme quadratique : ses conditions d'optimalite, au hasard
rng(1);
for essai = 1:60
    n = randi(6);
    M = randn(n);
    H = M * M.' + 0.1 * eye(n);
    f = 3 * randn(n, 1);
    m = randi([0 8]);
    A = randn(m, n);
    b = A * ones(n, 1) + rand(m, 1);
    Aeq = randn(randi([0 max(0, n - 1)]), n);
    beq = Aeq * ones(n, 1);
    [x, li, le, ok] = matlibre_qp_dual(H, f, A, b, Aeq, beq);
    assert(ok);
    r = [H * x + f + A.' * li + Aeq.' * le; max(A * x - b, 0); Aeq * x - beq; min(li, 0); ...
         li .* (A * x - b)];
    assert(norm(r, Inf) < 1e-7);
end

%% une seule sortie dans une liste d'arguments, entre crochets, en cellule
assert(isequal(size([fzero(@cos, [1 2]), fminbnd(@cos, 3, 4)]), [1 2]));
assert(abs(round(fzero(@cos, [1 2]), 4) - 1.5708) < 1e-12);
assert(isequal(size({fminsearch(@(x) x ^ 2, 1), fsolve(@(x) x - 1, 0)}), [1 2]));
poignee = @fzero;
assert(isequal(size([poignee(@cos, [1 2]), 1]), [1 2]));

%% reglages et arguments refuses
o = optimset(@fminsearch);
assert(o.TolX == 1e-4 && strcmp(o.MaxFunEvals, '200*numberofvariables'));
lent = optimoptions('fsolve', 'MaxFunctionEvaluations', 5, 'Display', 'off');
[~, ~, drapeau, compte] = fsolve(@(x) atan(x - 3) + 2 * atan(x - 30), [0 0], lent);
assert(drapeau == 0 && compte.funcCount < 20);
o = optimoptions('fsolve', 'SpecifyObjectiveGradient', true, 'Display', 'off');
assert(strcmp(refus(@() fsolve(@(x) deal([x(1) - 1; x(2) - 2], [1 0]), [0 0], o)), ...
              'optim:fsolve:InvalidJacobian'));
x = fsolve(@(x) deal([x(1) - 1; x(2) - 2], speye(2)), [0 0], o);
assert(norm(x - [1 2]) < 1e-9, 'un jacobien creux');
assert(strcmp(refus(@() fmincon(@(x) sum(x .^ 2), [1; 1; 1], [1 4; 2 5; 3 6], [1; 2])), ...
              'optim:fmincon:DimensionMismatch'), 'A transposee');

%% les fonctions qui s'en servent
% trente ans de mensualites : l'ecart deborde pres de -1
taux = irr([-100000, 600 * ones(1, 360)]);
assert(abs(sum(600 ./ (1 + taux) .^ (1:360)) - 100000) < 1e-4);
assert(isempty(vpasolve(sym('x') ^ 2 + 1, sym('x'), 1)), 'aucune racine reelle');
assert(isempty(evalc('linprog([-1; -2; -1], [1 1 1; 1 0 2], [4; 5], [], [], [0; 0; 0]);')));
rng(2);
tirages = createOptimProblem('fminunc', 'objective', @(x) x * log(x), 'x0', 1);
x = run(MultiStart('Display', 'off'), tirages, 8);
assert(abs(x - exp(-1)) < 1e-4, 'un depart hors du domaine ne compte pas');
% le cercle ou la droite : un depart sans issue ne donne pas la reponse
impossible = createOptimProblem('fmincon', 'objective', @(x) -x(1), 'x0', [0 0], ...
                                'lb', [-3 -3], 'ub', [3 3], ...
                                'nonlcon', @(x) deal((x(1) ^ 2 - 1) ^ 2 + x(1) / 2 + 0.3, []));
x = run(MultiStart('Display', 'off'), impossible, 12);
assert((x(1) ^ 2 - 1) ^ 2 + x(1) / 2 + 0.3 < 1e-5, 'la reponse respecte la contrainte');

disp('optimisation : toutes les verifications passent');

function identifiant = refus(f)
    identifiant = '';
    try
        f();
    catch err
        identifiant = err.identifier;
    end
end
