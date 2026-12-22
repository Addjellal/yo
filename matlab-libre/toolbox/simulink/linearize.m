function [sys, linop, info] = linearize(modele, varargin)
%LINEARIZE Linéarise un modèle autour d'un point de fonctionnement.
%   SYS = LINEARIZE(MODELE,IO) linéarise le modèle autour de son état
%   initial, des entrées aux sorties que désignent les points IO de
%   LINIO, et rend un modèle d'état SS. Une 'input' ajoute une
%   perturbation au signal, une 'output' le mesure, une coupure ouvre la
%   boucle : c'est ainsi qu'on lit, sur le schéma d'une boucle fermée, le
%   procédé seul, la boucle ouverte, ou la sensibilité.
%   SYS = LINEARIZE(MODELE) linéarise des blocs INPORT aux blocs OUTPORT
%   du modèle, comme LINMOD.
%   SYS = LINEARIZE(MODELE,'modele/bloc') isole un bloc ou un sous-système :
%   de ses ports d'entrée à ses ports de sortie, sans le reste du modèle.
%
%   Ces arguments suivent, dans n'importe quel ordre :
%      OP          un point de FINDOP ou d'OPERPOINT, autour duquel
%                  linéariser
%      T           un instant : le modèle se simule jusque-là, et se
%                  linéarise au point où il se trouve
%      PARAM       une structure à champs Name et Value : la valeur que
%                  prend une variable pendant le calcul
%      OPTIONS     les réglages de LINEARIZEOPTIONS
%      'StateOrder',ORDRE
%                  les états mis en premier, par leur nom ou le chemin de
%                  leur bloc, dans une cellule
%
%   [SYS,LINOP,INFO] = LINEARIZE(...) rend aussi le point où l'on a
%   linéarisé, un OPCOND.OPERATINGPOINT, et INFO, dont le champ Offsets
%   porte les valeurs de x, dx, u et y en ce point quand l'option
%   StoreOffsets vaut 'struct'.
%
%   MODELE est le nom d'un modèle de la session, ou un modèle par valeur.
%   Un point se pose sur n'importe quel bloc, sous-systèmes compris, par
%   son chemin : 'modele/regulateur/gain'. Les points posés sur un même
%   signal se suivent dans l'ordre où on les donne.
%
%   Le calcul est celui de LINMOD, sur le modèle où chaque point est
%   devenu ce qu'il dit : il est donc exact, à l'arrondi près, sur un
%   modèle linéaire. Un modèle à états discrets se linéarise par DLINMOD,
%   à la période de ses blocs discrets, et SYS est échantillonné. Les états
%   qui ne pèsent pas sur le transfert demandé sont retirés, sauf si
%   l'option BlockReduction vaut 'off'.
%
%   Ce que LINEARIZE ne fait pas : rendre plusieurs modèles à la fois —
%   MatLibre n'a pas de tableau de modèles ; une boucle sur les points de
%   FINDOP les donne un à un — ; remplacer un bloc par un modèle linéaire ;
%   linéariser un modèle à plusieurs périodes.
%
%   Exemple :
%      bdclose('all');
%      new_system('boucle');
%      add_block('simulink/Sources/Step', 'boucle/consigne');
%      add_block('simulink/Math Operations/Sum', 'boucle/ecart', 'Inputs', '+-');
%      add_block('simulink/Math Operations/Gain', 'boucle/regul', 'Gain', '4');
%      add_block('simulink/Continuous/Transfer Fcn', 'boucle/procede', ...
%                'Numerator', '1', 'Denominator', '[1 2 1]');
%      add_line('boucle', {'consigne/1', 'ecart/1', 'regul/1', 'procede/1'}, ...
%               {'ecart/1', 'regul/1', 'procede/1', 'ecart/2'});
%      io(1) = linio('boucle/consigne', 1, 'input');
%      io(2) = linio('boucle/procede', 1, 'output');
%      ferme = linearize('boucle', io);
%      dcgain(ferme)                            % 0.8 : 4/(1+4)
%      io(1) = linio('boucle/regul', 1, 'openinput');
%      procede = linearize('boucle', io);
%      dcgain(procede)                          % 1 : le procédé seul
%      seul = linearize('boucle', 'boucle/procede');
%      dcgain(seul)                             % 1 : le même, isolé
%      bdclose('all');
%
%   Voir aussi LINIO, FINDOP, OPERPOINT, LINEARIZEOPTIONS, LINMOD, SS.
    [io, chemin, op, instants, parametres, options, ordre] = lire(varargin);
    if ~isempty(parametres)
        if prod(matlibre_sl_variation('grille', parametres)) > 1
            unSeul('parameter values');
        end
    end
    if numel(instants) > 1
        unSeul('snapshot times');
    elseif numel(op) > 1
        unSeul('operating points');
    end
    poses = matlibre_sl_variation('poser', modele, parametres, 1);
    try
        [sys, linop, info] = autour(modele, io, chemin, op, instants, options, ordre);
    catch erreur
        matlibre_sl_variation('retablir', poses);
        rethrow(erreur);
    end
    matlibre_sl_variation('retablir', poses);
