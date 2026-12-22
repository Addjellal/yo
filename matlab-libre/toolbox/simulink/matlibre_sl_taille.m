function varargout = matlibre_sl_taille(action, varargin)
%MATLIBRE_SL_TAILLE Les signaux de taille variable d'un modèle compilé.
%   C = MATLIBRE_SL_TAILLE('propager',C) cherche, dans le modèle C que
%   MATLIBRE_SL_COMPILER prépare, les signaux dont la taille change en
%   cours de simulation. Leurs dimensions compilées, C.dims, sont leurs
%   dimensions maximales. C reçoit :
%      varSize      par port de sortie, vrai s'il change de taille ;
%      tailleLibre  vrai si elle peut changer à n'importe quel pas, faux si
%                   elle ne change que quand un sous-système reprend ;
%      nVar         par bloc, vrai s'il lit ou rend un tel signal ;
%      propage      par garde de sous-système, ce qui lui fait relire les
%                   tailles : 0 chaque pas, 1 l'activation, 2 le premier
%                   appel, 3 le port Reset (PropagateVarSize) ;
%      gardeTaille  par bloc, la garde la plus proche qui fige ses tailles.
%   Un bloc que Simulink ne donne pas pour capable de lire ces signaux est
%   refusé en le nommant.
%
%   C = MATLIBRE_SL_TAILLE('places',C) range à la suite des valeurs, dans
%   le tampon V, les dimensions du moment de chaque signal de taille
%   variable : C.tA(GP) est la place du premier nombre, deux par élément
%   de bus, C.feuilles{GP} une ligne [début, largeur, lignes, colonnes] par
%   élément.
%
%   MATLIBRE_SL_TAILLE('periodes',C) vérifie que chacun est discret.
%
%   M = MATLIBRE_SL_TAILLE('copies',C,K) dit où un bloc qui laisse passer
%   ses signaux prend les dimensions du moment de ses sorties.
%
%   [VALEURS,TAILLES,MAXIMUM] = MATLIBRE_SL_TAILLE('lire',S,N,BLOC) lit un
%   signal de taille variable, à la forme que Simulink journalise : S.values
%   à la taille maximale, S.valueDimensions une ligne par instant. TAILLES
%   et MAXIMUM sont vides pour un signal de taille fixe.
%
%   LISTE = MATLIBRE_SL_TAILLE('sorties',V,BLOC) lit le paramètre
%   VariableSizeOutputs d'un MATLAB Function : une ligne {nom, [m n]} par
%   sortie de taille variable, [m n] sa taille maximale.
%
%   [VALEURS,TAILLES] = MATLIBRE_SL_TAILLE('journal',TOUT,R,RANGS,TYPE) met
%   un relevé à la forme que Simulink journalise : VALEURS à la taille
%   maximale, complétées par des NaN — des zéros pour un type qui n'en a
%   pas —, et TAILLES, une ligne par instant (valueDimensions). L'action
%   'serie' en fait la timetable d'un Dataset, une cellule par instant.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('m'), 'constant', 'c', 'Value', 2);
%      c = matlibre_sl_compiler(m, struct('silencieux', true));
%      c.varSize                              % false : une taille fixe
%
%   Voir aussi SIM, MATLIBRE_SL_COMPILER, MATLIBRE_SL_EXECUTER.
    switch action
        case 'propager'
            varargout{1} = propager(varargin{1});
        case 'places'
            varargout{1} = places(varargin{1});
        case 'periodes'
            verifierPeriodes(varargin{1});
        case 'sorties'
            varargout{1} = sortiesVariables(varargin{:});
        case 'copies'
            varargout{1} = copies(varargin{:});
        case 'elements'
            varargout{1} = lesFeuilles(varargin{:});
        case 'lire'
            [varargout{1:3}] = lire(varargin{:});
        case 'journal'
            [varargout{1:2}] = journal(varargin{:});
        case 'serie'
            varargout{1} = enSerie(varargin{:});
        otherwise
            error('Simulink:Taille:Action', 'Action inconnue : %s.', char(action));
    end
