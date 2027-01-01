function icone = matlibre_sl_icone(bloc, W, chemin, taille, ports)
%MATLIBRE_SL_ICONE Le dessin que les commandes d'un masque donnent à son bloc.
%   I = MATLIBRE_SL_ICONE(BLOC,W,CHEMIN,TAILLE,PORTS) exécute les commandes
%   de MaskDisplay du BLOC, dans l'espace de son masque — W est celui qui
%   l'englobe — et rend ce qu'elles dessinent :
%     I.elements    une structure par trait, texte, surface ou image, de
%                   coordonnées 0 à 1 dans le cadre du bloc, l'origine en
%                   bas à gauche. Aucune : le bloc garde son dessin
%        .genre     'texte', 'ligne', 'face' ou 'image'
%        .x, .y     les points ; pour une image, ses deux bords
%        .texte, .interprete                un texte, 'none' ou 'tex'
%        .horizontal, .vertical             son alignement
%        .port      vrai pour le nom d'un port : il suit son port quand le
%                   bloc tourne
%        .couleur   [r g b]
%        .image     une image m-par-n-par-3
%     I.cadre       vrai quand le bord du bloc se trace
%     I.opaque      vrai quand son fond cache ce qu'il y a dessous
%     I.tourne      vrai quand le dessin tourne avec le bloc
%     I.erreur      pourquoi les commandes ont échoué : l'icône est alors
%                   « ? ? ? »
%   CHEMIN est le chemin complet du bloc, que GCB rend pendant le dessin,
%   TAILLE sa [largeur hauteur] en pixels, PORTS son nombre [entrées
%   sorties].
%
%   Les commandes sont celles des masques : COLOR, DISP, FPRINTF, TEXT, PLOT,
%   PATCH, IMAGE, PORT_LABEL, DPOLY, DROOTS et BLOCK_ICON. Les coordonnées de
%   PLOT, TEXT et PATCH suivent MaskIconUnits : 'autoscale' étire le dessin au
%   cadre, 'normalized' va de 0 à 1, 'pixels' compte des pixels.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      p = struct('Mask', 'on', 'MaskVariables', 'K=@1;', 'MaskValueString', '3', ...
%                 'MaskDisplay', 'plot([0 K], [0 1]); disp(''Rampe'')');
%      b = struct('type', 'gain', 'nom', 'g', 'parametres', p);
%      I = matlibre_sl_icone(b, struct(), 'm/g', [40 40], [1 1]);
%      {I.elements.genre}      % {'ligne', 'texte'}
%      I.elements(1).x         % [0 1]
%
%   Voir aussi MATLIBRE_SL_MASQUE, MATLIBRE_SL_FORME, SIMULINK.MASK.
    if nargin < 2 || isempty(W)
        W = struct();
    end
    if nargin < 3
        chemin = bloc.nom;
    end
    if nargin < 4
        taille = [40 40];
    end
    if nargin < 5
        ports = [1 1];
    end
    icone = struct('elements', {element('texte')}, 'cadre', true, 'opaque', true, ...
                   'tourne', false, 'erreur', '');
    icone.elements(1) = [];
    if ~matlibre_sl_masque('masque', bloc)
        return
    end
    code = matlibre_sl_masque('reglage', bloc, 'MaskDisplay');
    if isempty(strtrim(code))
        return
    end
    unites = matlibre_sl_masque('reglage', bloc, 'MaskIconUnits');
    icone.opaque = ~strcmp(matlibre_sl_masque('reglage', bloc, 'MaskIconOpaque'), 'transparent');
    % « With transparent icons, the frame is not hidden even if set to
    % Invisible »
    icone.cadre = ~icone.opaque || ...
                  strcmp(matlibre_sl_masque('reglage', bloc, 'MaskIconFrame'), 'on');
    icone.tourne = strcmp(matlibre_sl_masque('reglage', bloc, 'MaskIconRotate'), 'port');
    avant = matlibre_sl_masque('courant', chemin, '');
    dessus = carnet('ouvrir', struct('couleur', [0 0 0], 'taille', taille, 'unites', unites, ...
                                     'bloc', bloc, 'ports', ports));
    try
        W = matlibre_sl_masque('espace', bloc, W, chemin, 'icone');
        carnet('espace', W);
        executer(code, W);
        elements = carnet('fermer', dessus);
        icone.elements = cadrer(elements, unites, taille);
    catch erreur
        carnet('fermer', dessus);
        icone.erreur = erreur.message;
        e = element('texte');
        e.texte = '? ? ?';
        e.x = 0.5;
        e.y = 0.5;
        icone.elements = rmfield(e, {'repere', 'mesure'});
    end
    matlibre_sl_masque('courant', avant);