end

function [sys, linop, info] = autour(modele, io, chemin, op, instants, options, ordre)
    if ~isempty(instants)
        op = findop(modele, instants);
    end
    [compile, valeur] = matlibre_sl_modeleValeur(modele);
    if isempty(op)
        linop = opcond.OperatingPoint(valeur, ...
                                      matlibre_sl_fonctionnement('decrire', compile, 0), 0);
    else
        linop = copy(op);
    end
    if ~strcmp(options.LinearizationAlgorithm, 'blockbyblock')
        io = [];       % « ignore analysis points » : d'Inport en Outport
        chemin = '';
    end
    [sys, decalages] = calculer(compile, io, chemin, linop, options, ordre);
    info = struct('Offsets', [], 'Advisor', []);
    if strcmp(options.StoreOffsets, 'struct')
        info.Offsets = decalages;
    end
end

function unSeul(quoi)
    error('Simulink:Linearize:ModelArrayUnsupported', ...
          ['LINEARIZE returns one model: MatLibre has no array of models. Call it in a loop, ' ...
           'once for each of the %s.'], quoi);
end

% Les arguments qui suivent le modèle, reconnus à leur nature : la page les
% permet dans n'importe quel ordre.
function [io, chemin, op, instants, parametres, options, ordre] = lire(arguments_)
    io = [];
    chemin = '';
    op = [];
    instants = [];
    parametres = [];
    options = linearizeOptions();
    ordre = {};
    k = 1;
    while k <= numel(arguments_)
        a = arguments_{k};
        k = k + 1;
        if ischar(a) || isstring(a)
            if strcmpi(char(a), 'StateOrder')
                if k > numel(arguments_)
                    error('Simulink:Linearize:InvalidStateOrder', ...
                          'StateOrder must be followed by a cell array of state names.');
                end
                ordre = arguments_{k};
                k = k + 1;
                if ~iscell(ordre)
                    ordre = cellstr(ordre);
                end
            else
                chemin = char(a);
            end
        elseif isa(a, 'opcond.OperatingPoint')
            op = a;
        elseif isa(a, 'opcond.LinearizeOptions')
            options = a;
        elseif isstruct(a) && all(isfield(a, {'Block', 'PortNumber', 'Type'}))
            io = a;
        elseif isstruct(a) && all(isfield(a, {'Name', 'Value'}))
            if any(contains(cellstr(char(a.Name)), '/'))
                error('Simulink:Linearize:BlockSubstitutionUnsupported', ...
                      ['LINEARIZE does not replace a block with a linear model: it takes no ' ...
                       'block substitution.']);
            end
            parametres = a;
        elseif isnumeric(a) && isempty(a)
            continue
        elseif isnumeric(a) && isvector(a) && isreal(a)
            instants = double(a);
        elseif k == 2
            error('Simulink:Linearize:InvalidIO', ...
                  ['LINEARIZE(MODEL,IO): IO must be a vector of analysis points, as ' ...
                   'returned by LINIO.']);
        else
            error('Simulink:Linearize:InvalidArgument', ...
                  ['LINEARIZE takes analysis points (LINIO), a block path, an operating point ' ...
                   '(FINDOP), a snapshot time, a parameter value, options ' ...
                   '(LINEARIZEOPTIONS), and ''StateOrder''.']);
        end
    end
