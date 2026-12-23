function [op, rapport] = findop(modele, voulu, varargin)
%FINDOP Cherche un point de fonctionnement d'un modèle.
%   OP = FINDOP(MODELE,SPEC) cherche un point qui respecte SPEC, que rend
%   OPERSPEC : les états à l'équilibre, ce qui est connu gardé à sa valeur,
%   tout dans ses bornes. OP est un OPCOND.OPERATINGPOINT, que prend
%   LINEARIZE. Un tableau de SPEC rend un tableau de points.
%   OP = FINDOP(MODELE,T) simule le modèle et rend son point à l'instant T ;
%   un vecteur d'instants en rend une colonne.
%   OP = FINDOP(MODELE,SPEC,PARAM) recommence pour chaque valeur d'un
%   paramètre : PARAM est une structure à champs Name, le nom d'une variable
%   — ou d'un élément, 'V(1)' —, et Value, le tableau de ses valeurs. Un
%   tableau de structures en fait varier plusieurs ensemble, sur une même
%   grille. Les variables reprennent ensuite leur valeur.
%   OP = FINDOP(...,OPTIONS) prend les réglages de FINDOPOPTIONS.
%   [OP,RAPPORT] = FINDOP(...) rend aussi un OPCOND.OPERATINGREPORT : ce qui
%   était demandé, ce qui est obtenu, les dérivées, les compteurs.
%
%   Le rapport s'affiche, même avec un point-virgule, sauf si l'option
%   DisplayReport vaut 'off'. Quand rien ne respecte SPEC, il le dit, et OP
%   est le meilleur point trouvé.
%
%   La recherche est celle de Newton sur les écarts, avec le plus petit pas
%   qui les annule et les bornes tenues : sans autre exigence, elle rend
%   donc un point proche des valeurs de départ. SPEC.CustomConstrFcn y
%   ajoute des contraintes ; SPEC.CustomObjFcn, un coût que FMINCON réduit
%   ensuite.
%
%   Exemple :
%      m = new_system('cuve');
%      m = add_block(m, 'inport', 'debit');
%      m = add_block(m, 'fcn', 'bilan', 'Expr', 'u(1) - 2*sqrt(u(2))');
%      m = add_block(m, 'mux', 'm', 'Inputs', 2);
%      m = add_block(m, 'integrator', 'niveau', 'InitialCondition', 1);
%      m = add_line(add_line(m, 'debit', 'm', 1), 'niveau', 'm', 2);
%      m = add_line(add_line(m, 'm', 'bilan'), 'bilan', 'niveau');
%      spec = operspec(m);
%      set(spec.Inputs(1), 'Known', 1, 'u', 4);
%      options = findopOptions('DisplayReport', 'off');
%      [op, rapport] = findop(m, spec, options);
%      op.States(1).x                    % 4 : 2*sqrt(4) = 4
%
%   Voir aussi OPERSPEC, FINDOPOPTIONS, OPERPOINT, LINEARIZE, TRIM.
    if nargin < 2
        error('Simulink:Linearize:FindopArguments', ...
              ['FINDOP(MODEL,SPEC) requires a model and the specification returned by ' ...
               'OPERSPEC, or simulation times.']);
    end
    options = findopOptions();
    parametres = [];
    for k = 1:numel(varargin)
        if isa(varargin{k}, 'opcond.TrimOptions')
            options = varargin{k};
        elseif isstruct(varargin{k}) && all(isfield(varargin{k}, {'Name', 'Value'}))
            parametres = varargin{k};
        else
            error('Simulink:Linearize:FindopArguments', ...
                  ['FINDOP takes a parameter structure with fields Name and Value, and the ' ...
                   'options returned by FINDOPOPTIONS.']);
        end
    end
    [~, valeur] = matlibre_sl_modeleValeur(modele);
    grille = matlibre_sl_variation('grille', parametres);
    n = prod(grille);
    rapport = [];
    if isnumeric(voulu)
        if isempty(voulu) || ~isvector(voulu) || ~isreal(voulu) || any(~isfinite(voulu))
            error('Simulink:Linearize:SnapshotTimes', ...
                  'The snapshot times must be a vector of finite numbers.');
        end
        op = [];
        for k = 1:n
            un = avecParametres(modele, parametres, k, ...
                                @() instantanes(modele, valeur, double(voulu(:))));
            op = [op, un]; %#ok<AGROW>
        end
        if n > 1
            op = reshape(op, [numel(voulu), grille]);
        end
        return
    end
    if ~isa(voulu, 'opcond.OperatingSpec') || isempty(voulu)
        error('Simulink:Linearize:FindopArguments', ...
              ['FINDOP(MODEL,SPEC): SPEC must be a specification returned by OPERSPEC, or ' ...
               'a vector of simulation times.']);
    end
    if ~isscalar(voulu) && n > 1 && numel(voulu) ~= n
        error('Simulink:Linearize:FindopDimensions', ...
              ['The specifications and the parameter values must have the same dimensions: ' ...
               'there are %d and %d.'], numel(voulu), n);
    end
    forme = grille;
    if ~isscalar(voulu)
        forme = size(voulu);
        n = numel(voulu);
    end
    op = [];
    for k = 1:n
        spec = voulu(min(k, numel(voulu)));
        [un, r] = avecParametres(modele, parametres, min(k, prod(grille)), ...
                                 @() chercher(modele, valeur, spec, options));
        op = [op; un]; %#ok<AGROW>
        rapport = [rapport; r]; %#ok<AGROW>
        if ~strcmp(options.DisplayReport, 'off')
            fprintf('\n Operating point search report:\n---------------------------------\n\n');
            opreport = r %#ok<NOPRT>
        end
    end
    if n > 1
        op = reshape(op, forme);
        rapport = reshape(rapport, forme);
    end
