function [x, valeur, drapeau, sortie, lambda, g, B] = matlibre_sqp(fonction, x0, C, options)
%MATLIBRE_SQP Minimisation sous contraintes, par programmes quadratiques.
%   [X,VAL,DRAPEAU,SORTIE,LAMBDA,G,B] = MATLIBRE_SQP(F,X0,C,OPTIONS)
%   minimise F sous les contraintes de C, une structure à champs A, b,
%   Aeq, beq, lb, ub et nonlcon. OPTIONS est une structure ou un objet
%   d'OPTIMSET ou d'OPTIMOPTIONS.
%
%   À chaque tour, le pas minimise un modèle quadratique du lagrangien sous
%   les contraintes linéarisées (MATLIBRE_QP_DUAL) ; sa longueur se règle
%   sur une fonction de mérite, F plus les violations pondérées. B, que
%   BFGS tient à jour, approche le hessien du lagrangien. Quand les
%   contraintes linéarisées se contredisent, le pas réduit leur violation.
%   Nocedal et Wright, Numerical Optimization, chapitre 18.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      C = struct('A', [-1 -1], 'b', -2, 'Aeq', [], 'beq', [], 'lb', [], ...
%                 'ub', [], 'nonlcon', []);
%      x = matlibre_sqp(@(v) v(1)^2 + v(2)^2, [2; 0], C, struct());
%      round(x, 4).'                 % 1 1
%
%   Voir aussi FMINCON, FMINUNC, QUADPROG.
    o = reglages(options, numel(x0));
    forme = size(x0);
    n = numel(x0);
    P = lineaires(C, n);
    P.fonction = fonction;
    P.nonlin = C.nonlcon;
    P.forme = forme;
    P.gradient = o.gradient;
    P.jacobien = o.jacobien;
    x = min(max(double(x0(:)), P.bas), P.haut);
    [valeur, g, gi, ge, Ji, Je, appels] = evaluer(P, x, true);
    if ~(isfinite(valeur) && isreal(valeur))
        error('optim:fmincon:UndefinedAtX0', ...
              'Objective function is undefined at initial point. The solver cannot continue.');
    end
    if any(~isfinite([gi; ge]))
        error('optim:fmincon:UndefinedAtX0', ...
              ['Constraint function is undefined at initial point. The solver cannot ' ...
               'continue.']);
    end
    B = max(1, norm(g, Inf)) * eye(n);      % un premier pas d'une unité au plus
    neuf = true;
    poidsI = zeros(numel(gi), 1);
    poidsE = zeros(numel(ge), 1);
    pas = 0;
    longueur = 1;
    drapeau = 0;
    iterations = 0;
    ordre = Inf;
    if o.suivre
        fprintf('\n Iter  Func-count            Fval   Feasibility   Step Length   ');
        fprintf('    Norm of   First-order\n');
        fprintf('%78s\n', 'step    optimality');
    end
    arret = prevenir('init');
    while true
        % le pas, et les multiplicateurs des contraintes linéarisées
        [d, li, le, lb, lh, elastique] = sousProbleme(B, g, gi, ge, Ji, Je, P.bas - x, P.haut - x);
        violation = max([0; gi; abs(ge)]);
        residu = g + Ji.' * li + Je.' * le - lb + lh;
        echelle = max(1, norm(g, Inf));
        proches = isfinite(P.bas);
        compl = [abs(li .* gi); abs(lb(proches) .* (x(proches) - P.bas(proches)))];
        proches = isfinite(P.haut);
        compl = [compl; abs(lh(proches) .* (P.haut(proches) - x(proches)))]; %#ok<AGROW>
        ordre = max([0; norm(residu, Inf); compl]);
        if o.suivre
            fprintf('%5d %11d %15.6e %13.3e %13.3e %13.3e %13.3e\n', iterations, appels, valeur, ...
                    violation, longueur, pas, ordre);
        end
        if arret || prevenir('iter')
            drapeau = -1;
            break
        end
        if violation <= o.TolCon && ordre <= o.TolFun * echelle && ~elastique
            drapeau = 1;
            break
        end
        if valeur < o.limite && violation <= o.TolCon
            drapeau = -3;
            break
        end
        if iterations >= o.MaxIter || appels >= o.MaxFunEvals
            drapeau = 0;
            break
        end
        % la longueur du pas : le mérite doit baisser
        poidsI = max(li, (poidsI + li) / 2);
        poidsE = max(abs(le), (poidsE + abs(le)) / 2);
        % assez de poids pour que D fasse baisser le mérite : la pente de F
        % et la courbure du modèle ne doivent pas cacher la violation
        total = sum(max(gi, 0)) + sum(abs(ge));
        if total > 0
            plancher = max(0, (g.' * d + 0.5 * (d.' * B * d)) / (0.9 * total));
            poidsI = max(poidsI, plancher);
            poidsE = max(poidsE, plancher);
        end
        for renfort = 1:7
            merite = @(f, ci, ce) f + poidsI.' * max(ci, 0) + poidsE.' * abs(ce);
            avant = merite(valeur, gi, ge);
            pente = g.' * d - poidsI.' * max(gi, 0) - poidsE.' * abs(ge);
            pente = min(pente, -0.1 * (d.' * B * d));
            longueur = 1;
            accepte = false;
            while longueur > 1e-12
                essai = min(max(x + longueur * d, P.bas), P.haut);
                [f, ~, ci, ce] = evaluer(P, essai, false);
                appels = appels + 1;
                if bonne(f, ci, ce) && merite(f, ci, ce) <= avant + 1e-4 * longueur * pente
                    accepte = true;
                    break
                end
                if longueur == 1 && bonne(f, ci, ce) && ~isempty([ci; ce])
                    % correction du second ordre : la courbure des
                    % contraintes peut faire refuser un pas qui mène au but
                    corrige = sousProbleme(B, g, ci - Ji * d, ce - Je * d, Ji, Je, ...
                                           P.bas - x, P.haut - x);
                    essai = min(max(x + corrige, P.bas), P.haut);
                    [f, ~, ci, ce] = evaluer(P, essai, false);
                    appels = appels + 1;
                    if bonne(f, ci, ce) && merite(f, ci, ce) <= avant + 1e-4 * pente
                        accepte = true;
                        break
                    end
                end
                longueur = longueur / 2;
            end
            if accepte || violation <= o.TolCon
                break
            end
            % là où une contrainte n'est pas dérivable — la pointe d'un
            % cône —, seule la violation peut guider : elle prend du poids
            plancher = 10 * max([1; poidsI; poidsE]);
            poidsI = max(poidsI, plancher);
            poidsE = max(poidsE, plancher);
        end
        pas = 0;
        if accepte
            pas = norm(essai - x);
        end
        if ~accepte || pas <= o.TolX * (1 + norm(x)) || ...
           (norm(essai - x) <= 1e-15 * norm(x))
            if accepte && merite(f, ci, ce) < avant
                x = essai;
                [valeur, g, gi, ge, Ji, Je, nombre] = evaluer(P, x, true);
                appels = appels + nombre;
                violation = max([0; gi; abs(ge)]);
            end
            if ~neuf && violation <= o.TolCon && ordre > o.TolFun * echelle
                B = max(1, norm(g, Inf)) * eye(n);  % le modèle ne mène plus à rien
                neuf = true;
                continue
            end
            drapeau = 2;
            if violation > o.TolCon
                drapeau = -2;
            end
            break
        end
        ancien = g + Ji.' * li + Je.' * le;
        deplace = essai - x;
        x = essai;
        [valeur, g, gi, ge, Ji, Je, nombre] = evaluer(P, x, true);
        appels = appels + nombre;
        iterations = iterations + 1;
        % BFGS, amorti pour que B reste définie positive (Powell)
        y = g + Ji.' * li + Je.' * le - ancien;
        courbure = deplace.' * y;
        if neuf && courbure > 0
            B = max(min((y.' * y) / courbure, 1e8), 1e-8) * eye(n);
        end
        neuf = false;
        Bs = B * deplace;
        sBs = deplace.' * Bs;
        if courbure < 0.2 * sBs
            t = 0.8 * sBs / (sBs - courbure);
            y = t * y + (1 - t) * Bs;
            courbure = deplace.' * y;
        end
        if sBs > 0 && courbure > 0 && all(isfinite(y))
            B = B - (Bs * Bs.') / sBs + (y * y.') / courbure;
            B = (B + B.') / 2;
        end
        [~, casse] = chol(B);
        if casse
            B = max(1, norm(g, Inf)) * eye(n);
            neuf = true;
        end
    end
    prevenir('done');
    x = reshape(x, forme);
    ml = size(P.A, 1);
    me = size(P.Aeq, 1);
    lambda = struct('lower', lb, 'upper', lh, 'ineqlin', li(1:ml, 1), ...
                    'eqlin', le(1:me, 1), 'ineqnonlin', li(ml + 1:end, 1), ...
                    'eqnonlin', le(me + 1:end, 1));
    sortie = struct('iterations', iterations, 'funcCount', appels, 'lssteplength', longueur, ...
                    'constrviolation', violation, 'stepsize', pas, 'algorithm', 'sqp', ...
                    'cgiterations', [], 'firstorderopt', ordre, 'message', ...
                    message(drapeau, violation, o));

    function stop = prevenir(etat)
        stop = false;
        if isempty(o.OutputFcn)
            return
        end
        infos = struct('iteration', iterations, 'funccount', appels, 'fval', valeur, ...
                       'constrviolation', max([0; gi; abs(ge)]), 'stepsize', pas, ...
                       'firstorderopt', ordre, 'gradient', g);
        fonctions = o.OutputFcn;
        if ~iscell(fonctions)
            fonctions = {fonctions};
        end
        for une = reshape(fonctions, 1, [])
            stop = une{1}(reshape(x, forme), infos, etat) || stop;
        end
    end
end

% F, les contraintes générales et leurs dérivées en X. Les bornes sont à
% part : aucun point essayé n'en sort. APPELS compte les évaluations de F.
function [f, g, ci, ce, Ji, Je, appels] = evaluer(P, x, derivees)
    g = [];
    Ji = [];
    Je = [];
    v = reshape(x, P.forme);
    if derivees && P.gradient
        [f, g] = P.fonction(v);
        g = double(g(:));
    else
        f = P.fonction(v);
    end
    appels = 1;
    f = double(f);
    if ~isscalar(f)
        error('optimlib:commonMsgs:NonScalarObj', ...
              'User supplied objective function must return a scalar value.');
    end
    [ci, ce, Ji, Je] = contraintes(P, v, derivees);
    ci = [P.A * x - P.b; ci];
    ce = [P.Aeq * x - P.beq; ce];
    if ~derivees
        return
    end
    parValeurs = ~P.gradient;
    parContraintes = ~isempty(P.nonlin) && ~P.jacobien;
    nombre = numel(x);
    if parValeurs
        g = zeros(nombre, 1);
    end
    if parContraintes
        Ji = zeros(numel(ci) - numel(P.b), nombre);
        Je = zeros(numel(ce) - numel(P.beq), nombre);
    end
    if parValeurs || parContraintes
        for k = 1:nombre
            h = 6e-6 * max(1, abs(x(k)));
            plus = x;
            plus(k) = min(x(k) + h, P.haut(k));
            moins = x;
            moins(k) = max(x(k) - h, P.bas(k));
            ecart = plus(k) - moins(k);
            if ecart == 0
                continue
            end
            plus = reshape(plus, P.forme);
            moins = reshape(moins, P.forme);
            if parValeurs
                g(k) = (double(P.fonction(plus)) - double(P.fonction(moins))) / ecart;
                appels = appels + 2;
            end
            if parContraintes
                [c1, e1] = contraintes(P, plus, false);
                [c2, e2] = contraintes(P, moins, false);
                Ji(:, k) = (c1 - c2) / ecart;
                Je(:, k) = (e1 - e2) / ecart;
            end
        end
    end
    Ji = [P.A; Ji];
    Je = [P.Aeq; Je];
end

function [c, e, Jc, Je] = contraintes(P, v, derivees)
    c = zeros(0, 1);
    e = zeros(0, 1);
    Jc = zeros(0, numel(v));
    Je = zeros(0, numel(v));
    if isempty(P.nonlin)
        return
    end
    if derivees && P.jacobien
        [c, e, Jc, Je] = P.nonlin(v);
        Jc = reshape(full(double(Jc)), numel(v), []).';    % une colonne par contrainte
        Je = reshape(full(double(Je)), numel(v), []).';
    else
        [c, e] = P.nonlin(v);
    end
    c = double(c(:));
    e = double(e(:));
end

function oui = bonne(f, ci, ce)
    oui = isreal(f) && isfinite(f) && isreal(ci) && isreal(ce) && all(isfinite([ci; ce]));
end

% Le pas D : le minimum du modèle sous les contraintes linéarisées et les
% bornes BAS <= D <= HAUT. ELASTIQUE est vrai quand elles se contredisent :
% D réduit alors leur violation, au mieux.
function [d, li, le, lb, lh, elastique] = sousProbleme(B, g, gi, ge, Ji, Je, bas, haut)
    n = numel(g);
    I = eye(n);
    b = isfinite(bas);
    h = isfinite(haut);
    mi = numel(gi);
    me = numel(ge);
    A = [Ji; -I(b, :); I(h, :)];
    [d, l, le, ok] = matlibre_qp_dual(B, g, A, [-gi; -bas(b); haut(h)], Je, -ge);
    elastique = ~ok;
    if elastique
        % une variable de violation par inégalité, deux par égalité
        poids = 1e3 * max(1, norm(g, Inf));
        k = mi + 2 * me;
        H = blkdiag(B, eye(k));
        A = [Ji, -eye(mi), zeros(mi, 2 * me); -I(b, :), zeros(nnz(b), k); ...
             I(h, :), zeros(nnz(h), k); zeros(k, n), -eye(k)];
        [d, l, le] = matlibre_qp_dual(H, [g; poids * ones(k, 1)], A, ...
                                      [-gi; -bas(b); haut(h); zeros(k, 1)], ...
                                      [Je, zeros(me, mi), eye(me), -eye(me)], -ge);
        d = d(1:n);
    end
    li = l(1:mi, 1);
    lb = zeros(n, 1);
    lb(b) = l(mi + (1:nnz(b)), 1);
    lh = zeros(n, 1);
    lh(h) = l(mi + nnz(b) + (1:nnz(h)), 1);
end

function P = lineaires(C, n)
    for nom = {'A', 'Aeq'}
        if ~isempty(C.(nom{1})) && size(C.(nom{1}), 2) ~= n
            error('optim:fmincon:DimensionMismatch', ...
                  '%s must have %d column(s), one per variable; it has %d.', nom{1}, n, ...
                  size(C.(nom{1}), 2));
        end
    end
    P = struct('A', reshape(double(C.A), [], n), 'b', double(C.b(:)), ...
               'Aeq', reshape(double(C.Aeq), [], n), 'beq', double(C.beq(:)), ...
               'bas', borne(C.lb, n, -Inf), 'haut', borne(C.ub, n, Inf));
    if size(P.A, 1) ~= numel(P.b)
        error('optim:fmincon:DimensionMismatch', ...
              'A must have as many rows as b has elements: they have %d and %d.', ...
              size(P.A, 1), numel(P.b));
    elseif size(P.Aeq, 1) ~= numel(P.beq)
        error('optim:fmincon:DimensionMismatch', ...
              'Aeq must have as many rows as beq has elements: they have %d and %d.', ...
              size(P.Aeq, 1), numel(P.beq));
    end
    garde = P.b < Inf;                      % « <= Inf » ne contraint rien
    P.A = full(P.A(garde, :));
    P.b = P.b(garde);
    P.Aeq = full(P.Aeq);
    if any(P.bas > P.haut)
        error('optim:fmincon:InconsistentBounds', ...
              'The lower bound of variable %d exceeds its upper bound.', ...
              find(P.bas > P.haut, 1));
    end
end

% « If lb has fewer elements than x0 », les suivantes ne sont pas bornées ;
% un nombre seul les borne toutes.
function v = borne(donnee, n, defaut)
    v = repmat(defaut, n, 1);
    donnee = double(donnee(:));
    if isscalar(donnee)
        v(:) = donnee;
    else
        k = min(n, numel(donnee));
        v(1:k) = donnee(1:k);
    end
end

function o = reglages(options, n)
    o = struct('TolFun', 1e-6, 'TolX', 1e-10, 'TolCon', 1e-6, 'MaxIter', 1000, ...
               'MaxFunEvals', max(3000, 1000 * n), 'OutputFcn', [], 'gradient', false, ...
               'jacobien', false, 'suivre', false, 'limite', -1e20);
    noms = {'TolFun', 'OptimalityTolerance'; 'TolX', 'StepTolerance'; ...
            'TolCon', 'ConstraintTolerance'; 'MaxIter', 'MaxIterations'; ...
            'MaxFunEvals', 'MaxFunctionEvaluations'; 'OutputFcn', 'OutputFcn'; ...
            'limite', 'ObjectiveLimit'};
    for k = 1:size(noms, 1)
        for nom = noms(k, :)
            v = lire(options, nom{1});
            if ~isempty(v)
                o.(noms{k, 1}) = v;
            end
        end
    end
    o.gradient = vrai(lire(options, 'SpecifyObjectiveGradient')) || vrai(lire(options, 'GradObj'));
    o.jacobien = vrai(lire(options, 'SpecifyConstraintGradient')) || ...
                 vrai(lire(options, 'GradConstr'));
    o.suivre = any(strncmpi(char(lire(options, 'Display')), 'iter', 4));
end

function v = lire(options, nom)
    v = [];
    if isstruct(options) && isfield(options, nom)
        v = options.(nom);
    end
end

function oui = vrai(v)
    if ischar(v) || isstring(v)
        oui = strcmpi(v, 'on');
    else
        oui = ~isempty(v) && logical(v);
    end
end

function t = message(drapeau, violation, o)
    switch drapeau
        case 1
            t = ['Local minimum found that satisfies the constraints: the first-order ' ...
                 'optimality measure is below the optimality tolerance.'];
        case 2
            t = ['Local minimum possible. Constraints satisfied: the size of the current step ' ...
                 'is less than the step size tolerance.'];
        case 0
            t = 'Solver stopped prematurely: it exceeded the iteration or evaluation limit.';
        case -1
            t = 'Optimization stopped by the output function.';
        case -3
            t = 'Problem appears unbounded: the objective is below the objective limit.';
        otherwise
            t = sprintf(['Converged to an infeasible point: the constraint violation is %g, ' ...
                         'above the constraint tolerance %g.'], violation, o.TolCon);
    end
end