end

function [sys, decalages] = calculer(modele, io, chemin, op, options, ordreVoulu)
    pleins = strcmp(options.UseFullBlockNameLabels, 'on');
    nomModele = char(modele.nom);
    if isempty(io) && isempty(chemin)
        s = lineariser(modele, op, options, []);
        s.InputName = nomsDesPorts(s.D.entrees, pleins);
        s.OutputName = nomsDesPorts(s.D.sorties, pleins);
        [sys, decalages] = enModele(s, options, ordreVoulu);
        return
    end
    % Le modèle déplié : un point se pose alors sur n'importe quel bloc,
    % où qu'il soit, comme sur un bloc du premier niveau.
    plat = matlibre_sl_aplatir(modele);
    if ~isempty(chemin)
        [plat, io] = isoler(plat, modele, chemin);
    end
    D = matlibre_sl_fonctionnement('decrire', plat, op.Time);
    [x, u] = matlibre_sl_fonctionnement('vecteurs', D, op);
    c = matlibre_sl_compiler(plat, struct('silencieux', true, 'tFinal', 0));
    avant = matlibre_sl_executer('preparer', c);
    noms = cellfun(@(b) char(b.nom), plat.blocs, 'UniformOutput', false);
    liens = matlibre_sl_liens(plat);
    % les liens qu'un point a posés vers ses sorties ne se déplacent plus
    mesures = false(size(liens, 1), 1);
    [rangEntree, rangSortie] = derniersPorts(plat);
    tetes = zeros(0, 4);          % [bloc, port, bloc de tête, port de tête]
    nomsEntrees = {};
    nomsSorties = {};
    uPoint = zeros(0, 1);
    yPoint = zeros(0, 1);
    nEntrees = 0;
    nSorties = 0;
    for k = 1:numel(io)
        if isfield(io, 'Active') && strcmpi(char(io(k).Active), 'off')
            continue
        end
        ouverture = 'off';
        if isfield(io, 'OpenLoop') && ~isempty(io(k).OpenLoop)
            ouverture = io(k).OpenLoop;
        end
        etapes = matlibre_sl_pointanalyse('etapes', io(k).Type, ouverture);
        if isempty(etapes)
            continue
        end
        [a, p, dims, periode] = signalDe(c, noms, nomModele, io(k));
        largeur = prod(dims);
        % ce que vaut le signal au point de fonctionnement
        D.plages = matlibre_sl_fonctionnement('port', D.T, [nomModele '/' noms{a}], p);
        [~, ~, valeur] = matlibre_sl_fonctionnement('evaluer', D, x, u);
        voies = nomsDesVoies(plat.blocs{a}, p, largeur, io(k), pleins, nomModele);
        % la tête du signal : là où les points déjà posés l'ont menée
        t = find(tetes(:, 1) == a & tetes(:, 2) == p, 1);
        if isempty(t)
            tetes(end + 1, :) = [a, p, a, p]; %#ok<AGROW>
            t = size(tetes, 1);
        end
        tete = tetes(t, 3:4);
        aval = find(liens(:, 1) == tete(1) & liens(:, 4) == tete(2) & ~mesures);
        for q = 1:numel(etapes)
            switch etapes{q}
                case 'mesurer'
                    rangSortie = rangSortie + 1;
                    [plat, y] = poser(plat, 'outport', 'y', 'Port', rangSortie);
                    liens(end + 1, :) = [tete(1), y, 1, tete(2)]; %#ok<AGROW>
                    mesures(end + 1, 1) = true; %#ok<AGROW>
                    nomsSorties = [nomsSorties, voies]; %#ok<AGROW>
                    nSorties = nSorties + largeur;
                    yPoint = [yPoint; valeur]; %#ok<AGROW>
                case 'couper'
                    % Un gain nul plutôt qu'une constante : le signal coupé
                    % garde ses dimensions, son type et sa cadence, et ce
                    % qui en hérite en aval ne change pas.
                    [plat, z] = poser(plat, 'gain', 'coupure', 'Gain', 0);
                    liens(end + 1, :) = [tete(1), z, 1, tete(2)]; %#ok<AGROW>
                    mesures(end + 1, 1) = false; %#ok<AGROW>
                    tete = [z, 1];
                    if any(valeur ~= 0)
                        % « It does not change the operating point » : ce qui
                        % suit garde la valeur du signal en ce point
                        [plat, b] = poser(plat, 'bias', 'point', 'Bias', reshape(valeur, dims));
                        liens(end + 1, :) = [z, b, 1, 1]; %#ok<AGROW>
                        mesures(end + 1, 1) = false; %#ok<AGROW>
                        tete = [b, 1];
                    end
                case 'ajouter'
                    rangEntree = rangEntree + 1;
                    [plat, e] = poser(plat, 'inport', 'u', 'Port', rangEntree, ...
                                      'PortDimensions', dimensionsDePort(dims));
                    % la somme tourne à la période du signal : l'entrée,
                    % continue, ne l'entraîne pas à la sienne
                    [plat, s] = poser(plat, 'sum', 'somme', 'Signs', '++', periode{:});
                    liens(end + 1:end + 2, :) = [tete(1), s, 1, tete(2); e, s, 2, 1]; %#ok<AGROW>
                    mesures(end + 1:end + 2, 1) = false; %#ok<AGROW>
                    tete = [s, 1];
                    nomsEntrees = [nomsEntrees, voies]; %#ok<AGROW>
                    nEntrees = nEntrees + largeur;
                    uPoint = [uPoint; valeur]; %#ok<AGROW>
            end
        end
        liens(aval, 1) = tete(1);
        liens(aval, 4) = tete(2);
        tetes(t, 3:4) = tete;
    end
    if nEntrees == 0 || nSorties == 0
        error('Simulink:Linearize:NoIO', ...
              ['LINEARIZE(MODEL,IO): the active analysis points must include at least ' ...
               'one input and one output; they have %d input channel(s) and %d output ' ...
               'channel(s).'], ...
              nEntrees, nSorties);
    end
    plat.liens = liens;
    s = lineariser(plat, op, options, avant);
    % les ports posés ici sont les derniers : les ports du modèle, restés
    % en place, tiennent les premières colonnes et les premières lignes
    colonnes = size(s.b, 2) - nEntrees + 1:size(s.b, 2);
    lignes = size(s.c, 1) - nSorties + 1:size(s.c, 1);
    s.b = s.b(:, colonnes);
    s.c = s.c(lignes, :);
    s.d = s.d(lignes, colonnes);
    s.y = yPoint;
    % la perturbation part de zéro : ce que vaut l'entrée est la valeur du
    % signal où elle s'ajoute
    s.u = uPoint;
    s.InputName = nomsEntrees;
    s.OutputName = nomsSorties;
    [sys, decalages] = enModele(s, options, ordreVoulu);