end

% Les ports qui changent de taille : ceux des blocs qui en créent, puis, de
% proche en proche, ceux des blocs qui les lisent.
function c = propager(c)
    n = c.n;
    c.varSize = false(1, c.nPorts);
    c.tailleLibre = false(1, c.nPorts);
    c.nVar = false(1, n);
    c.propage = zeros(1, n);
    c.gardeTaille = zeros(1, n);
    c.avantGarde = cell(1, n);
    c.tA = zeros(1, c.nPorts);
    c.feuilles = cell(1, c.nPorts);
    for k = 1:n
        for q = find(sourceDeTaille(c, k))
            c.varSize(c.portDebut(k) + q - 1) = true;
        end
    end
    if ~any(c.varSize)
        verifierPorts(c);
        return
    end
    c.tailleLibre = c.varSize;
    for k = find(strcmp(c.types, 'garde'))
        c.propage(k) = quandPropager(c.p{k});
    end
    for k = 1:n
        g = c.garde(k);
        while g > 0 && c.propage(g) == 0
            g = c.garde(g);
        end
        c.gardeTaille(k) = g;
    end
    change = true;
    while change
        change = false;
        for k = 1:n
            e = c.entrees{k};
            lus = e(e > 0);
            if ~any(c.varSize(lus))
                continue
            end
            sorties = sortiesQuiSuivent(c, k);
            libre = false;
            for gp = lus(c.varSize(lus))
                libre = libre || entreeLibre(c, k, gp);
            end
            for q = find(sorties)
                gp = c.portDebut(k) + q - 1;
                if ~c.varSize(gp) || (libre && ~c.tailleLibre(gp))
                    c.varSize(gp) = true;
                    c.tailleLibre(gp) = c.tailleLibre(gp) || libre;
                    change = true;
                end
            end
        end
    end
    for k = 1:n
        e = c.entrees{k};
        lus = e(e > 0);
        ports = c.portDebut(k) + (0:c.nOut(k) - 1);
        c.nVar(k) = any(c.varSize(lus)) || any(c.varSize(ports));
        if c.nVar(k)
            verifierBloc(c, k);
        end
    end
    verifierPorts(c);
    % une garde qui fige les tailles les lit à ses entrées : elle calcule
    % après les blocs du dehors qui les donnent
    for k = find(c.gardeTaille > 0)
        e = c.entrees{k};
        for gp = e(e > 0)
            if ~c.varSize(gp)
                continue
            end
            g = c.gardeTaille(k);
            while g > 0 && ~estDans(c, c.proprio(gp), g)
                c.avantGarde{g} = union(c.avantGarde{g}, gp);
                g = c.garde(g);
                while g > 0 && c.propage(g) == 0
                    g = c.garde(g);
                end
            end
        end
    end
end

% Les sorties dont le bloc K fait lui-même varier la taille.
function s = sourceDeTaille(c, k)
    s = false(1, c.nOut(k));
    p = c.p{k};
    switch c.types{k}
        case {'switch', 'multiportswitch'}
            % un Multiport Switch à une seule entrée de données en choisit un
            % élément : sa sortie est un scalaire
            s(:) = isfield(p, 'AllowDiffInputSizes') && ...
                   strcmp(p.AllowDiffInputSizes, 'on') && c.nIn(k) > 2;
        case 'manualswitch'
            s(:) = isfield(p, 'varsize') && strcmp(p.varsize, 'on');
        case 'matlabfunction'
            if isfield(p, 'TailleVariable')
                s(:) = p.TailleVariable;   % un Selector qui lit ses bornes
            elseif ~isfield(p, 'Bibliotheque')
                liste = c.fonctions{k}.tailles;
                for i = 1:size(liste, 1)
                    s(strcmp(c.fonctions{k}.sorties, liste{i, 1})) = true;
                end
            end
        case 'msfunction'
            s = matlibre_sl_msfonction('variables', c.fonctions{k}, false(1, c.nIn(k)));
        case 'fromworkspace'
            s(:) = isfield(c.fonctions{k}, 'maximum') && ~isempty(c.fonctions{k}.maximum);
        case 'inport'
            % une entrée du modèle dite variable, sans donnée externe : sa
            % taille est la plus grande
            s(:) = isfield(p, 'VarSizeSig') && strcmp(p.VarSizeSig, 'Yes');
    end