end

% Le calcul F, les paramètres ayant leur K-ième valeur le temps qu'il dure.
function varargout = avecParametres(modele, parametres, k, f)
    poses = matlibre_sl_variation('poser', modele, parametres, k);
    try
        [varargout{1:nargout}] = f();
    catch erreur
        matlibre_sl_variation('retablir', poses);
        rethrow(erreur);
    end
    matlibre_sl_variation('retablir', poses);
end

% === la simulation jusqu'à un instant =========================================

function op = instantanes(modele, valeur, instants)
    if ~isempty(valeur)
        modele = valeur;
    end
    op = [];
    for t = reshape(instants, 1, [])
        un = operpoint(modele);
        D = matlibre_sl_fonctionnement('decrire', matlibre_sl_modele(modele), t);
        s = simulerEnSilence(modele, t);
        final = s.xFinal.Etat;
        % les entrées, telles que la simulation les donnait à cet instant
        for k = 1:numel(D.entrees)
            j = D.T.entreesModele(k);
            un.Inputs(k).u = final.V(D.T.oA(j):D.T.oB(j));
        end
        % l'état des blocs discrets est celui d'avant leur mise à jour : la
        % valeur que leur sortie montre à cet instant
        x = [final.x(:); final.Z(matlibre_sl_fonctionnement('ordre', D.T, D.discrets, final.Z))];
        for k = 1:numel(un.States)
            un.States(k).x = x(D.etats(k).rangs);
        end
        un.Time = t;
        op = [op; un]; %#ok<AGROW>
    end
end

% La simulation jusqu'à T : un calcul, qui ne laisse pas de passage dans
% l'inspecteur de données.
function s = simulerEnSilence(modele, t)
    matlibre_sdi_enregistrer('taire', true);
    try
        s = sim(modele, 'StopTime', num2str(t, 17), 'SaveFinalState', 'on', ...
                'SaveOperatingPoint', 'on', 'FinalStateName', 'xFinal', ...
                'ReturnWorkspaceOutputs', 'on');
    catch err
        matlibre_sdi_enregistrer('taire', false);
        rethrow(err);
    end
    matlibre_sdi_enregistrer('taire', false);