end

% Isoler un bloc : ses ports d'entrée se coupent du reste, ses ports de
% sortie se mesurent. Un sous-système déplié garde un bloc par port.
function [plat, io] = isoler(plat, modele, chemin)
    nomModele = char(modele.nom);
    prefixe = [nomModele '/'];
    if strncmp(chemin, prefixe, numel(prefixe))
        chemin = chemin(numel(prefixe) + 1:end);
    end
    noms = cellfun(@(b) char(b.nom), plat.blocs, 'UniformOutput', false);
    a = find(strcmp(noms, chemin), 1);
    if isempty(a)
        error('Simulink:Commands:InvSimulinkObjectName', ...
              'Model ''%s'' has no block ''%s''.', nomModele, chemin);
    end
    T = matlibre_sl_executer('preparer', matlibre_sl_compiler(plat, ...
                             struct('silencieux', true, 'tFinal', 0)));
    k = find(strcmp(T.chemins, [prefixe chemin]), 1);
    io = linio([prefixe chemin], 1);
    io = io([]);
    dedans = portsDedans(modele, chemin);
    if iscell(dedans)
        for j = 1:numel(dedans)
            io(end + 1) = linio([prefixe chemin '/' dedans{j}], 1, 'openinput'); %#ok<AGROW>
        end
    else
        liens = matlibre_sl_liens(plat);
        for j = 1:T.nIn(k)
            % un gain unité devant le port : le point s'y pose, sans toucher
            % aux autres blocs que ce signal nourrit
            nom = sprintf('%s_in%d', chemin, j);
            while any(strcmp(noms, nom))
                nom = [nom '_']; %#ok<AGROW>
            end
            [plat, g] = poser(plat, 'gain', 'port', 'Gain', 1);
            plat.blocs{g}.nom = nom;
            noms{g} = nom;
            vers = find(liens(:, 2) == a & liens(:, 3) == j, 1);
            if ~isempty(vers)
                liens(end + 1, :) = [liens(vers, 1), g, 1, liens(vers, 4)]; %#ok<AGROW>
                liens(vers, [1 4]) = [g, 1];
            else
                liens(end + 1, :) = [g, a, j, 1]; %#ok<AGROW>
            end
            io(end + 1) = linio([prefixe nom], 1, 'openinput'); %#ok<AGROW>
        end
        plat.liens = liens;
    end
    for j = 1:T.nOut(k)
        io(end + 1) = linio([prefixe chemin], j, 'openoutput'); %#ok<AGROW>
    end