end

% Quand un sous-système relit les tailles de ses entrées.
function q = quandPropager(p)
    q = 0;
    if ~isfield(p, 'PropagateVarSize')
        return
    end
    switch p.PropagateVarSize
        case {'Only when enabling', 'Only when execution is resumed'}
            q = 1;
            if strcmp(p.Trigger, 'function-call') && p.Enable == 0
                q = 2;
            end
        case 'Only when resetting'
            q = 3;
    end
end

% La taille du port GP peut-elle changer à tout pas, vue du bloc K ? Un
% sous-système qui ne la relit qu'à son activation la fige au-dedans ; ce
% qu'il rend, lui, change pour le dehors quand il reprend.
function oui = entreeLibre(c, k, gp)
    ici = c.gardeTaille(k);
    labas = c.gardeTaille(c.proprio(gp));
    if ici == labas
        oui = c.tailleLibre(gp);
    else
        oui = ici == 0 || estDans(c, c.proprio(gp), ici);
    end
end

function oui = estDans(c, k, g)
    h = c.garde(k);
    while h > 0 && h ~= g
        h = c.garde(h);
    end
    oui = h == g;
end

% Les sorties du bloc K dont la taille suit celle de ses entrées.
function s = sortiesQuiSuivent(c, k)
    s = false(1, c.nOut(k));
    e = c.entrees{k};
    v = false(1, numel(e));
    v(e > 0) = c.varSize(e(e > 0));
    p = c.p{k};
    switch c.types{k}
        case {'width', 'probe', 'dotproduct', 'garde', 'if', 'switchcase'}
        case 'signalconversion'
            if c.nOut(k) == numel(v)
                s = v;
            else
                s(:) = any(v);
            end
        case {'sum', 'minmax', 'product', 'logic'}
            % une seule entrée : un résultat sur ses éléments, scalaire
            s(:) = numel(v) > 1 || (strcmp(c.types{k}, 'logic') && strcmp(p.Operator, 'NOT'));
            if strcmp(c.types{k}, 'product') && strcmp(p.Multiplication, 'Matrix(*)')
                s(:) = true;   % l'inverse d'une matrice, ou elle-même
            end
        case 'multiportswitch'
            s(:) = numel(v) > 2 && any(v);
        case 'matlabfunction'
            % une fonction de l'utilisateur dit elle-même ses sorties variables
            s(:) = isfield(p, 'Bibliotheque');
            if isfield(p, 'Bibliotheque') && strcmp(p.Bibliotheque, 'assignment')
                s(:) = v(1);
            end
        case 'msfunction'
            s = matlibre_sl_msfonction('variables', c.fonctions{k}, v);
        case 'busselector'
            choix = matlibre_sl_compiler('elementsBus', c, k);
            source = lesFeuilles(c, e(1));
            if strcmp(p.OutputAsBus, 'on')
                s(1) = any(arrayfun(@(x) feuilleVariable(source, x), choix));
            else
                for q = 1:numel(choix)
                    s(q) = feuilleVariable(source, choix(q));
                end
            end
        otherwise
            s(:) = any(v);
    end
end

function oui = feuilleVariable(feuilles, x)
    oui = any(feuilles(dansPlage(feuilles, x.debut, x.largeur), 5) ~= 0);
end