end

% === la recherche =============================================================

function [op, rapport] = chercher(modele, valeur, spec, options)
    D = matlibre_sl_fonctionnement('decrire', matlibre_sl_modele(modele), spec.Time);
    [x0, u0] = matlibre_sl_fonctionnement('vecteurs', D, spec);
    P = probleme(D, spec, x0, u0, strcmp(options.OptimizerType, 'graddescent'));
    reglages = struct('MaxIter', 400, 'TolCon', 1e-6, 'TolX', 1e-12);
    for nom = {'MaxIter', 'TolFun', 'TolCon', 'TolX'}   % TolCon l'emporte
        v = lireReglage(options.OptimizationOptions, nom{1});
        if ~isempty(v)
            reglages.(strrep(nom{1}, 'TolFun', 'TolCon')) = v;
        end
    end
    suivre = strcmp(options.DisplayReport, 'iter');
    if strcmp(options.OptimizerType, 'simplex')
        [z, bilan] = parSimplexe(P, reglages, suivre);
    else
        [z, bilan] = parNewton(P, reglages, suivre);
    end
    cout = [];
    if ~isempty(P.cout)
        [z, bilan, cout] = reduireCout(P, z, bilan, reglages);
    end
    [e, detail] = ecarts(P, z);
    bilan.constrviolation = max([0; abs(e)]);
    bilan.firstorderopt = [];
    [x, u] = P.recomposer(z);

    op = opcond.OperatingPoint(valeur, D, spec.Time);
    rapport = opcond.OperatingReport();
    rapport.Model = D.nom;
    rapport.Time = spec.Time;
    rapport.States = opcond.matlibre_elements(@opcond.StateReport, spec.States);
    rapport.Inputs = opcond.matlibre_elements(@(e) copy(e), spec.Inputs);
    for k = 1:numel(D.etats)
        op.States(k).x = x(D.etats(k).rangs);
        j = trouver(rapport.States, D.etats(k));
        rapport.States(j).x = x(D.etats(k).rangs);
        rapport.States(j).dx = detail.dx(D.etats(k).rangs);
    end
    for k = 1:numel(D.entrees)
        op.Inputs(k).u = u(D.entrees(k).rangs);
        j = find(strcmp({rapport.Inputs.Block}, D.entrees(k).Block), 1);
        rapport.Inputs(j).u = u(D.entrees(k).rangs);
    end
    for k = 1:numel(spec.Outputs)
        s = spec.Outputs(k);
        r = opcond.OutputReport(struct('rangs', 1:s.Ny, 'Block', s.Block, ...
                                       'PortNumber', s.PortNumber), s.Racine);
        set(r, 'Known', s.Known, 'Min', s.Min, 'Max', s.Max, 'Description', s.Description);
        r.y = detail.y(P.sorties{k});
        r.yspec = s.y;
        rapport.Outputs = [rapport.Outputs; r];
    end
    rapport.CustomEqualityConstr = detail.egal;
    rapport.CustomInequalityConstr = detail.inegal;
    rapport.CustomObj = cout;
    if bilan.constrviolation <= reglages.TolCon
        rapport.TerminationString = ...
            'Operating point search completed successfully using optimization.';
    else
        rapport.TerminationString = ...
            ['Could not find a solution that satisfies all constraints. Relax the constraints ' ...
             'to find a feasible solution.'];
    end
    bilan.message = rapport.TerminationString;
    rapport.OptimizationOutput = bilan;
end

function j = trouver(etats, e)
    j = find(strcmp({etats.Block}, e.Block) & strcmp({etats.StateName}, e.StateName), 1);
end

function v = lireReglage(o, nom)
    v = [];
    if isstruct(o) && isfield(o, nom)
        v = o.(nom);
    elseif isobject(o) && isprop(o, nom)
        v = o.(nom);
    end
end