end

% Les Inport d'un sous-système, dans l'ordre de ses ports ; [] pour un bloc
% simple.
function noms = portsDedans(modele, chemin)
    noms = [];
    try
        sous = matlibre_sl_dedans(modele, chemin);
    catch
        return
    end
    blocs = sous.blocs(cellfun(@(b) strcmp(b.type, 'inport'), sous.blocs));
    rang = zeros(1, numel(blocs));
    for k = 1:numel(blocs)
        rang(k) = 1;
        if isfield(blocs{k}.parametres, 'Port')
            rang(k) = str2double(num2str(blocs{k}.parametres.Port));
        end
    end
    [~, ordre] = sort(rang);
    noms = cellfun(@(b) char(b.nom), blocs(ordre), 'UniformOutput', false);
end

% La linéarisation, à l'état et à l'instant du point : LINMOD, ou DLINMOD à
% la période des blocs discrets s'il y en a. AVANT est le modèle préparé avant
% que des ports s'y posent, dont les états discrets doivent garder leur période.
function s = lineariser(modele, op, options, avant)
    D = matlibre_sl_fonctionnement('decrire', modele, op.Time);
    if ~isempty(avant)
        memesEtatsDiscrets(avant, D.T, char(modele.nom));
    end
    [x, u] = matlibre_sl_fonctionnement('vecteurs', D, op);
    [dx, y] = matlibre_sl_fonctionnement('evaluer', D, x, u);
    T = D.T;
    T.Z0(D.rangsZ) = x(D.nc + 1:end);
    para = [0 0 options.NumericalPertRel];
    discrets = find(T.zN > 0 & ismember(T.code, [80 83 84 85 86]));
    % un bloc discret que seules des constantes alimentent ne se met jamais à
    % jour : sa période est infinie, son état une constante
    gele = strcmp(options.IgnoreDiscreteStates, 'on') || all(isinf(T.periodes(discrets)));
    if ~isempty(discrets) && ~gele
        s = dlinmod(T, max(T.periodes(discrets)), x, u, para);
        s.Ts = max(T.periodes(discrets));
        etats = D.etats;
    else
        s = linmod(T, x(1:D.nc), u, para);
        s.Ts = 0;
        x = x(1:D.nc);
        etats = D.etats(strcmp({D.etats.SampleType}, 'CSTATE'));
    end
    s.D = D;
    s.x = x;
    s.y = y;
    s.u = u;
    s.dx = dx(1:numel(x));
    if s.Ts > 0
        s.dx(D.nc + 1:end) = s.dx(D.nc + 1:end) + x(D.nc + 1:end);
    end
    % le nom court d'un état, et son bloc
    n = numel(x);
    s.StateName = cell(1, n);
    s.StatePath = cell(1, n);
    s.StateBlock = cell(1, n);
    pleins = strcmp(options.UseFullBlockNameLabels, 'on');
    for e = reshape(etats, 1, [])
        plein = e.Block;
        court = nomCourt(e.Block);
        if ~isempty(e.StateName)
            plein = [e.Block '/' e.StateName];
            court = e.StateName;
        end
        nom = court;
        if pleins
            nom = plein;
        end
        for i = 1:numel(e.rangs)
            suffixe = '';
            if numel(e.rangs) > 1
                suffixe = sprintf('(%d)', i);
            end
            s.StateName{e.rangs(i)} = [nom suffixe];
            s.StatePath{e.rangs(i)} = {e.Block, plein, court, [plein suffixe], [court suffixe]};
            s.StateBlock{e.rangs(i)} = e.Block;
        end
    end
