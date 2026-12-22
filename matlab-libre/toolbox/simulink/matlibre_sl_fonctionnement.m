function varargout = matlibre_sl_fonctionnement(action, varargin)
%MATLIBRE_SL_FONCTIONNEMENT Les états et les ports d'un point de fonctionnement.
%   D = MATLIBRE_SL_FONCTIONNEMENT('decrire',MODELE,T) compile le modèle à
%   l'instant T et décrit ce qu'un point de fonctionnement en porte :
%   D.ETATS, un élément par état nommé (Block, StateName, SampleType, Ts,
%   RANGS dans le vecteur d'état, VALEUR, MIN, MAX), rangés par chemin ;
%   D.ENTREES et D.SORTIES, un par port du modèle ; D.T, le modèle préparé.
%   Le vecteur d'état porte les états continus, puis les discrets, comme
%   celui de DLINMOD. D = MATLIBRE_SL_FONCTIONNEMENT('decrireCompile',T,C)
%   le fait d'un modèle déjà compilé (C) et préparé (T).
%   [X,U] = MATLIBRE_SL_FONCTIONNEMENT('vecteurs',D,OP) range les valeurs
%   d'un point dans ces vecteurs ; un état que D n'a pas est une erreur.
%   [DX,Y,G] = MATLIBRE_SL_FONCTIONNEMENT('evaluer',D,X,U) évalue le modèle
%   en ce point : les dérivées, l'écart x(k+1) - x(k) des états discrets,
%   les sorties, puis les signaux que désigne D.PLAGES.
%   RANGS = MATLIBRE_SL_FONCTIONNEMENT('ordre',T,BLOCS,Z) rend la place, dans
%   Z, des états des blocs discrets ; ceux d'un retard vont du plus ancien
%   au plus récent, quelle que soit la tête de son anneau.
%   K = MATLIBRE_SL_FONCTIONNEMENT('port',T,CHEMIN,PORT) rend la plage d'un
%   port de sortie dans le vecteur des signaux.
%   MATLIBRE_SL_FONCTIONNEMENT('tableau',TITRES,LIGNES,CHEMINS) affiche une
%   section d'un point, comme la montrent les pages de MathWorks.
%
%   N'y sont pas les états internes que ces pages excluent — Memory,
%   Backlash, Stateflow —, ni ceux d'un retard à longueur ou à remise
%   externe.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('m'), 'integrator', 'x', 'InitialCondition', 3);
%      D = matlibre_sl_fonctionnement('decrire', m, 0);
%      D.etats.valeur                    % 3
%
%   Voir aussi OPERPOINT, OPERSPEC, FINDOP, LINEARIZE.
    switch action
        case 'decrire'
            varargout{1} = decrire(varargin{:});
        case 'decrireCompile'
            varargout{1} = decrireCompile(varargin{:});
        case 'vecteurs'
            [varargout{1}, varargout{2}] = vecteurs(varargin{:});
        case 'evaluer'
            [varargout{1}, varargout{2}, varargout{3}] = evaluer(varargin{:});
        case 'ordre'
            varargout{1} = ordre(varargin{:});
        case 'port'
            varargout{1} = port(varargin{:});
        case 'tableau'
            tableau(varargin{:});
        otherwise
            error('MatLibre:interne', 'Unknown action ''%s''.', action);
    end
end

function D = decrire(modele, t)
    [~, ~, ~, ~, T, c] = matlibre_sl_etats(modele, t);
    D = decrireCompile(T, c);
end