% Ce que la recherche a besoin de savoir : les inconnues z, leurs bornes, et
% de quoi en tirer les écarts à SPEC.
function P = probleme(D, spec, x0, u0, toutLibre)
    n = numel(x0);
    connuX = false(n, 1);
    P = struct('D', D, 'fixe', false(n, 1), 'dxMin', -Inf(n, 1), 'dxMax', Inf(n, 1));
    minX = -Inf(n, 1);
    maxX = Inf(n, 1);
    for e = reshape(spec.States, 1, [])
        r = D.etats(trouver(D.etats, e)).rangs;
        connuX(r) = e.Known;
        P.fixe(r) = e.SteadyState;
        minX(r) = e.Min;
        maxX(r) = e.Max;
        P.dxMin(r) = e.dxMin;
        P.dxMax(r) = e.dxMax;
    end
    m = numel(u0);
    connuU = false(m, 1);
    minU = -Inf(m, 1);
    maxU = Inf(m, 1);
    for e = reshape(spec.Inputs, 1, [])
        r = D.entrees(find(strcmp({D.entrees.Block}, e.Block), 1)).rangs;
        connuU(r) = e.Known;
        minU(r) = e.Min;
        maxU(r) = e.Max;
    end
    % Les sorties : celles des Outport, puis les signaux ajoutés.
    ny = 0;
    if ~isempty(D.sorties)
        ny = max([0, D.sorties.rangs]);
    end
    plages = [];
    P.sorties = cell(1, numel(spec.Outputs));
    P.yConnu = zeros(1, 0);
    P.yVoulu = zeros(0, 1);
    P.yBorne = zeros(1, 0);
    P.yMin = zeros(0, 1);
    P.yMax = zeros(0, 1);
    for k = 1:numel(spec.Outputs)
        s = spec.Outputs(k);
        if s.Racine
            j = find(strcmp({D.sorties.Block}, s.Block), 1);
            if isempty(j) || numel(D.sorties(j).rangs) ~= s.Ny
                error('Simulink:Linearize:OperatingPointMismatch', ...
                      ['The specification does not match model ''%s'': its output ''%s'' has ' ...
                       'changed. Bring it up to date with UPDATE.'], D.nom, s.Block);
            end
            r = D.sorties(j).rangs;
        else
            plage = matlibre_sl_fonctionnement('port', D.T, s.Block, s.PortNumber);
            r = ny + numel(plages) + (1:numel(plage));
            plages = [plages, plage]; %#ok<AGROW>
        end
        P.sorties{k} = r;
        connu = reshape(s.Known, 1, []);
        P.yConnu = [P.yConnu, r(connu)];
        P.yVoulu = [P.yVoulu; s.y(connu)];
        P.yBorne = [P.yBorne, r(~connu)];
        P.yMin = [P.yMin; s.Min(~connu)];
        P.yMax = [P.yMax; s.Max(~connu)];
    end
    P.D.plages = plages;

    connu = [connuX; connuU];
    P.depart = [x0; u0];
    P.poids = ones(n + m, 1);
    if toutLibre
        % 'graddescent' : ce qui est connu devient ce dont on s'éloigne le
        % moins, le reste comptant à peine
        P.libres = (1:n + m).';
        if any(connu)
            P.poids(~connu) = 1e-4;
        end
    else
        P.libres = find(~connu);
    end
    P.cible = toutLibre;
    bas = [minX; minU];
    haut = [maxX; maxU];
    P.bas = bas(P.libres);
    P.haut = haut(P.libres);
    P.poids = P.poids(P.libres);
    P.z0 = min(max(P.depart(P.libres), P.bas), P.haut);
    depart = P.depart;
    libres = P.libres;
    P.recomposer = @(z) separer(z, depart, libres, n);
    P.contrainte = enPoignee(spec.CustomConstrFcn);
    P.cout = enPoignee(spec.CustomObjFcn);
    P.choix = {(1:n).', (1:m).', []};
    % Les fonctions de SPEC reçoivent x dans l'ordre de SPEC.STATES, u dans
    % celui de SPEC.INPUTS, y dans celui de SPEC.OUTPUTS.
    P.ordreX = zeros(1, 0);
    for e = reshape(spec.States, 1, [])
        P.ordreX = [P.ordreX, D.etats(trouver(D.etats, e)).rangs];
    end
    P.ordreY = [P.sorties{:}];
    P.choix{3} = (1:numel(P.ordreY)).';
    correspondance = enPoignee(spec.CustomMappingFcn);
    if ~isempty(correspondance)
        [P.choix{1}, P.choix{2}, P.choix{3}] = correspondance(spec);
    end