end

function n = nomCourt(chemin)
    % « // » est une barre dans le nom d'un bloc, « / » sépare
    morceaux = regexp(strrep(chemin, '//', char(1)), '/', 'split');
    n = strrep(morceaux{end}, char(1), '/');
end

function noms = nomsDesPorts(ports, pleins)
    noms = {};
    for p = reshape(ports, 1, [])
        base = nomCourt(p.Block);
        if pleins
            base = p.Block;
        end
        if numel(p.rangs) == 1
            noms{end + 1} = base; %#ok<AGROW>
        else
            for i = 1:numel(p.rangs)
                noms{end + 1} = sprintf('%s(%d)', base, i); %#ok<AGROW>
            end
        end
    end
end

function [sys, decalages] = enModele(s, options, ordreVoulu)
    n = size(s.a, 1);
    garde = 1:n;
    if strcmp(options.BlockReduction, 'on')
        garde = find(contribuent(s.a, s.b, s.c));
    end
    garde = ordonner(garde, s.StatePath, ordreVoulu);
    s.a = s.a(garde, garde);
    s.b = s.b(garde, :);
    s.c = s.c(:, garde);
    noms = s.StateName(garde);
    if s.Ts > 0
        sys = ss(s.a, s.b, s.c, s.d, s.Ts);
    else
        sys = ss(s.a, s.b, s.c, s.d);
    end
    if options.SampleTime >= 0 && options.SampleTime ~= s.Ts
        [sys, noms] = changerPeriode(sys, options, noms);
    end
    sys.InputName = s.InputName;
    sys.OutputName = s.OutputName;
    if numel(noms) == size(sys.A, 1) && ~isempty(noms)
        sys.StateName = noms;
    end
    decalages = struct('dx', s.dx(garde), 'x', s.x(garde), 'u', s.u, 'y', s.y, ...
                       'OutputName', {reshape(s.OutputName, [], 1)}, ...
                       'InputName', {reshape(s.InputName, [], 1)}, ...
                       'StateName', {reshape(s.StateName(garde), [], 1)}, 'Ts', s.Ts);