end

% Les commandes voient les variables du masque, et trouvent dans ce fichier
% les fonctions de dessin, avant celles de MATLAB.
function executer(matlibre__code, matlibre__W)
    matlibre__noms = fieldnames(matlibre__W);
    for matlibre__k = 1:numel(matlibre__noms)
        eval([matlibre__noms{matlibre__k} ' = matlibre__W.(matlibre__noms{matlibre__k});']);
    end
    eval(matlibre__code);
end

% Ce que les commandes ont dessiné jusqu'ici, et leur état : la couleur, la
% taille du bloc. BLOCK_ICON en ouvre un autre, d'où l'état rendu à
% l'ouverture et repris à la fermeture.
function r = carnet(action, x)
    persistent etat elements
    switch action
        case 'ouvrir'
            r = {etat, elements};
            etat = x;
            elements = element('texte');
            elements(1) = [];
        case 'fermer'
            r = elements;
            etat = x{1};
            elements = x{2};
        case 'ajouter'
            elements = [elements, x];
        case 'couleur'
            etat.couleur = x;
        case 'espace'
            etat.espace = x;
        case 'etat'
            r = etat;
    end
end

% REPERE : le dessin de 0 à 1 ('cadre'), ou aux unités de l'icône ('icone').
% MESURE : la taille d'une image, à rapporter à celle du bloc.
function e = element(genre)
    e = struct('genre', genre, 'x', [], 'y', [], 'texte', '', 'interprete', 'none', ...
               'couleur', [0 0 0], ...
               'horizontal', 'center', 'vertical', 'middle', 'image', [], 'port', false, ...
               'repere', 'cadre', 'mesure', []);
end

function ajouter(e)
    carnet('ajouter', e);
end

function c = encre()
    c = getfield(carnet('etat'), 'couleur');
end

% --- les commandes ------------------------------------------------------------