end

function f = enPoignee(f)
    if isstring(f) || ischar(f)
        if isempty(char(f))
            f = [];
        else
            f = str2func(char(f));
        end
    end
end

function [x, u] = separer(z, depart, libres, n)
    depart(libres) = z;
    x = depart(1:n);
    u = depart(n + 1:end);
end

% Les écarts à SPEC, nuls en un point qui la respecte : une égalité y est la
% différence, une borne ce dont on la dépasse.
function [e, detail] = ecarts(P, z)
    [x, u] = P.recomposer(z);
    [dx, y, g] = matlibre_sl_fonctionnement('evaluer', P.D, x, u);
    y = [y; g];
    detail = struct('dx', dx, 'y', y, 'egal', [], 'inegal', []);
    libre = ~P.fixe;
    e = [dx(P.fixe); depasse(dx(libre), P.dxMin(libre), P.dxMax(libre)); ...
         y(P.yConnu) - P.yVoulu; depasse(y(P.yBorne), P.yMin, P.yMax)];
    if ~isempty(P.contrainte)
        [detail.inegal, detail.egal] = appelerSurPoint(P, P.contrainte, x, u, y);
        e = [e; detail.egal(:); max(detail.inegal(:), 0)];
    end
end

function varargout = appelerSurPoint(P, f, x, u, y)
    x = x(P.ordreX);
    y = y(P.ordreY);
    [varargout{1:max(nargout, 1)}] = f(x(P.choix{1}), u(P.choix{2}), y(P.choix{3}));
end

function d = depasse(v, bas, haut)
    d = max(v - haut, 0) - max(bas - v, 0);
end

function J = jacobien(P, z)
    J = zeros(numel(ecarts(P, z)), numel(z));
    for k = 1:numel(z)
        h = 1e-6 * (1 + abs(z(k)));
        plus = z;
        plus(k) = min(z(k) + h, P.haut(k));
        moins = z;
        moins(k) = max(z(k) - h, P.bas(k));
        if plus(k) > moins(k)
            J(:, k) = (ecarts(P, plus) - ecarts(P, moins)) / (plus(k) - moins(k));
        end
    end
end

% Newton : à chaque tour, le plus petit pas qui annule les écarts linéarisés
% — ou, pour 'graddescent', le point le plus proche de la cible qui les
% annule —, une inconnue qui sort de ses bornes y restant fixée. Le pas se
% raccourcit tant que les écarts ne diminuent pas.
function [z, bilan] = parNewton(P, reglages, suivre)
    z = P.z0;
    e = ecarts(P, z);
    bilan = struct('iterations', 0, 'funcCount', 1, 'stepsize', 0, 'algorithm', ...
                   'Newton, minimum-norm steps with bounds');
    if suivre
        fprintf('\n Iteration  Func-count    Violation    Step size\n');
        fprintf(' %6d %11d %14.6g\n', 0, 1, max([0; abs(e)]));
    end
    while bilan.iterations < reglages.MaxIter && ~isempty(z)
        if ~P.cible && max([0; abs(e)]) <= 1e-13
            break
        end
        J = jacobien(P, z);
        bilan.funcCount = bilan.funcCount + 2 * numel(z) + 1;
        if any(~isfinite(J(:))) || any(~isfinite(e))
            break
        end
        pas = direction(P, z, e, J);
        longueur = 1;
        accepte = false;
        while longueur > 1e-10
            essai = min(max(z + longueur * pas, P.bas), P.haut);
            nouveau = ecarts(P, essai);
            bilan.funcCount = bilan.funcCount + 1;
            if isreal(nouveau) && all(isfinite(nouveau)) && ...
               (norm(nouveau) < norm(e) || (P.cible && norm(nouveau) <= reglages.TolCon * 1e-3))
                accepte = true;
                break
            end
            longueur = longueur / 2;
        end
        if ~accepte
            break
        end
        bilan.stepsize = norm(essai - z);
        bilan.iterations = bilan.iterations + 1;
        z = essai;
        e = nouveau;
        if suivre
            fprintf(' %6d %11d %14.6g %12.5g\n', bilan.iterations, bilan.funcCount, ...
                    max([0; abs(e)]), bilan.stepsize);
        end
        if bilan.stepsize <= reglages.TolX * (1 + norm(z))
            break
        end
    end