end

function [sys, noms] = changerPeriode(sys, options, noms)
    methode = options.RateConversionOptions.Method;
    arguments_ = {methode};
    if strcmp(methode, 'prewarp')
        arguments_{2} = options.RateConversionOptions.PrewarpFrequency;
    end
    if ~isempty(sys.A)
        if sys.Ts == 0
            sys = c2d(sys, options.SampleTime, arguments_{:});
        elseif options.SampleTime == 0
            sys = d2c(sys, arguments_{:});
        else
            sys = d2d(sys, options.SampleTime, arguments_{:});
        end
    elseif options.SampleTime == 0
        sys = ss(sys.D);
    else
        sys = ss(sys.A, sys.B, sys.C, sys.D, options.SampleTime);
    end
    if ~strcmp(methode, 'zoh')
        noms = repmat({'?'}, 1, size(sys.A, 1));
    end
end

% Les états qu'une entrée atteint et qu'une sortie voit, par les seules
% places non nulles de A, B et C : les autres sont sur un chemin mort.
function oui = contribuent(a, b, c)
    lie = a ~= 0;
    oui = suivre(any(b ~= 0, 2), lie) & suivre(any(c ~= 0, 1).', lie.');
end

function vu = suivre(vu, lie)
    avant = -1;
    while nnz(vu) ~= avant
        avant = nnz(vu);
        vu = vu | any(lie(:, vu), 2);
    end
end

% Les états nommés viennent en premier, dans l'ordre donné ; les autres
% suivent dans le leur.
function garde = ordonner(garde, chemins, voulu)
    pris = zeros(1, 0);
    garde = reshape(garde, 1, []);
    for k = 1:numel(voulu)
        nom = char(voulu{k});
        trouve = garde(cellfun(@(c) any(strcmp(c, nom)), chemins(garde)));
        if isempty(trouve) && ~any(cellfun(@(c) any(strcmp(c, nom)), chemins))
            error('Simulink:Linearize:InvalidStateOrder', ...
                  'StateOrder: ''%s'' is neither a state nor a block with states.', nom);
        end
        pris = [pris, trouve(~ismember(trouve, pris))]; %#ok<AGROW>
    end
    garde = [pris, garde(~ismember(garde, pris))];
end

% Le bloc déplié et le port qu'un point désigne, et les dimensions du
% signal qui en part.
function [a, p, dims, periode] = signalDe(c, noms, nomModele, point)
    chemin = char(point.Block);
    a = find(strcmp(noms, chemin), 1);
    prefixe = [nomModele '/'];
    if isempty(a) && strncmp(chemin, prefixe, numel(prefixe))
        chemin = chemin(numel(prefixe) + 1:end);
        a = find(strcmp(noms, chemin), 1);
    end
    k = find(strcmp(c.chemins, [prefixe chemin]), 1);
    if isempty(a) || isempty(k)
        error('Simulink:Commands:InvSimulinkObjectName', ...
              ['The analysis point refers to block ''%s'', which model ''%s'' does not have. ' ...
               'A block of a referenced model cannot hold an analysis point.'], ...
              char(point.Block), nomModele);
    end
    p = double(point.PortNumber);
    if ~(isscalar(p) && p >= 1 && p == fix(p) && p <= c.nOut(k))
        error('Simulink:Linearize:InvalidPort', ...
              ['The analysis point is on output port %g of block ''%s'', which ' ...
               'has %d.'], p, char(point.Block), c.nOut(k));
    end
    dims = c.dims{c.portDebut(k) + p - 1};
    if isempty(dims)
        dims = [1 1];
    end
    % la période du signal, quand il est échantillonné : un réglage
    % SampleTime, prêt à poser
    periode = {};
    if isfinite(c.cadence(k)) && c.cadence(k) > 0
        periode = {'SampleTime', [c.cadence(k), c.decalage(k)]};
    end
