function [x, valeur, drapeau] = quadprog(H, f, A, b, Aeq, beq, bas, haut, x0, options)
%QUADPROG Programmation quadratique : minimise 0.5*x'Hx + f'x.
%   X = QUADPROG(H,F) minimise sans contrainte : c'est -H\F.
%   X = QUADPROG(H,F,A,B,AEQ,BEQ,LB,UB) impose A*x <= b, Aeq*x = beq et
%   les bornes ; X = QUADPROG(...,X0,OPTIONS) accepte le point de départ
%   et les options de MATLAB, dont seul 'Display' est sans effet ici.
%   [X,FVAL,EXITFLAG] = QUADPROG(...) rend aussi la valeur du critère et
%   le drapeau : 1 si X est admissible, -2 sinon.
%
%   Quand H est définie positive, le problème est convexe et MatLibre le
%   résout exactement par une méthode de contraintes actives : chaque pas
%   résout le système de Karush-Kuhn-Tucker des contraintes saturées, et
%   la solution est celle de MATLAB à la précision machine. Sinon, faute
%   de mieux, les contraintes sont pénalisées et le minimum cherché par
%   Nelder-Mead : la solution n'est alors qu'approchée.
%
%   Exemple :
%      % Le point le plus proche de [1;1], puis le même sous x1+x2 <= 1.
%      x = quadprog(2 * eye(2), [-2; -2]);
%      round(x, 3)                    % [1; 1]
%      borne = quadprog(2 * eye(2), [-2; -2], [1 1], 1);
%      round(sum(borne), 3)           % 1 : la contrainte est saturée
%
%   Voir aussi LINPROG, INTLINPROG, CONEPROG, LSQLIN, FMINCON.
    if nargin < 3, A = []; end
    if nargin < 4, b = []; end
    if nargin < 5, Aeq = []; end
    if nargin < 6, beq = []; end
    if nargin < 7, bas = []; end
    if nargin < 8, haut = []; end
    f = f(:);
    n = numel(f);
    if nargin < 9 || isempty(x0)
        if rank(H) == n
            x0 = -H \ f;
        else
            x0 = zeros(n, 1);
        end
    end
    % Quand la forme quadratique est définie positive, le problème se
    % résout exactement par la méthode des contraintes actives : les
    % contraintes y sont satisfaites au chiffre près, là où une
    % pénalisation ne fait que s'en approcher. On ne retombe sur
    % Nelder-Mead que si la matrice est singulière ou le système mal
    % conditionné.
    x = [];
    if matlibre_definie_positive(H)
        [Ac, bc] = matlibre_bornes_en_contraintes(A, b, bas, haut, n);
        [candidat, reussi] = matlibre_qp_actif(H, f, Ac, bc, Aeq, beq);
        if reussi
            x = candidat;
        end
    end
    if isempty(x)
        objectif = @(v) 0.5 * v(:)' * H * v(:) + f' * v(:) + ...
                        penalite(v(:), A, b, Aeq, beq, bas, haut);
        x = fminsearch(objectif, x0(:), matlibre_simplexe_serre());
        x = x(:);
        if ~isempty(bas), x = max(x, bas(:)); end
        if ~isempty(haut), x = min(x, haut(:)); end
    end
    % La pénalisation rend toujours un point ; il faut encore qu'il
    % respecte les contraintes. Sans ce contrôle, un problème sans
    % solution rendait un point quelconque en annonçant la réussite.
    if matlibre_point_admissible(x, A, b, Aeq, beq, bas, haut)
        drapeau = 1;
        valeur = 0.5 * x' * H * x + f' * x;
    else
        drapeau = -2;
        x = [];
        valeur = [];
    end
end

function p = penalite(x, A, b, Aeq, beq, bas, haut)
    p = 0;
    if ~isempty(A)
        d = A * x - b(:);
        p = p + 1e6 * sum(max(d, 0) .^ 2);
    end
    if ~isempty(Aeq)
        p = p + 1e6 * sum((Aeq * x - beq(:)) .^ 2);
    end
    if ~isempty(bas)
        p = p + 1e6 * sum(max(bas(:) - x, 0) .^ 2);
    end
    if ~isempty(haut)
        p = p + 1e6 * sum(max(x - haut(:), 0) .^ 2);
    end
end