end

function pas = direction(P, z, e, J)
    n = numel(z);
    base = zeros(n, 1);
    if P.cible
        base = P.z0 - z;
    end
    pas = base;
    libre = true(n, 1);
    while any(libre)
        % minimise |poids .* (pas - base)| sous e + J*pas = 0
        q = P.poids(libre);
        reste = -(e + J * (pas .* ~libre + base .* libre));
        pas(libre) = base(libre) + pinv(J(:, libre) ./ q.') * reste ./ q;
        dehors = libre & (z + pas < P.bas - 1e-14 | z + pas > P.haut + 1e-14);
        if ~any(dehors)
            break
        end
        pas(dehors) = min(max(z(dehors) + pas(dehors), P.bas(dehors)), P.haut(dehors)) - z(dehors);
        libre = libre & ~dehors;
    end
end

function [z, bilan] = parSimplexe(P, reglages, suivre)
    dedans = @(z) min(max(z(:), P.bas), P.haut);
    affiche = 'off';
    if suivre
        affiche = 'iter';
    end
    o = optimset('Display', affiche, 'TolX', 1e-10, 'TolFun', 1e-16, ...
                 'MaxIter', max(reglages.MaxIter, 2000), 'MaxFunEvals', 20000);
    z = P.z0;
    s = struct('iterations', 0, 'funcCount', 1);
    if ~isempty(z)
        [z, ~, ~, s] = fminsearch(@(v) sum(ecarts(P, dedans(v)) .^ 2) + ...
                                       sum((v(:) - dedans(v)) .^ 2), P.z0, o);
        z = dedans(z);
    end
    bilan = struct('iterations', s.iterations, 'funcCount', s.funcCount, 'stepsize', [], ...
                   'algorithm', 'Nelder-Mead simplex direct search');
end

function [z, bilan, cout] = reduireCout(P, z, bilan, reglages)
    f = @(v) coutEn(P, v);
    if ~isempty(z)
        o = optimset('Display', 'off', 'TolCon', reglages.TolCon, 'MaxIter', reglages.MaxIter);
        [trouve, ~, ~, s] = fmincon(f, z, [], [], [], [], P.bas, P.haut, ...
                                    @(v) deal([], ecarts(P, v)), o);
        % FMINCON s'arrête à sa tolérance : un tour de plus annule les écarts
        P.z0 = min(max(trouve(:), P.bas), P.haut);
        P.cible = false;
        essai = parNewton(P, reglages, false);
        tient = @(v) max([0; abs(ecarts(P, v))]) <= reglages.TolCon;
        if tient(essai) && (f(essai) <= f(z) + 1e-9 || ~tient(z))
            z = essai;
        end
        bilan.iterations = bilan.iterations + s.iterations;
        bilan.funcCount = bilan.funcCount + s.funcCount;
    end
    cout = f(z);
end

function v = coutEn(P, z)
    [x, u] = P.recomposer(z);
    [~, y, g] = matlibre_sl_fonctionnement('evaluer', P.D, x, u);
    v = appelerSurPoint(P, P.cout, x, u, [y; g]);
end