function D = decrireCompile(T, c)
    % Tous les blocs discrets se mettent à jour quand on évalue le point :
    % x(k+1) - x(k) n'attend pas l'instant du bloc.
    T.groupes(:, 2) = 0;
    D = struct('T', T, 'nom', T.nom, 'nc', numel(T.x0), 'discrets', [], 'rangsZ', [], ...
               'plages', []);
    vide = struct('Block', {}, 'StateName', {}, 'SampleType', {}, 'Ts', {}, 'rangs', {}, ...
                  'valeur', {}, 'min', {}, 'max', {});
    E = vide;
    for k = T.continus
        rangs = T.xA(k):T.xB(k);
        [bas, haut] = bornes(c.p{k}, numel(rangs));
        noms = nomsEtats(c.p{k}, numel(rangs));
        for j = 1:size(noms, 1)
            r = noms{j, 2};
            E(end + 1) = struct('Block', T.chemins{k}, 'StateName', noms{j, 1}, ...
                                'SampleType', 'CSTATE', 'Ts', [0 0], 'rangs', rangs(r), ...
                                'valeur', T.x0(rangs(r)), 'min', bas(r), 'max', haut(r)); %#ok<AGROW>
        end
    end
    D.discrets = find(T.zN > 0 & ismember(T.code, [80 83 84 85 86]) & ~T.retardAvance);
    for k = D.discrets
        r = ordre(T, k, T.Z0);
        n = numel(D.rangsZ);
        D.rangsZ = [D.rangsZ, r];
        E(end + 1) = struct('Block', T.chemins{k}, 'StateName', nomDiscret(c.p{k}), ...
                            'SampleType', 'DSTATE', 'Ts', [T.periodes(k), T.decalages(k)], ...
                            'rangs', D.nc + n + (1:numel(r)), 'valeur', T.Z0(r), ...
                            'min', -Inf(numel(r), 1), 'max', Inf(numel(r), 1)); %#ok<AGROW>
    end
    if ~isempty(E)
        % Les pages montrent les états par ordre de chemin, puis de nom.
        [~, rang] = sort(strcat({E.Block}, '/', {E.StateName}));
        E = E(rang);
    end
    D.etats = E;
    D.nd = numel(D.rangsZ);

    P = struct('Block', {}, 'PortNumber', {}, 'PortDimensions', {}, 'rangs', {});
    pos = 0;
    for k = T.entreesModele
        w = T.oB(k) - T.oA(k) + 1;
        P(end + 1) = struct('Block', T.chemins{k}, 'PortNumber', numel(P) + 1, ...
                            'PortDimensions', w, 'rangs', pos + (1:w)); %#ok<AGROW>
        pos = pos + w;
    end
    D.entrees = P;
    D.nu = pos;
    P = struct('Block', {}, 'PortNumber', {}, 'PortDimensions', {}, 'rangs', {});
    pos = 0;
    for k = T.blocsSortie
        w = 0;
        if T.nIn(k) > 0
            w = T.eB(T.eD(k) + 1) - T.eA(T.eD(k) + 1) + 1;
        end
        P(end + 1) = struct('Block', T.chemins{k}, 'PortNumber', numel(P) + 1, ...
                            'PortDimensions', w, 'rangs', pos + (1:w)); %#ok<AGROW>
        pos = pos + w;
    end
    D.sorties = P;
end

% Les bornes d'un intégrateur borné sont celles de son état : la page
% d'OPERSPEC montre Min = 0 pour le niveau de watertank.
function [bas, haut] = bornes(p, n)
    bas = -Inf(n, 1);
    haut = Inf(n, 1);
    if isfield(p, 'LimitOutput') && strcmpi(char(p.LimitOutput), 'on') && ...
       isfield(p, 'LowerSaturationLimit')
        bas = double(p.LowerSaturationLimit(:)) + zeros(n, 1);
        haut = double(p.UpperSaturationLimit(:)) + zeros(n, 1);
    end
end