function color(nom)
    noms = {'blue', 'green', 'red', 'cyan', 'magenta', 'yellow', 'black'};
    valeurs = [0 0 1; 0 1 0; 1 0 0; 0 1 1; 1 0 1; 1 1 0; 0 0 0];
    k = [];
    if ischar(nom) || isstring(nom)
        k = find(strcmpi(noms, nom), 1);
    end
    if isempty(k)
        warning('Simulink:Masking:Color', ...
                ['The color of a mask icon must be ''blue'', ''green'', ''red'', ''cyan'', ' ...
                 '''magenta'', ''yellow'' or ''black''.']);
        return
    end
    carnet('couleur', valeurs(k, :));
end

function disp(texte, varargin)
    e = element('texte');
    e.x = 0.5;
    e.y = 0.5;
    e = ecrire(e, texte, varargin);
    ajouter(e);
end

function fprintf(format, varargin)
    disp(sprintf(format, varargin{:}));
end

function text(x, y, texte, varargin)
    e = element('texte');
    e.repere = 'icone';
    e.x = double(x(1));
    e.y = double(y(1));
    e = ecrire(e, texte, varargin);
    e.horizontal = option(varargin, 'HorizontalAlignment', 'left', {'left', 'center', 'right'});
    e.vertical = option(varargin, 'VerticalAlignment', 'base', ...
                        {'base', 'bottom', 'middle', 'cap', 'top'});
    ajouter(e);
end

function plot(varargin)
    exigerNombres('plot', varargin);
    if nargin == 1
        y = varargin{1};
        if isvector(y)
            y = y(:);
        end
        for j = 1:size(y, 2)
            tracer(1:size(y, 1), y(:, j));
        end
        return
    end
    if mod(nargin, 2) ~= 0
        error('Simulink:Masking:Plot', 'plot requires pairs of X and Y vectors.');
    end
    for k = 1:2:nargin
        if numel(varargin{k}) ~= numel(varargin{k + 1})
            error('Simulink:Masking:Plot', 'The X and Y vectors of plot must have the same length.');
        end
        tracer(varargin{k}, varargin{k + 1});
    end
end

% « NaN or inf breaks the line » : un trait par suite de points finis.
function tracer(x, y)
    x = double(x(:).');
    y = double(y(:).');
    coupes = [0, find(~(isfinite(x) & isfinite(y))), numel(x) + 1];
    for k = 1:numel(coupes) - 1
        suite = coupes(k) + 1:coupes(k + 1) - 1;
        if ~isempty(suite)
            e = element('ligne');
            e.repere = 'icone';
            e.x = x(suite);
            e.y = y(suite);
            e.couleur = encre();
            ajouter(e);
        end
    end
end

function patch(x, y, rgb)
    exigerNombres('patch', {x, y});
    if numel(x) ~= numel(y)
        error('Simulink:Masking:Patch', 'The X and Y vectors of patch must have the same length.');
    end
    e = element('face');
    e.repere = 'icone';
    e.x = double(x(:).');
    e.y = double(y(:).');
    e.couleur = encre();
    if nargin > 2
        if ~isnumeric(rgb) || numel(rgb) ~= 3 || any(rgb < 0 | rgb > 1)
            error('Simulink:Masking:Patch', ...
                  'The color of patch must be three values between 0 and 1.');
        end
        e.couleur = double(rgb(:).');
    end
    ajouter(e);
end

function image(img, position, ~)
    if ischar(img) || isstring(img)
        img = imread(char(img));
    end
    if ndims(img) ~= 3 || size(img, 3) ~= 3
        error('Simulink:Masking:Image', 'The image of a mask icon must be an M-by-N-by-3 array.');
    end
    if nargin < 2
        position = 'center';
    end
    e = element('image');
    e.repere = 'image';
    e.image = img;
    e.mesure = position;
    ajouter(e);
end

function port_label(genre, varargin)
    e = element('texte');
    numero = 1;
    if ~isempty(varargin) && isnumeric(varargin{1})
        numero = varargin{1};
        varargin(1) = [];
    end
    if isempty(varargin)
        error('Simulink:Masking:PortLabel', 'port_label requires a label.');
    end
    e = ecrire(e, varargin{1}, varargin(2:end));
    e.port = true;
    ports = getfield(carnet('etat'), 'ports');
    switch lower(char(genre))
        case {'input', 'lconn'}
            e.x = 0.05;
            e.horizontal = 'left';
            n = ports(1);
        case {'output', 'rconn'}
            e.x = 0.95;
            e.horizontal = 'right';
            n = ports(2);
        case {'reset', 'enable', 'trigger', 'action'}
            % ces ports-là entrent par le dessus
            e.x = 0.5;
            e.y = 0.95;
            e.vertical = 'top';
            ajouter(e);
            return
        otherwise
            error('Simulink:Masking:PortLabel', 'Unknown type of port ''%s''.', char(genre));
    end
    if numero < 1 || numero > n || numero ~= floor(numero)
        error('Simulink:Masking:PortLabel', 'The block has no %s port %g.', lower(char(genre)), ...
              numero);
    end
    e.y = 0.5;
    if n > 1
        e.y = 0.78 - 0.56 * (numero - 1) / (n - 1);
    end
    ajouter(e);
end

function dpoly(numerateur, denominateur, variable)
    if nargin < 3
        variable = 's';
    end
    fraction(polynome(numerateur, variable), polynome(denominateur, variable));
end

function droots(zeros, poles, gain, variable)
    if nargin < 4
        variable = 's';
    end
    haut = facteurs(zeros, variable);
    if isempty(haut) || gain ~= 1
        haut = [sprintf('%g', gain) haut];
    end
    bas = facteurs(poles, variable);
    if isempty(bas)
        bas = '1';
    end
    fraction(haut, bas);
end

% L'icône d'un bloc du dedans, à la place de celle du sous-système.
function block_icon(nom)
    etat = carnet('etat');
    dedans = [];
    if isfield(etat.bloc.parametres, 'Model')
        dedans = etat.bloc.parametres.Model;
    end
    k = [];
    if isstruct(dedans)
        k = find(cellfun(@(b) strcmp(b.nom, char(nom)), dedans.blocs), 1);
    end
    if isempty(k)
        error('Simulink:Masking:BlockIcon', 'The subsystem has no block named ''%s''.', char(nom));
    end
    interieur = dedans.blocs{k};
    I = matlibre_sl_icone(interieur, etat.espace, [gcb '/' char(nom)], etat.taille, etat.ports);
    if isempty(I.elements)
        disp(matlibre_sl_etiquette(interieur));
        return
    end
    for e = I.elements
        f = element(e.genre);
        for champ = fieldnames(e).'
            f.(champ{1}) = e.(champ{1});
        end
        ajouter(f);
    end
end

% --- ce qui les aide ------------------------------------------------------------

function e = ecrire(e, t, options)
    if ~(ischar(t) || isstring(t) || iscellstr(t))
        error('Simulink:Masking:Text', 'The text of a mask icon must be a character vector.');
    end
    if iscell(t) || numel(string(t)) > 1
        t = strjoin(cellstr(t), char(10));
    end
    e.texte = strrep(char(t), '\n', char(10));
    e.couleur = encre();
    if strcmp(option(options, 'texmode', 'off', {'on', 'off'}), 'on') || ...
       strcmp(option(options, 'interpreter', 'none', {'tex', 'none'}), 'tex')
        e.interprete = 'tex';
    end
end

function v = option(couples, nom, defaut, admis)
    v = defaut;
    for k = 1:2:numel(couples) - 1
        if (ischar(couples{k}) || isstring(couples{k})) && strcmpi(couples{k}, nom)
            v = lower(char(couples{k + 1}));
            if ~any(strcmp(v, admis))
                error('Simulink:Masking:Option', '%s must be one of: %s.', nom, ...
                      strjoin(admis, ', '));
            end
        end
    end
end

function exigerNombres(commande, valeurs)
    if ~all(cellfun(@(v) isnumeric(v) || islogical(v), valeurs))
        error('Simulink:Masking:Numeric', 'The arguments of %s must be numeric.', commande);
    end
end

% Un quotient : deux textes et la barre entre eux.
function fraction(haut, bas)
    disp(haut, 'texmode', 'on');
    disp(bas, 'texmode', 'on');
    e = element('ligne');
    e.x = [0.1 0.9];
    e.y = [0.5 0.5];
    e.couleur = encre();
    ajouter(e);
    placer(0.72, 0.28);
end

function placer(haut, bas)
    etat = carnet('etat');
    tout = carnet('fermer', {etat, []});
    tout(end - 2).y = haut;
    tout(end - 1).y = bas;
    carnet('ajouter', tout);
end

% Les puissances décroissantes de s ou de z ; croissantes de 1/z pour 'z-'.
function t = polynome(p, variable)
    variable = char(variable);
    p = double(p(:).');
    n = numel(p);
    inverse = numel(variable) > 1 && variable(end) == '-';
    if inverse
        puissances = -(0:n - 1);
        variable = variable(1:end - 1);
    else
        puissances = n - 1:-1:0;
    end
    t = '';
    for k = 1:n
        if p(k) == 0
            continue
        end
        t = [t terme(p(k), puissances(k), variable, isempty(t))]; %#ok<AGROW>
    end
    if isempty(t)
        t = '0';
    end
end

function t = terme(c, puissance, variable, premier)
    signe = '';
    if c < 0
        signe = '-';
    elseif ~premier
        signe = '+';
    end
    nombre = sprintf('%g', abs(c));
    if puissance == 0
        t = [signe nombre];
        return
    end
    if strcmp(nombre, '1')
        nombre = '';
    end
    t = [signe nombre variable];
    if puissance ~= 1
        t = [t sprintf('^{%d}', puissance)];
    end
end

function t = facteurs(racines, variable)
    if iscell(racines)
        racines = [racines{:}];
    end
    t = '';
    for r = double(racines(:).')
        if r == 0
            t = [t variable]; %#ok<AGROW>
        elseif isreal(r) || imag(r) == 0
            t = [t sprintf('(%s%+g)', variable, -real(r))]; %#ok<AGROW>
        else
            t = [t sprintf('(%s%+g%+gi)', variable, -real(r), -imag(r))]; %#ok<AGROW>
        end
    end
end

% --- la mise au cadre -----------------------------------------------------------

function elements = cadrer(elements, unites, taille)
    dedans = strcmp({elements.repere}, 'icone');
    switch unites
        case 'normalized'
            origine = [0 0];
            etendue = [1 1];
        case 'pixels'
            origine = [0 0];
            etendue = taille;
        otherwise
            % « If you use several commands, the overall limits are used »
            [origine, etendue] = limites(elements(dedans), taille);
    end
    for k = find(dedans)
        elements(k).x = (elements(k).x - origine(1)) / etendue(1);
        elements(k).y = (elements(k).y - origine(2)) / etendue(2);
    end
    for k = find(strcmp({elements.repere}, 'image'))
        elements(k) = cadrerImage(elements(k), etendue, taille);
    end
    elements = rmfield(elements, {'repere', 'mesure'});
end

function [origine, etendue] = limites(elements, taille)
    x = [elements.x];
    y = [elements.y];
    origine = [0 0];
    etendue = taille;
    if isempty(x)
        return
    end
    origine = [min(x), min(y)];
    etendue = [max(x), max(y)] - origine;
    for k = find(etendue == 0)
        etendue(k) = 1;            % une droite : au milieu du cadre
        origine(k) = origine(k) - 0.5;
    end
end

function e = cadrerImage(e, etendue, taille)
    p = e.mesure;
    if ischar(p) || isstring(p)
        % à sa taille, réduite au besoin pour tenir dans le bloc
        l = size(e.image, 2) / taille(1);
        h = size(e.image, 1) / taille(2);
        reduction = min(1, 1 / max(l, h));
        l = l * reduction;
        h = h * reduction;
        places = {'center', (1 - l) / 2, (1 - h) / 2; 'top-left', 0, 1 - h; ...
                  'bottom-left', 0, 0; 'top-right', 1 - l, 1 - h; 'bottom-right', 1 - l, 0};
        k = find(strcmpi(places(:, 1), p), 1);
        if isempty(k)
            error('Simulink:Masking:Image', 'Unknown image position ''%s''.', char(p));
        end
        x = places{k, 2};
        y = places{k, 3};
    elseif numel(p) == 4
        % [x y w h] : le décalage en pour cent, la taille aux unités de l'icône
        x = p(1) / 100;
        y = p(2) / 100;
        l = p(3) / etendue(1);
        h = p(4) / etendue(2);
    elseif numel(p) == 6
        % [gauche haut droite bas w h] : les marges aux unités de l'icône, la
        % taille en pour cent de ce qu'elles laissent
        x = p(1) / etendue(1);
        y = p(4) / etendue(2);
        l = min(p(5) / 100, 1 - x - p(3) / etendue(1));
        h = min(p(6) / 100, 1 - y - p(2) / etendue(2));
    else
        error('Simulink:Masking:Image', ...
              'The position of an image must have four or six elements, or be a name.');
    end
    e.x = [x, x + l];
    e.y = [y, y + h];
end
