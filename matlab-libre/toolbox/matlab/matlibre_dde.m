function sol = matlibre_dde(solveur, ddefun, retards, passe, tspan, options)
%MATLIBRE_DDE Le calcul de DDE23 et de DDESD.
%   SOL = MATLIBRE_DDE(SOLVEUR,F,RETARDS,PASSE,TSPAN,OPTIONS) avance par le
%   couple de Bogacki et Shampine, d'ordre 2 et 3, et garde entre deux points
%   la cubique d'Hermite. Fonction interne : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      sol = matlibre_dde('dde23', @(t, y, Z) -Z, 1, 1, [0 1], []);
%      sol.solver      % 'dde23'
%
%   Voir aussi DDE23, DDESD, DDESET.
    if ~isnumeric(tspan) || numel(tspan) < 2 || tspan(end) <= tspan(1)
        error(['MATLAB:' solveur ':TspanEndLTTspan1'], ...
              'The last entry in TSPAN must be greater than the first.');
    end
    t0 = double(tspan(1));
    tf = double(tspan(end));
    constants = isnumeric(retards);
    if constants
        retards = double(retards(:))';
        if any(retards <= 0) || any(~isfinite(retards))
            error(['MATLAB:' solveur ':NotPosLags'], 'The delays must be positive constants.');
        end
    end

    % Le passé : rien avant un calcul précédent, sinon ses propres points.
    ancien = [];
    if isstruct(passe)
        ancien = passe;
        if ~isfield(ancien, 'idata') || abs(ancien.x(end) - t0) > 1e-12 * max(1, abs(t0))
            error(['MATLAB:' solveur ':NotContinueFromHistory'], ...
                  'TSPAN must start at the end of the previous solution.');
        end
        y = ancien.y(:, end);
        avant = @(t) passerAvant(ancien, t);
    elseif isa(passe, 'function_handle')
        y = reshape(double(passe(t0)), [], 1);
        avant = @(t) reshape(double(passe(t)), [], 1);
    else
        y = double(passe(:));
        avant = @(t) double(passe(:));
    end
    depart = ddeget(options, 'InitialY');
    saut = ~isempty(depart);
    if saut, y = double(depart(:)); end
    n = numel(y);

    rtol = ddeget(options, 'RelTol', 1e-3);
    atol = ddeget(options, 'AbsTol', 1e-6);
    atol = double(atol(:));
    if ~isscalar(rtol) || ~(rtol > 0) || any(~(atol > 0)) || ~any(numel(atol) == [1 n])
        error(['MATLAB:' solveur ':InvalidTolerance'], ...
              'RelTol must be a positive scalar, and AbsTol a positive scalar or vector.');
    end
    parNorme = strcmpi(ddeget(options, 'NormControl', 'off'), 'on');
    hmax = min(tf - t0, ddeget(options, 'MaxStep', 0.1 * (tf - t0)));
    evenements = ddeget(options, 'Events');
    sortie = ddeget(options, 'OutputFcn');
    choix = ddeget(options, 'OutputSel', 1:n);

    % Les ruptures : chaque saut se reporte de retard en retard, une
    % dérivée plus haut chaque fois. Au-delà de la quatrième, la méthode ne
    % les voit plus.
    ruptures = reshape(double(ddeget(options, 'Jumps', [])), 1, []);
    if ~isempty(ancien) && isfield(ancien, 'discont'), ruptures = [ruptures ancien.discont]; end
    racines = [t0 ruptures];
    if constants
        rang = racines;
        for k = 1:4 + saut
            rang = reshape(rang' + retards, 1, []);
            rang = uniques(rang(rang <= tf));
            racines = [racines rang]; %#ok<AGROW>
        end
    end
    ruptures = uniques(racines);
    butees = [ruptures(ruptures > t0 * (1 + sign(t0) * 1e-14) & ruptures < tf) tf];
    butees(butees <= t0) = [];

    % Un intervalle par colonne : début, longueur, valeurs et pentes aux bouts.
    e = struct('x', zeros(1, 64), 'h', zeros(1, 64), 'y', zeros(n, 64), 'f', zeros(n, 64), ...
               'z', zeros(n, 64), 'g', zeros(n, 64), 'n', 0);
    appels = 0;
    refus = 0;
    t = t0;
    f1 = zeros(n, 1);
    f1 = deriver(t, y, [], true);
    if numel(f1) ~= n
        error(['MATLAB:' solveur ':FunDerivLengthMismatch'], ...
              'The derivatives must be a vector of length %d.', n);
    end
    seuil = atol / rtol;
    h = min(hmax, butees(1) - t0);
    vitesse = norm(f1 ./ max(abs(y), seuil), inf) / (0.8 * rtol ^ (1 / 3));
    if h * vitesse > 1, h = 1 / vitesse; end
    if constants && ~isempty(retards), h = min(h, min(retards)); end
    h = min(h, ddeget(options, 'InitialStep', h));
    xe = [];
    ye = [];
    ie = [];
    valeurs = [];
    if ~isempty(evenements), valeurs = evenement(t, y, [], true); end
    if ~isempty(sortie), sortie([t0 tf], y(choix), 'init'); end
    fini = false;
    butee = 1;
    while ~fini
        hmin = 16 * eps(t);
        h = min(max(h, hmin), hmax);
        reste = butees(butee) - t;
        arrivee = 1.1 * h >= reste;
        if arrivee, h = reste; end
        premier = true;
        while true
            [z, g, err, converge] = avancer();
            if converge && err <= 1, break, end
            refus = refus + 1;
            if h <= hmin
                warning(['MATLAB:' solveur ':IntegrationTolNotMet'], ...
                        ['Failure at t=%e. Unable to meet integration tolerances without ' ...
                         'reducing the step size below the smallest value allowed (%e).'], t, hmin);
                sol = conclure();
                return
            end
            arrivee = false;
            if ~converge || ~premier || ~isfinite(err)
                h = max(hmin, h / 2);
            else
                h = max(hmin, h * max(0.5, 0.8 * err ^ (-1 / 3)));
            end
            premier = false;
        end
        pas = struct('t', t, 'h', h, 'y', y, 'f', f1, 'z', z, 'g', g);
        suivant = t + h;
        if arrivee, suivant = butees(butee); end
        arret = false;
        if ~isempty(evenements), arret = chercherZeros(); end
        ranger(pas);
        t = suivant;
        y = z;
        f1 = g;
        if ~isempty(sortie)
            status = sortie(t, y(choix), '');
            if ~isempty(status) && any(status ~= 0), arret = true; end
        end
        if arret, break, end
        if arrivee
            if butee == numel(butees)
                fini = true;
            else
                % La pente peut sauter ici : elle se relit du côté droit.
                butee = butee + 1;
                f1 = deriver(t, y, [], true);
            end
        end
        if premier
            facteur = 1.25 * (err) ^ (1 / 3);
            if facteur > 0.2, h = h / facteur; else, h = 5 * h; end
        end
    end
    sol = conclure();

    % ------------------------------------------------- fonctions imbriquées

    function [z, g, err, converge] = avancer()
    % Un pas de longueur H. S'il déborde d'un retard, la solution du pas
    % même entre dans Z : on la cherche par approximations successives.
        essai = [];
        converge = false;
        for tour = 1:6
            interne = false;
            k2 = etage(t + h / 2, y + h / 2 * f1);
            k3 = etage(t + 3 / 4 * h, y + 3 / 4 * h * k2);
            z = y + h * (2 * f1 + 3 * k2 + 4 * k3) / 9;
            g = etage(t + h, z);
            precedent = essai;
            essai = struct('t', t, 'h', h, 'y', y, 'f', f1, 'z', z, 'g', g);
            if ~interne, converge = true; break, end
            if ~isempty(precedent)
                ecart = mesurer(z - precedent.z, z);
                if ecart <= 0.1, converge = true; break, end
            end
        end
        err = mesurer(h * (-5 * f1 + 6 * k2 + 8 * k3 - 9 * g) / 72, z);

        function k = etage(s, v)
            [k, dedans] = deriver(s, v, essai, false);
            interne = interne || dedans;
        end
    end

    function r = mesurer(ecart, z)
        if parNorme
            r = norm(ecart) / max(rtol * max(norm(y), norm(z)), min(atol));
        else
            r = max(abs(ecart) ./ max(rtol * max(abs(y), abs(z)), atol));
        end
    end

    function [dy, interne] = deriver(s, v, essai, debut)
        [Z, interne] = lireRetards(s, v, essai, debut);
        dy = ddefun(s, v, Z);
        dy = dy(:);
        appels = appels + 1;
    end

    function [Z, interne] = lireRetards(s, v, essai, debut)
    % Les valeurs passées ; INTERNE dit si l'une tombe dans le pas en cours.
        if constants
            instants = s - retards;
        else
            instants = min(reshape(double(retards(s, v)), 1, []), s);
        end
        Z = zeros(n, numel(instants));
        interne = false;
        for j = 1:numel(instants)
            d = instants(j);
            marge = 4 * eps(max(abs(t0), abs(s)));
            if d < t0 - marge || (d <= t0 + marge && ~debut && s > t0 + marge && saut)
                % Le départ se lit dans le passé si l'on arrive par la gauche.
                Z(:, j) = avant(min(d, t0));
            elseif e.n == 0 && isempty(essai)
                Z(:, j) = y + max(d - t, 0) * f1;
                interne = interne || (d > t && ~debut);
            elseif d <= t || (e.n > 0 && debut)
                if e.n == 0, Z(:, j) = y; else, Z(:, j) = relire(max(d, t0)); end
            else
                interne = true;
                if isempty(essai)
                    Z(:, j) = hermite(intervalle(e.n), d);
                else
                    Z(:, j) = hermite(essai, d);
                end
            end
        end
    end

    function p = intervalle(k)
        p = struct('t', e.x(k), 'h', e.h(k), 'y', e.y(:, k), 'f', e.f(:, k), ...
                   'z', e.z(:, k), 'g', e.g(:, k));
    end

    function v = relire(d)
        bas = 1;
        haut = e.n;
        while bas < haut
            milieu = ceil((bas + haut) / 2);
            if e.x(milieu) <= d, bas = milieu; else, haut = milieu - 1; end
        end
        v = hermite(intervalle(bas), d);
    end

    function ranger(p)
        if e.n == numel(e.x)
            zone = zeros(n, e.n);
            e.x = [e.x zeros(1, e.n)];
            e.h = [e.h zeros(1, e.n)];
            e.y = [e.y zone];
            e.f = [e.f zone];
            e.z = [e.z zone];
            e.g = [e.g zone];
        end
        k = e.n + 1;
        e.x(k) = p.t;
        e.h(k) = p.h;
        e.y(:, k) = p.y;
        e.f(:, k) = p.f;
        e.z(:, k) = p.z;
        e.g(:, k) = p.g;
        e.n = k;
    end

    function [v, terminal, sens] = evenement(s, u, essai, debut)
        [v, terminal, sens] = evenements(s, u, lireRetards(s, u, essai, debut));
        v = v(:);
        terminal = terminal(:);
        sens = sens(:);
        if isempty(sens), sens = zeros(size(v)); end
    end

    function arret = chercherZeros()
    % Les fonctions d'événement qui changent de signe sur le pas.
        arret = false;
        [fin, terminal, sens] = evenement(suivant, z, pas, false);
        croise = find(sign(valeurs) ~= sign(fin) & valeurs ~= 0 & ...
                      (sens == 0 | sign(sens) == sign(fin - valeurs)));
        instants = zeros(size(croise));
        for k = 1:numel(croise)
            instants(k) = zero(croise(k), valeurs(croise(k)), fin(croise(k)));
        end
        [instants, ordre] = sort(instants);
        croise = croise(ordre);
        for k = 1:numel(croise)
            u = hermite(pas, instants(k));
            xe(end+1) = instants(k); %#ok<AGROW>
            ye(:, end+1) = u; %#ok<AGROW>
            ie(end+1) = croise(k); %#ok<AGROW>
            if terminal(croise(k))
                % Le calcul s'arrête là : le dernier intervalle se raccourcit.
                arret = true;
                pente = penteHermite(pas, instants(k));
                pas.h = instants(k) - pas.t;
                pas.z = u;
                pas.g = pente;
                z = u;
                g = pente;
                suivant = instants(k);
                break
            end
        end
        valeurs = fin;
    end

    function s = zero(k, va, vb)
    % Fausse position, le bout qui stagne étant allégé (Illinois).
        a = t;
        b = suivant;
        cote = 0;
        for tour = 1:100
            s = b - vb * (b - a) / (vb - va);
            if abs(b - a) <= 4 * eps(max(abs(a), abs(b))), break, end
            vs = evenement(s, hermite(pas, s), pas, false);
            vs = vs(k);
            if vs == 0, break, end
            if sign(vs) == sign(vb)
                if abs(b - s) <= 2 * eps(s), break, end
                b = s;
                vb = vs;
                if cote == 1, va = va / 2; end
                cote = 1;
            else
                if abs(a - s) <= 2 * eps(s), break, end
                a = s;
                va = vs;
                if cote == -1, vb = vb / 2; end
                cote = -1;
            end
        end
    end

    function s = conclure()
        if ~isempty(sortie), sortie([], [], 'done'); end
        k = 1:e.n;
        s = struct('solver', solveur);
        s.x = [e.x(k) t];
        s.y = [e.y(:, k) y];
        s.yp = [e.f(:, k) f1];
        % La cubique d'Hermite, sous la forme que DEVAL connaît.
        H = e.h(k);
        D = e.z(:, k) - e.y(:, k);
        C = H .* e.f(:, k) - D;
        s.idata = struct('c1', e.y(:, k), 'c2', D, 'c3', C, ...
                         'c4', D - H .* e.g(:, k) - C, 'c5', zeros(n, e.n), 'h', H);
        s.discont = ruptures(ruptures <= t);
        if ~isempty(ancien)
            s.x = [ancien.x(1:end-1) s.x];
            s.y = [ancien.y(:, 1:end-1) s.y];
            s.yp = [ancien.yp(:, 1:end-1) s.yp];
            for c = fieldnames(s.idata)'
                s.idata.(c{1}) = [ancien.idata.(c{1}) s.idata.(c{1})];
            end
            if isfield(ancien, 'xe')
                xe = [ancien.xe xe];
                ye = [ancien.ye ye];
                ie = [ancien.ie ie];
            end
            if isfield(ancien, 'history'), s.history = ancien.history; end
        else
            s.history = passe;
        end
        if ~isempty(evenements) || ~isempty(xe)
            s.xe = xe;
            s.ye = ye;
            s.ie = ie;
        end
        s.stats = struct('nsteps', e.n, 'nfailed', refus, 'nfevals', appels);
        if strcmpi(ddeget(options, 'Stats', 'off'), 'on')
            fprintf('%d successful steps\n%d failed attempts\n%d function evaluations\n', ...
                    e.n, refus, appels);
        end
    end
end

function v = passerAvant(sol, t)
% Dans une solution précédente, et au-delà dans son propre passé.
    if t >= sol.x(1)
        v = deval(sol, t);
    elseif isa(sol.history, 'function_handle')
        v = reshape(double(sol.history(t)), [], 1);
    else
        v = double(sol.history(:));
    end
end

function v = hermite(p, d)
    s = (d - p.t) / p.h;
    v = (1 + 2 * s) * (1 - s) ^ 2 * p.y + s * (1 - s) ^ 2 * p.h * p.f + ...
        s ^ 2 * (3 - 2 * s) * p.z + s ^ 2 * (s - 1) * p.h * p.g;
end

function v = penteHermite(p, d)
    s = (d - p.t) / p.h;
    v = 6 * s * (1 - s) * (p.z - p.y) / p.h + (1 - s) * (1 - 3 * s) * p.f + s * (3 * s - 2) * p.g;
end

function v = uniques(v)
% Triées, sans les voisines que seul un arrondi sépare.
    v = sort(v);
    if ~isempty(v), v([false, diff(v) <= 1e-12 * max(1, abs(v(2:end)))]) = []; end
end