% Les blocs que Simulink donne pour capables de lire un signal de taille
% variable : la ligne « Variable-Size Signals » du tableau « Block
% Characteristics » de leur page.
function verifierBloc(c, k)
    p = c.p{k};
    type = c.types{k};
    nom = type;
    if isfield(p, 'Bibliotheque')
        nom = p.Bibliotheque;
    end
    e = c.entrees{k};
    v = find(e > 0);
    v = v(c.varSize(e(v)));
    if isempty(v)
        return
    end
    j = v(1);
    admis = {'abs', 'minmax', 'sqrt', 'bias', 'trigonometry', 'rounding', 'logic', ...
             'relational', 'comparetoconstant', 'comparetozero', 'datatypeconversion', ...
             'datatypeconversioninherited', 'signalconversion', 'buscreator', 'busselector', ...
             'busassignment', 'display', 'switch', 'multiportswitch', 'manualswitch', 'gain', ...
             'sum', 'product', 'math', 'selector', 'assignment', 'outport', 'toworkspace', ...
             'scope', 'width', 'probe', 'delay', 'difference', 'reshape', 'concatenate', ...
             'complextorealimag', 'realimagtocomplex', 'permutedimensions', ...
             'matlabfunction', 'msfunction', 'from', 'goto'};
    if ~any(strcmp(nom, admis))
        if strcmp(type, 'garde')
            quoi = 'a control port';
        else
            quoi = sprintf('input %d', j);
        end
        error('Simulink:Engine:VariableSizeSignalNotSupported', ...
              ['Block ''%s'' does not accept variable-size signals, and %s receives ' ...
               'one: its size changes during simulation.'], c.chemins{k}, quoi);
    end
    switch nom
        case 'reshape'
            if ~any(strcmp(p.OutputDimensionality, {'1-D array', 'Column vector (2-D)', ...
                                                    'Row vector (2-D)'}))
                error('Simulink:Engine:VariableSizeSignalNotSupported', ...
                      ['Reshape block ''%s'' receives a variable-size signal: its output ' ...
                       'dimensionality ''%s'' accepts only fixed-size signals.'], ...
                      c.chemins{k}, p.OutputDimensionality);
            end
        case {'multiportswitch', 'switch'}
            commande = 1 + strcmp(nom, 'switch');
            if any(v == commande) && prod(c.dims{e(commande)}) ~= 1 && any(sourceDeTaille(c, k))
                error('Simulink:Engine:VariableSizeSignalNotSupported', ...
                      ['The control input of ''%s'' has a variable size: with inputs of ' ...
                       'different sizes, it must be scalar.'], c.chemins{k});
            end
        case {'delay', 'difference'}
            verifierEtat(c, k, j);
    end
    % un bus passe tel quel ; aucun autre bloc ne le relit par élément
    if ~any(strcmp(nom, {'signalconversion', 'from', 'goto', 'buscreator', 'busselector', ...
                         'busassignment', 'outport', 'toworkspace', 'scope', 'display', ...
                         'width'}))
        for i = v
            if size(lesFeuilles(c, e(i)), 1) > 1
                error('Simulink:Engine:VariableSizeSignalNotSupported', ...
                      ['Input %d of ''%s'' is a bus with variable-size elements: MatLibre ' ...
                       'passes such a bus only through Bus Creator, Bus Selector, Bus ' ...
                       'Assignment and ports.'], i, c.chemins{k});
            end
        end
    end
end