% Les noms d'états d'un bloc continu, et les rangs que chacun couvre.
function noms = nomsEtats(p, n)
    if isfield(p, 'StateNameX')
        noms = {strtrim(char(p.StateNameX)), 1:n / 2; ...
                strtrim(char(p.StateNameDXDT)), n / 2 + 1:n};
        if isempty([noms{:, 1}])
            noms = {'', 1:n};
        end
        return
    end
    noms = {'', 1:n};
    if ~isfield(p, 'ContinuousStateAttributes') || isempty(p.ContinuousStateAttributes)
        return
    end
    % « 'position' », ou « {'a','b'} » : un nom, ou plusieurs qui se
    % partagent les états
    donnes = p.ContinuousStateAttributes;
    if ischar(donnes) || isstring(donnes)
        mots = regexp(char(donnes), '''((?:[^'']|'''')*)''', 'tokens');
        donnes = cellfun(@(m) strrep(m{1}, '''''', ''''), mots, 'UniformOutput', false);
    end
    donnes = donnes(~cellfun(@isempty, donnes));
    if isempty(donnes) || mod(n, numel(donnes)) ~= 0
        return
    end
    part = n / numel(donnes);
    noms = cell(numel(donnes), 2);
    for j = 1:numel(donnes)
        noms(j, :) = {donnes{j}, (j - 1) * part + (1:part)};
    end
end

function nom = nomDiscret(p)
    nom = '';
    if isfield(p, 'StateName')
        nom = strtrim(char(p.StateName));
    end
end

function rangs = ordre(T, discrets, Z)
    rangs = [];
    for k = discrets
        z = T.zA(k);
        w = T.oB(k) - T.oA(k) + 1;
        if T.code(k) == 80
            L = T.P(T.pA(k));
            tete = Z(z);
            for s = 0:L - 1
                case_ = mod(tete - 1 + s, L);
                rangs = [rangs, z + 1 + case_ * w + (0:w - 1)]; %#ok<AGROW>
            end
        elseif T.code(k) == 83
            rangs = [rangs, z:z + w - 1]; %#ok<AGROW>
        else
            rangs = [rangs, z:z + T.zN(k) - 1]; %#ok<AGROW>
        end
    end
end

function [x, u] = vecteurs(D, op)
    x = [D.T.x0(:); D.T.Z0(D.rangsZ)];
    u = zeros(D.nu, 1);
    if numel(op.States) ~= numel(D.etats)
        perime(D, op);
    end
    vu = false(1, numel(D.etats));
    for e = reshape(op.States, 1, [])
        k = find(strcmp({D.etats.Block}, e.Block) & strcmp({D.etats.StateName}, e.StateName) & ...
                 strcmp({D.etats.SampleType}, e.SampleType), 1);
        if isempty(k) || numel(D.etats(k).rangs) ~= e.Nx
            perime(D, op);
        end
        vu(k) = true;
        x(D.etats(k).rangs) = e.x;
    end
    if ~all(vu)
        perime(D, op);
    end
    for e = reshape(op.Inputs, 1, [])
        k = find(strcmp({D.entrees.Block}, e.Block), 1);
        if isempty(k) || numel(D.entrees(k).rangs) ~= e.Nu
            perime(D, op);
        end
        u(D.entrees(k).rangs) = e.u;
    end
end

function perime(D, op)
    error('Simulink:Linearize:OperatingPointMismatch', ...
          ['The operating point of model ''%s'' does not have the states and inputs of ' ...
           'model ''%s''. Bring it up to date with UPDATE, or create it again.'], ...
          op.Model, D.nom);
end

function [dx, y, g] = evaluer(D, x, u)
    T = D.T;
    Z = T.Z0(:);
    Z(D.rangsZ) = x(D.nc + 1:end);
    ny = numel(T.sortiesModele);
    T.sortiesModele = [T.sortiesModele(:).', D.plages(:).'];
    [v, dc, Zn] = matlibre_sl_executer('pointHybride', T, x(1:D.nc), Z, u(:));
    dx = dc(:);
    if D.nd > 0
        Zn = Zn(:);
        dx = [dx; Zn(ordre(T, D.discrets, Zn)) - x(D.nc + 1:end)];
    end
    y = v(1:ny);
    y = y(:);
    g = v(ny + 1:end);
    g = g(:);
end

function plage = port(T, chemin, rang)
    k = find(strcmp(T.chemins, chemin), 1);
    if isempty(k)
        k = find(strcmp(T.chemins, [T.nom '/' chemin]), 1);
    end
    if isempty(k)
        error('Simulink:Commands:InvSimulinkObjectName', ...
              'Model ''%s'' has no block ''%s''.', T.nom, chemin);
    end
    if ~(isnumeric(rang) && isscalar(rang) && rang == fix(rang) && rang >= 1 && rang <= T.nOut(k))
        error('Simulink:Linearize:InvalidPort', ...
              'Block ''%s'' has %d output port(s): PORT must name one of them.', ...
              T.chemins{k}, T.nOut(k));
    end
    q = T.pd(k) + rang - 1;
    plage = T.poA(q):T.poB(q);
end

% Toutes les colonnes d'une section ont la largeur de sa plus longue case,
% le texte y est centré, l'espace de trop à droite.
function tableau(titres, lignes, chemins)
    textes = cellfun(@enTexte, vertcat(lignes{:}), 'UniformOutput', false);
    largeur = max(cellfun(@numel, [titres(:); textes(:)]));
    fprintf('%s\n', rangee(titres, largeur));
    fprintf('%s\n', rangee(repmat({repmat('_', 1, largeur)}, 1, numel(titres)), largeur));
    fprintf('%s\n', rangee(repmat({''}, 1, numel(titres)), largeur));
    for k = 1:numel(chemins)
        fprintf('(%d.) %s\n', k, chemins{k});
        for i = 1:size(lignes{k}, 1)
            fprintf('%s\n', rangee(cellfun(@enTexte, lignes{k}(i, :), 'UniformOutput', false), ...
                                   largeur));
        end
    end
end

function t = rangee(cases, largeur)
    for k = 1:numel(cases)
        reste = largeur - numel(cases{k});
        cases{k} = [repmat(' ', 1, floor(reste / 2)), cases{k}, repmat(' ', 1, ceil(reste / 2))];
    end
    t = strjoin(cases, ' ');
end

function t = enTexte(v)
    if islogical(v)
        noms = {'false', 'true'};
        t = noms{v + 1};
    else
        t = num2str(v);
    end
end
