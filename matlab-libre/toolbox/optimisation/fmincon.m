function [x, fval, exitflag, output, lambda, grad, hessian] = fmincon(fun, x0, A, b, Aeq, beq, lb, ub, nonlcon, options)
%FMINCON Minimum d'une fonction de plusieurs variables, sous contraintes.
%   X = FMINCON(F,X0,A,B) part de X0 et cherche un minimum local de F sous
%   A*x <= B. X0 est un scalaire, un vecteur ou une matrice ; F le reçoit,
%   et X se rend, sous cette forme.
%   X = FMINCON(F,X0,A,B,AEQ,BEQ,LB,UB) ajoute AEQ*x = BEQ et LB <= x <= UB.
%   X = FMINCON(F,X0,A,B,AEQ,BEQ,LB,UB,NONLCON) ajoute les contraintes
%   [C,CEQ] = NONLCON(X), C <= 0 et CEQ = 0. Ce qui ne sert pas se laisse [].
%   X = FMINCON(...,OPTIONS) prend les réglages d'OPTIMOPTIONS ou d'OPTIMSET :
%   OptimalityTolerance (1e-6), ConstraintTolerance (1e-6), StepTolerance
%   (1e-10), MaxIterations (1000), SpecifyObjectiveGradient et
%   SpecifyConstraintGradient, OutputFcn, et Display, dont 'iter' montre
%   chaque tour.
%   X = FMINCON(PROBLEME) lit une structure à champs objective, x0, Aineq,
%   bineq, Aeq, beq, lb, ub, nonlcon, solver et options.
%
%   [X,FVAL,EXITFLAG,OUTPUT] = FMINCON(...) rend aussi la valeur atteinte et
%   ce qui a arrêté la recherche :
%       1   un minimum : l'ordre un est sous la tolérance
%       2   le pas est devenu trop petit, les contraintes respectées
%       0   trop de tours, ou d'évaluations
%      -1   OutputFcn l'a demandé
%      -2   aucun point ne respecte les contraintes
%      -3   F descend sans limite
%   [...,LAMBDA,GRAD,HESSIAN] = FMINCON(...) rend les multiplicateurs de
%   Lagrange, le gradient de F et l'approximation du hessien du lagrangien.
%
%   L'algorithme est toujours la programmation quadratique successive
%   ('sqp'), quelle que soit l'option Algorithm. Les bornes sont respectées
%   par tous les points où F est évaluée.
%
%   Exemple :
%      % La fonction de Rosenbrock dans le disque unité.
%      f = @(x) 100 * (x(2) - x(1)^2)^2 + (1 - x(1))^2;
%      disque = @(x) deal(x(1)^2 + x(2)^2 - 1, []);
%      [x, fval] = fmincon(f, [0 0], [], [], [], [], [], [], disque);
%      round(x, 4)                   % 0.7864 0.6177
%      round(fval, 4)                % 0.0457
%
%   Voir aussi FMINUNC, FMINSEARCH, LINPROG, QUADPROG, CONEPROG,
%   FMINIMAX, OPTIMOPTIONS.
    if nargin == 1 && isstruct(fun)
        p = fun;
        for nom = {'objective', 'x0', 'solver', 'options'}
            if ~isfield(p, nom{1})
                error('optim:fmincon:InvalidProblem', ...
                      'The problem structure of FMINCON must have the field ''%s''.', nom{1});
            end
        end
        fun = p.objective;
        x0 = p.x0;
        options = p.options;
        C = contraintes();
        champs = {'A', 'Aineq'; 'b', 'bineq'; 'Aeq', 'Aeq'; 'beq', 'beq'; 'lb', 'lb'; ...
                  'ub', 'ub'; 'nonlcon', 'nonlcon'};
        for k = 1:size(champs, 1)
            if isfield(p, champs{k, 2})
                C.(champs{k, 1}) = p.(champs{k, 2});
            end
        end
    else
        if nargin < 4
            error('optim:fmincon:NotEnoughInputs', ...
                  'FMINCON requires at least four input arguments.');
        end
        C = contraintes();
        C.A = A;
        C.b = b;
        if nargin > 4, C.Aeq = Aeq; end
        if nargin > 5, C.beq = beq; end
        if nargin > 6, C.lb = lb; end
        if nargin > 7, C.ub = ub; end
        if nargin > 8, C.nonlcon = nonlcon; end
        if nargin < 10, options = []; end
    end
    C.nonlcon = enPoignee(C.nonlcon);
    [x, fval, exitflag, output, lambda, grad, hessian] = ...
        matlibre_sqp(enPoignee(fun), x0, C, options);
end

function C = contraintes()
    C = struct('A', [], 'b', [], 'Aeq', [], 'beq', [], 'lb', [], 'ub', [], 'nonlcon', []);
end

function f = enPoignee(f)
    if ischar(f) || isstring(f)
        f = str2func(char(f));
    end
end
