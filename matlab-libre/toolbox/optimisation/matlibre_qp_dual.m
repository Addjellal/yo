function [x, inegales, egales, ok] = matlibre_qp_dual(H, f, A, b, Aeq, beq)
%MATLIBRE_QP_DUAL Programme quadratique strictement convexe, méthode duale.
%   [X,LI,LE,OK] = MATLIBRE_QP_DUAL(H,F,A,B,AEQ,BEQ) minimise
%   0,5*x'Hx + F'x sous A*x <= B et AEQ*x = BEQ, H étant définie positive.
%   LI et LE sont les multiplicateurs : H*x + F + A'*LI + AEQ'*LE = 0, avec
%   LI >= 0. OK est faux quand aucun point ne respecte les contraintes.
%
%   C'est la méthode de Goldfarb et Idnani (Mathematical Programming 27,
%   1983) : on part du minimum sans contrainte, et on ajoute une à une les
%   contraintes violées, en retirant celles dont le multiplicateur
%   s'annule. Le critère ne fait que croître : le même ensemble ne revient
%   pas, et une contrainte qu'on ne peut plus ajouter prouve qu'il n'y a pas
%   de solution.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      [x, l] = matlibre_qp_dual(2 * eye(2), [-2; -2], [1 1], 1, [], []);
%      x.'                  % 0.5 0.5
%      l                    % 1
%
%   Voir aussi QUADPROG, FMINCON.
    f = f(:);
    n = numel(f);
    if isempty(A), A = zeros(0, n); b = zeros(0, 1); end
    if isempty(Aeq), Aeq = zeros(0, n); beq = zeros(0, 1); end
    me = size(Aeq, 1);
    m = size(A, 1);
    % Toutes sous la forme N(:,k)'*x >= s(k), les égalités d'abord.
    N = [Aeq; -A].';
    s = [beq(:); -b(:)];
    signe = ones(me, 1);
    normes = max(sqrt(sum(N .^ 2, 1)).', eps);
    R = chol(H);
    x = -(R \ (R.' \ f));
    actives = zeros(1, 0);
    u = zeros(0, 1);
    inegales = zeros(m, 1);
    egales = zeros(me, 1);
    ok = true;
    k = 0;
    for tour = 1:(100 + 20 * (m + me))
        if k < me
            k = k + 1;                      % une égalité, puis la suivante
            p = k;
            if N(:, p).' * x > s(p)
                N(:, p) = -N(:, p);
                s(p) = -s(p);
                signe(p) = -1;
            end
        else
            ecarts = (N.' * x - s) ./ normes;
            ecarts([1:me, actives]) = 0;
            [pire, p] = min(ecarts);
            if isempty(pire) || pire >= -1e-11 * (1 + norm(x) + abs(s(p)) / normes(p))
                break
            end
        end
        a = N(:, p);
        v = R \ (R.' \ a);                  % inv(H)*a
        up = 0;
        while true
            % z, le sens du pas ; r, ce que les multiplicateurs y perdent
            if isempty(actives)
                r = zeros(0, 1);
                z = v;
            else
                C = N(:, actives);
                V = R \ (R.' \ C);
                r = (C.' * V) \ (V.' * a);
                z = v - V * r;
            end
            pente = z.' * a;
            baisse = find(r > 0 & actives(:) > me);
            [t1, q] = min(u(baisse) ./ r(baisse));
            if isempty(t1)
                t1 = Inf;
            end
            t2 = Inf;
            if numel(actives) < n && pente > 1e-13 * (v.' * a)
                t2 = (s(p) - a.' * x) / pente;
            end
            if isinf(t1) && isinf(t2)
                % rien ne la satisfait : redondante si elle l'est déjà
                if abs(s(p) - a.' * x) > 1e-9 * (normes(p) + abs(s(p)))
                    ok = false;
                    return
                end
                break
            end
            t = min(t1, t2);
            if ~isinf(t2)
                x = x + t * z;
            end
            u = u - t * r;
            up = up + t;
            if t == t2
                actives(end + 1) = p; %#ok<AGROW>
                u(end + 1, 1) = up; %#ok<AGROW>
                break
            end
            actives(baisse(q)) = [];
            u(baisse(q)) = [];
        end
    end
    for j = 1:numel(actives)
        if actives(j) <= me
            egales(actives(j)) = -signe(actives(j)) * u(j);
        else
            inegales(actives(j) - me) = max(u(j), 0);
        end
    end
end
