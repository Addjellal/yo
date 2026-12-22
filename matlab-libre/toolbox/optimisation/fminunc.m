function [x, fval, exitflag, output, grad, hessian] = fminunc(fun, x0, options)
%FMINUNC Minimum d'une fonction de plusieurs variables, sans contrainte.
%   X = FMINUNC(F,X0) part de X0 et cherche un minimum local de F, qui
%   reçoit un tableau de la forme de X0 et rend un nombre.
%   X = FMINUNC(F,X0,OPTIONS) prend les réglages d'OPTIMOPTIONS ou d'OPTIMSET.
%   X = FMINUNC(PROBLEME) lit une structure à champs objective, x0, solver
%   et options.
%   [X,FVAL,EXITFLAG,OUTPUT,GRAD,HESSIAN] = FMINUNC(...) rend aussi la valeur
%   atteinte, ce qui a arrêté la recherche — 1 quand le gradient est nul à la
%   tolérance près, 2 quand le pas devient trop petit, 0 au bout du compte,
%   -1 par OutputFcn, -3 si F descend sans limite —, le compte rendu, le
%   gradient et l'approximation du hessien.
%
%   La méthode est quasi-newtonienne (BFGS), avec des différences finies
%   centrées si F ne donne pas son gradient (SpecifyObjectiveGradient).
%
%   Exemple :
%      f = @(x) 3 * x(1)^2 + 2 * x(1) * x(2) + x(2)^2 - 4 * x(1) + 5 * x(2);
%      [x, fval] = fminunc(f, [1 1]);
%      round(x, 4)                   % 2.25 -4.75
%      round(fval, 4)                % -16.375
%
%   Voir aussi FMINCON, FMINSEARCH, FSOLVE, LSQNONLIN, OPTIMOPTIONS.
    if nargin == 1 && isstruct(fun)
        x0 = fun.x0;
        options = [];
        if isfield(fun, 'options')
            options = fun.options;
        end
        fun = fun.objective;
    elseif nargin < 2
        error('optim:fminunc:NotEnoughInputs', 'FMINUNC requires at least two input arguments.');
    elseif nargin < 3
        options = [];
    end
    if ischar(fun) || isstring(fun)
        fun = str2func(char(fun));
    end
    C = struct('A', [], 'b', [], 'Aeq', [], 'beq', [], 'lb', [], 'ub', [], 'nonlcon', []);
    [x, fval, exitflag, output, ~, grad, hessian] = matlibre_sqp(fun, x0, C, options);
    output = rmfield(output, {'cgiterations', 'constrviolation'});
    output.algorithm = 'quasi-newton';
end