end

% Les points posés ne doivent rien changer aux états discrets du modèle :
% un bloc qui héritait sa période d'un signal et en changerait rendrait
% une autre linéarisation, sans le dire.
function memesEtatsDiscrets(avant, apres, nomModele)
    for k = find(avant.zN > 0)
        j = find(strcmp(apres.chemins, avant.chemins{k}), 1);
        if isempty(j)
            continue
        end
        pa = avant.periodes(k);
        pb = apres.periodes(j);
        memePeriode = pa == pb || (isfinite(pa) && isfinite(pb) && ...
                                   abs(pa - pb) <= 1e-9 * max(abs(pa), abs(pb)));
        if apres.zN(j) ~= avant.zN(k) || ~memePeriode
            error('Simulink:Linearize:SampleTimeChanged', ...
                  ['An analysis point changes the sample time of block ''%s'' of model ''%s'', ' ...
                   'which inherits it from its input: it goes from %g to %g. Give the block its ' ...
                   'sample time (SampleTime), and the linearization will match the model.'], ...
                  avant.chemins{k}, nomModele, pa, pb);
        end
    end
end

% PortDimensions, comme un Inport l'attend : une largeur pour un vecteur,
% [lignes colonnes] pour une matrice.
function d = dimensionsDePort(dims)
    if prod(dims) == 1
        d = 1;
    elseif any(dims == 1) && numel(dims) == 2
        d = prod(dims);
    else
        d = dims;
    end
end

% Le rang du dernier Inport et du dernier Outport du modèle : les ports
% qu'on ajoute prennent la suite, et LINMOD les range donc après eux.
function [entree, sortie] = derniersPorts(modele)
    entree = 0;
    sortie = 0;
    for k = 1:numel(modele.blocs)
        b = modele.blocs{k};
        if ~any(strcmp(b.type, {'inport', 'outport'}))
            continue
        end
        rang = 1;
        if isfield(b.parametres, 'Port')
            rang = b.parametres.Port;
            if ischar(rang) || isstring(rang)
                rang = str2double(rang);
            end
            if ~(isnumeric(rang) && isscalar(rang) && isfinite(rang))
                rang = 1;
            end
        end
        if strcmp(b.type, 'inport')
            entree = max(entree, double(rang)) + (double(rang) <= entree);
        else
            sortie = max(sortie, double(rang)) + (double(rang) <= sortie);
        end
    end
end

% Poser un bloc sous un nom libre ; rend son rang.
function [modele, k] = poser(modele, type, racine, varargin)
    pris = cellfun(@(b) char(b.nom), modele.blocs, 'UniformOutput', false);
    n = 1;
    while any(strcmp(pris, sprintf('linearize_%s%d', racine, n)))
        n = n + 1;
    end
    modele = add_block(modele, type, sprintf('linearize_%s%d', racine, n), varargin{:});
    k = numel(modele.blocs);
end

% Les noms des voies d'un point : celui du signal s'il en porte un, sinon
% celui du bloc — son chemin entier si PLEINS — ; une voie par élément.
function voies = nomsDesVoies(bloc, port, largeur, point, pleins, nomModele)
    base = '';
    try
        base = char(matlibre_sl_signaux('nom', bloc, port));
    catch
    end
    if pleins
        base = char(point.Block);
        if ~strncmp(base, [nomModele '/'], numel(nomModele) + 1)
            base = [nomModele '/' base];
        end
    elseif isempty(base)
        base = nomCourt(char(point.Block));
    end
    if largeur == 1
        voies = {base};
        return
    end
    voies = cell(1, largeur);
    for i = 1:largeur
        voies{i} = sprintf('%s(%d)', base, i);
    end
end