% Un bloc à états ne lit un signal de taille variable que là où elle ne
% change qu'à l'activation de son sous-système, qui remet ses états.
function verifierEtat(c, k, j)
    p = c.p{k};
    e = c.entrees{k};
    if entreeLibre(c, k, e(j)) || c.gardeTaille(k) == 0
        error('Simulink:Engine:VariableSizeStates', ...
              ['The number of states of ''%s'' depends on the size of its input, which can ' ...
               'change at any time step. Put it in a conditionally executed subsystem ' ...
               'whose control port propagates the sizes of variable-size signals only when ' ...
               'enabling (PropagateVarSize).'], c.chemins{k});
    end
    if strcmp(c.types{k}, 'difference')
        initiale = p.ICPrevInput;
    else
        initiale = p.InitialCondition;
        if j > 1 || strcmp(p.DelayLengthSource, 'Input port') || ...
           strcmp(p.ShowEnablePort, 'on') || ~strcmp(p.ExternalReset, 'None') || ...
           strcmp(p.InitialConditionSource, 'Input port')
            error('Simulink:Engine:VariableSizeSignalNotSupported', ...
                  ['Delay ''%s'' delays a variable-size signal: MatLibre does so with a ' ...
                   'delay length and an initial condition given in the dialog, and without ' ...
                   'enable or reset port.'], c.chemins{k});
        end
    end
    if numel(initiale) ~= 1
        error('Simulink:Engine:VariableSizeInitialCondition', ...
              ['The initial condition of ''%s'' has %d values: with a variable-size input ' ...
               'signal, it must be scalar.'], c.chemins{k}, numel(initiale));
    end
end

% Ce qu'un port ou un Signal Specification exige de son signal
% (VarSizeSig) : 'Yes' une taille variable, 'No' une taille fixe.
function verifierPorts(c)
    for k = find(ismember(c.types, {'inport', 'outport', 'signalconversion', 'fromworkspace'}))
        p = c.p{k};
        if ~isfield(p, 'VarSizeSig') || strcmp(p.VarSizeSig, 'Inherit')
            continue
        end
        if any(strcmp(c.types{k}, {'inport', 'fromworkspace'}))
            gp = c.portDebut(k);
        else
            gp = c.entrees{k}(1);
        end
        variable = gp > 0 && c.varSize(gp);
        if variable ~= strcmp(p.VarSizeSig, 'Yes')
            quoi = {'fixed-size', 'variable-size'};
            error('Simulink:Engine:VariableSizeMismatch', ...
                  ['''%s'' accepts only %s signals (VarSizeSig ''%s''), and its signal is ' ...
                   '%s.'], c.chemins{k}, quoi{2 - variable}, p.VarSizeSig, quoi{1 + variable});
        end
    end
end

% === la place des dimensions du moment ==========================================

function c = places(c)
    for gp = find(c.varSize)
        c.feuilles{gp} = lesFeuilles(c, gp);
        c.tA(gp) = c.nV + 1;
        c.nV = c.nV + 2 * size(c.feuilles{gp}, 1);
    end
    % un bloc qui choisit une entrée le dit par son rang : autant de places
    % que d'entrées, et une pour la réponse
    c.rangs = [];
    if any(c.varSize)
        c.rangs = c.nV + (1:max(c.nIn) + 1);
        c.nV = c.rangs(end);
    end
end

% Les éléments d'un signal : lui-même, ou ceux du bus qu'il est, bus
% emboîtés dépliés. Une ligne [début, largeur, lignes, colonnes, variable].
function f = lesFeuilles(c, gp)
    if gp == 0
        f = [1 1 1 1 0];   % la masse
        return
    end
    a = c.proprio(gp);
    e = c.entrees{a};
    switch c.types{a}
        case 'buscreator'
            f = zeros(0, 5);
            debut = 0;
            for j = 1:numel(e)
                f = [f; decalees(lesFeuilles(c, e(j)), debut)]; %#ok<AGROW>
                debut = f(end, 1) + f(end, 2) - 1;
            end
            return
        case {'signalconversion', 'from'}
            f = lesFeuilles(c, e(max(1, min(c.rang(gp), numel(e)))));
            if size(f, 1) > 1 || c.varSize(gp) == (f(5) ~= 0)
                return
            end
        case 'busselector'
            choix = matlibre_sl_compiler('elementsBus', c, a);
            if strcmp(c.p{a}.OutputAsBus, 'on')
                rangs = 1:numel(choix);
            else
                rangs = c.rang(gp);
            end
            source = lesFeuilles(c, e(1));
            f = zeros(0, 5);
            debut = 0;
            for q = rangs
                g = source(dansPlage(source, choix(q).debut, choix(q).largeur), :);
                f = [f; decalees(g, debut - choix(q).debut + 1)]; %#ok<AGROW>
                debut = debut + choix(q).largeur;
            end
            return
        case 'busassignment'
            f = lesFeuilles(c, e(1));
            assignes = matlibre_sl_compiler('elementsAssignes', c, a);
            for q = 1:assignes(1)
                debut = assignes(2 * q);
                ici = dansPlage(f, debut, assignes(2 * q + 1));
                f = [f(~ici, :); decalees(lesFeuilles(c, e(1 + q)), debut - 1)];
            end
            f = sortrows(f, 1);
            return
    end
    d = c.dims{gp};
    f = [1, prod(d), d(1), prod(d) / max(d(1), 1), double(c.varSize(gp))];
end

function f = decalees(f, decalage)
    f(:, 1) = f(:, 1) + decalage;
end

function ici = dansPlage(f, debut, largeur)
    ici = f(:, 1) >= debut & f(:, 1) < debut + largeur;
end

% Où un bloc qui laisse passer ses signaux — un port, un From, un bloc de
% bus — prend les dimensions du moment de ses sorties : une ligne
% [place de la sortie, place de l'entrée] par nombre.
function m = copies(c, k)
    m = zeros(0, 2);
    e = c.entrees{k};
    ports = c.portDebut(k) + (0:c.nOut(k) - 1);
    switch c.types{k}
        case {'signalconversion', 'from'}
            for q = 1:numel(ports)
                j = max(1, min(q, numel(e)));
                m = [m; paires(c, ports(q), 1, e(j), 1, c.largeur(ports(q)))]; %#ok<AGROW>
            end
        case 'buscreator'
            debut = 1;
            for j = 1:numel(e)
                w = 1;
                if e(j) > 0
                    w = c.largeur(e(j));
                end
                m = [m; paires(c, ports, debut, e(j), 1, w)]; %#ok<AGROW>
                debut = debut + w;
            end
        case 'busselector'
            choix = matlibre_sl_compiler('elementsBus', c, k);
            debut = 1;
            for q = 1:numel(choix)
                if strcmp(c.p{k}.OutputAsBus, 'on')
                    m = [m; paires(c, ports, debut, e(1), choix(q).debut, ...
                                   choix(q).largeur)]; %#ok<AGROW>
                    debut = debut + choix(q).largeur;
                else
                    m = [m; paires(c, ports(q), 1, e(1), choix(q).debut, ...
                                   choix(q).largeur)]; %#ok<AGROW>
                end
            end
        case 'busassignment'
            m = paires(c, ports, 1, e(1), 1, c.largeur(ports));
            assignes = matlibre_sl_compiler('elementsAssignes', c, k);
            for q = 1:assignes(1)
                debut = assignes(2 * q);
                f = c.feuilles{ports};
                rangs = find(dansPlage(f, debut, assignes(2 * q + 1)));
                places_ = c.tA(ports) + 2 * (rangs(:) - 1);
                m(ismember(m(:, 1), [places_; places_ + 1]), :) = [];
                m = [m; paires(c, ports, debut, e(1 + q), 1, assignes(2 * q + 1))]; %#ok<AGROW>
            end
    end
end

% Les paires pour LARGEUR valeurs, de la DD-ième du port GD et de la DS-ième
% du port GS. Une source de taille fixe n'en donne pas.
function m = paires(c, gd, dd, gs, ds, largeur)
    m = zeros(0, 2);
    if gs == 0 || c.tA(gs) == 0 || c.tA(gd) == 0
        return
    end
    fd = c.feuilles{gd};
    fs = c.feuilles{gs};
    for i = find(dansPlage(fd, dd, largeur)).'
        j = find(fs(:, 1) - ds == fd(i, 1) - dd, 1);
        if ~isempty(j)
            m = [m; c.tA(gd) + 2 * i - 2, c.tA(gs) + 2 * j - 2; ...
                    c.tA(gd) + 2 * i - 1, c.tA(gs) + 2 * j - 1]; %#ok<AGROW>
        end
    end
end

% === périodes ===================================================================

% « Variable-size signals must have a discrete sample time. »
function verifierPeriodes(c)
    % la sortie d'un sous-système conditionnel se tient entre deux
    % activations, et ce qui la suit se calcule à chaque passe : c'est le
    % signal du dedans qui a une période
    tenu = false(1, c.nPorts);
    change = true;
    while change
        change = false;
        for gp = find(c.varSize & ~tenu)
            k = c.proprio(gp);
            e = c.entrees{k};
            if ~isempty(c.sortieCond{k}) || any(tenu(e(e > 0)))
                tenu(gp) = true;
                change = true;
            end
        end
    end
    for gp = find(c.varSize & ~tenu)
        k = c.proprio(gp);
        if c.cadence(k) == 0 && ~c.majeurSeul(k)
            error('Simulink:SampleTime:VariableSizeSignalContinuous', ...
                  ['Output %d of ''%s'' is a variable-size signal with a continuous sample ' ...
                   'time: a variable-size signal must have a discrete sample time. Sample ' ...
                   'the inputs of the block that creates it.'], c.rang(gp), c.chemins{k});
        end
    end
end

% === sorties d'un MATLAB Function ===============================================

function liste = sortiesVariables(v, chemin)
    liste = cell(0, 2);
    if ischar(v) || isstring(v)
        texte = strtrim(char(v));
        if isempty(texte)
            return
        end
        v = matlibre_sl_expression(texte, chemin, 'VariableSizeOutputs', 'libre');
    end
    if isempty(v)
        return
    end
    if ~iscell(v) || mod(numel(v), 2) ~= 0
        erreurListe(chemin);
    end
    if size(v, 2) ~= 2
        v = reshape(v, 2, []).';
    end
    for i = 1:size(v, 1)
        nom = v{i, 1};
        d = v{i, 2};
        if ~(ischar(nom) || isstring(nom)) || ~isvarname(char(nom)) || ~isnumeric(d)
            erreurListe(chemin);
        end
        d = double(d(:).');
        if isscalar(d)
            d = [d 1]; %#ok<AGROW>
        end
        if numel(d) ~= 2 || any(d < 1) || any(d ~= round(d)) || any(isinf(d))
            error('Simulink:blocks:MATLABFunctionVariableSize', ...
                  ['The maximum size of output ''%s'' of ''%s'' is %s: it must be one or two ' ...
                   'positive integers.'], char(nom), chemin, mat2str(d));
        end
        liste(end + 1, :) = {char(nom), d}; %#ok<AGROW>
    end
end

function erreurListe(chemin)
    error('Simulink:blocks:MATLABFunctionVariableSize', ...
          ['VariableSizeOutputs of ''%s'' must be a cell array of output names and maximum ' ...
           'sizes, such as {''y'', [1 9]}.'], chemin);
end

% === lecture ====================================================================

% Un signal de taille variable de l'espace de travail : ses valeurs, rangées
% à la suite pour la taille du moment — le reste est à zéro —, une ligne par
% instant.
function [valeurs, tailles, maximum] = lire(s, N, chemin)
    valeurs = [];
    tailles = [];
    maximum = [];
    if ~isfield(s, 'valueDimensions') || isempty(s.valueDimensions)
        return
    end
    tailles = double(s.valueDimensions);
    brut = double(s.values);
    if size(tailles, 1) ~= N || ~any(size(tailles, 2) == [1 2])
        error('Simulink:blocks:FromWorkspaceVariableSize', ...
              ['The valueDimensions field read by ''%s'' is %s: it needs one row per time ' ...
               '(%d), and one or two columns.'], chemin, mat2str(size(tailles)), N);
    end
    vecteur = size(tailles, 2) == 1;
    if vecteur
        if N == 1 && isvector(brut)
            brut = brut(:).';
        end
        maximum = [size(brut, 2), 1];
        tailles = [tailles, ones(N, 1)];
    else
        maximum = [size(brut, 1), size(brut, 2)];
    end
    if (vecteur && size(brut, 1) ~= N) || (~vecteur && size(brut, 3) ~= N) || ...
       any(tailles(:) < 0) || any(tailles(:) ~= round(tailles(:))) || ...
       any(tailles(:, 1) > maximum(1)) || any(tailles(:, 2) > maximum(2))
        error('Simulink:blocks:FromWorkspaceVariableSize', ...
              ['The values read by ''%s'' have size %s, which does not agree with their ' ...
               'valueDimensions.'], chemin, mat2str(size(brut)));
    end
    valeurs = zeros(N, prod(maximum));
    for r = 1:N
        n = prod(tailles(r, :));
        if vecteur
            valeurs(r, 1:n) = brut(r, 1:n);
        else
            valeurs(r, 1:n) = reshape(brut(1:tailles(r, 1), 1:tailles(r, 2), r), 1, n);
        end
    end
end

% === journal ====================================================================

% Un relevé de taille variable, à la forme que Simulink journalise. TOUT est
% le relevé de la simulation, R la description du signal (T.releves), RANGS
% les instants voulus. VALEURS est à la taille maximale, complétée de NaN —
% de zéros pour un type qui n'a pas de NaN —, TAILLES a une ligne par
% instant, une colonne par dimension. Les éléments d'un bus se complètent un
% par un, et TAILLES est alors vide.
function [valeurs, tailles] = journal(tout, R, rangs, type)
    N = numel(rangs);
    brut = tout(R.lignes, rangs);
    d = tout(R.tailles, rangs);
    fond = 0;
    if type < 4
        fond = NaN;
    elseif type > 200
        fond = matlibre_sl_types('defaut', type);   % zéro n'est pas toujours un membre
    end
    pleines = zeros(size(brut));
    for i = 1:size(R.feuilles, 1)
        f = R.feuilles(i, :);
        lignes = f(1) + (0:f(2) - 1);
        for r = 1:N
            m = d(2 * i - 1, r);
            n = d(2 * i, r);
            v = fond * ones(f(3), f(4));
            v(1:m, 1:n) = reshape(brut(lignes(1:m * n), r), m, n);
            pleines(lignes, r) = v(:);
        end
    end
    tailles = [];
    if size(R.feuilles, 1) == 1 && f(3) > 1 && f(4) > 1
        valeurs = reshape(pleines, f(3), f(4), N);
        tailles = d.';
    else
        valeurs = pleines.';
        if size(R.feuilles, 1) == 1
            tailles = (d(1, :) .* d(2, :)).';
        end
    end
end

% Le même en Dataset : une timetable, une cellule par instant, la valeur à
% sa taille du moment. Un bus reste une timeseries, complétée de NaN.
function serie = enSerie(tout, R, rangs, instants, type, nom)
    if size(R.feuilles, 1) > 1
        serie = timeseries(journal(tout, R, rangs, type), instants, 'Name', nom);
        return
    end
    N = numel(rangs);
    cellules = cell(N, 1);
    for r = 1:N
        m = tout(R.tailles(1), rangs(r));
        n = tout(R.tailles(2), rangs(r));
        v = reshape(tout(R.lignes(1:m * n), rangs(r)), m, n);
        if type > 2
            v = matlibre_sl_types('convertir', type, v);
        end
        cellules{r} = v;
    end
    serie = timetable(seconds(instants(:)), cellules, 'VariableNames', {'Data'});
end
