function valeur = get_param(modele, nom, parametre)
%GET_PARAM Lit un paramètre d'un bloc, ou un réglage du modèle.
%   V = GET_PARAM(MODELE,BLOC,'Param') rend la valeur du paramètre du bloc
%   nommé — celle qu'on lui a donnée, ou, à défaut, sa valeur par défaut,
%   comme dans Simulink. BLOC est le nom du bloc, ou son chemin
%   « modele/bloc » ; « sousSysteme/bloc » descend dans un sous-système.
%   GET_PARAM(MODELE,BLOC) rend la structure entière du bloc : son type,
%   son nom et les paramètres qu'on lui a donnés.
%
%   Quelques paramètres se lisent sans avoir été posés :
%     BlockType     le type MatLibre du bloc (« gain », « integrator »)
%     Name, Parent  son nom, et le système qui le contient
%     Ports         [entrées sorties 0 0 0 0 0 0], comme Simulink
%     PortHandles   les poignées de ses ports : Inport, Outport...
%     DialogParameters  la liste de ses paramètres, avec leurs valeurs
%                   admises quand ce sont des choix
%     ObjectParameters  tous ses paramètres — ceux du dialogue, et Name,
%                   Parent, BlockType, Ports... —, leur type, leurs valeurs
%                   admises et s'ils se règlent (Attributes)
%     Mask, MaskType, MaskDescription, MaskDisplay, MaskInitialization,
%     MaskNames, MaskValues, MaskPrompts, MaskStyles, MaskWSVariables...
%                   le masque du bloc : voir SIMULINK.MASK. Mask vaut 'off'
%                   pour un bloc qui n'en a pas
%     Position, Orientation, BackgroundColor, ShowName, Commented...  les
%                   réglages que tout bloc porte ; non posés, ils valent
%                   le défaut de Simulink, et Position le cadre où la mise
%                   en place range le bloc
%     CompiledSampleTime  sa période, [période décalage], une fois le
%                   modèle compilé : [0 0] continue, [0 1] continue fixée
%                   aux pas mineurs, [Inf 0] constante
%     CompiledPortWidths, CompiledPortDimensions, CompiledPortDataTypes,
%     CompiledPortComplexSignals  la largeur, les dimensions ([nombre de
%                   dimensions, dimensions...] par port), le type et la
%                   complexité de ses ports, Inport et Outport
%     CompiledPortDimensionsMode  par port, 1 si le signal est de taille
%                   variable — ses dimensions sont alors les plus grandes —,
%                   0 sinon
%
%   GET_PARAM(MODELE,'ModelWorkspace') rend l'espace de travail du modèle,
%   un Simulink.ModelWorkspace, dont les variables passent avant celles de
%   l'espace de base.
%
%   GET_PARAM(MODELE,'Reglage') rend un réglage du modèle : Name, Blocks,
%   et ceux de la boîte « Paramètres de configuration » — StopTime,
%   Solver, FixedStep... —, avec leur valeur par défaut quand on ne les a
%   pas posés. Un réglage posé par ADD_PARAM se lit de même.
%
%   GET_PARAM(MODELE,H,'Reglage'), H une poignée de port, rend un réglage
%   du signal qui part de ce port — Name, DataLogging... — ou PortType,
%   PortNumber, Parent.
%
%   C'est le pendant de SET_PARAM. Un paramètre que le bloc n'a pas lève
%   une erreur qui le nomme, plutôt que de rendre une valeur vide dont on
%   ne saurait pas si elle est le réglage ou son absence.
%
%   La forme de MATLAB : V = GET_PARAM(OBJET,'Param'), OBJET un modèle de
%   la session ('modele'), un bloc ('modele/bloc'), une poignée, ou une
%   cellule de ceux-là. Elle répond comme Simulink : les paramètres du
%   dialogue et les réglages de configuration en texte ('3', non 3),
%   BlockType le type de Simulink ('Gain'), Type 'block', 'block_diagram',
%   'port' ou 'line'. S'y ajoutent Handle, LineHandles, PortConnectivity,
%   Lines et, pour un port ou une ligne, Line, SrcBlockHandle,
%   SrcPortHandle, DstBlockHandle, DstPortHandle. Position y est en
%   pixels. Du modèle se lisent aussi Dirty — 'on' s'il a changé depuis
%   son fichier —, FileName, le fichier d'où il vient ou vers lequel on
%   l'a enregistré, SavedSinceLoaded, PreviousFileName pendant un rappel
%   de l'enregistrement, et sa fiche : Created, Creator, ModelVersion,
%   ModelVersionFormat, LastModifiedBy, LastModifiedDate, ModifiedByFormat
%   et ModifiedDateFormat.
%
%   Exemple :
%      m = new_system('essai');
%      m = add_block(m, 'gain', 'g', 'Gain', 2);
%      get_param(m, 'g', 'Gain')            % 2
%      m = set_param(m, 'g', 'Gain', 5);
%      get_param(m, 'g', 'Gain')            % 5
%      get_param(m, 'g').type               % 'gain'
%      get_param(m, 'g', 'Multiplication')  % 'Element-wise(K.*u)', le défaut
%      get_param(m, 'essai/g', 'Ports')     % [1 1 0 0 0 0 0 0]
%      get_param(m, 'Solver')               % 'VariableStepAuto'
%
%   Voir aussi SET_PARAM, ADD_PARAM, ADD_BLOCK, FIND_SYSTEM, NEW_SYSTEM.
    % La forme de MATLAB : le modèle désigné par son nom ou sa poignée.
    if ~isstruct(modele)
        if nargin ~= 2
            error('Simulink:Commands:GetParamArguments', ...
                  ['GET_PARAM(OBJECT,NAME) requires an object, given by its name or handle, and ' ...
                   'a parameter.']);
        end
        valeur = matlibre_sl_nomme('get_param', nargout, modele, nom);
        return
    end
    % Une poignée de port : les réglages du signal qui en part.
    if isnumeric(nom)
        if nargin < 3
            error('Simulink:Commands:GetParamArguments', ...
                  'GET_PARAM(MODEL,PORT,NAME) requires the name of the port parameter.');
        end
        valeur = matlibre_sl_signaux('lire', modele, nom, parametre);
        return
    end
    if nargin == 3 && strcmpi(char(parametre), 'PortHandles')
        valeur = matlibre_sl_signaux('poignees', modele, char(nom));
        return
    end
    if nargin == 3 && strncmpi(char(parametre), 'Compiled', 8)
        valeur = compile(modele, char(nom), char(parametre));
        return
    end
    nom = char(nom);
    if nargin == 3 && strcmpi(char(parametre), 'MaskWSVariables')
        [parent, feuille] = decouper(modele, nom);
        if ~isempty(parent)
            feuille = [parent '/' feuille];
        end
        valeur = matlibre_sl_masque('variablesDe', modele, feuille);
        return
    end
    if nargin == 2
        [trouve, valeur] = reglageModele(modele, nom);
        if trouve
            return
        end
    end
    [parent, feuille] = decouper(modele, nom);
    if ~isempty(parent)
        interieur = matlibre_sl_dedans(modele, parent);
        if nargin < 3
            valeur = get_param(interieur, feuille);
        else
            valeur = get_param(interieur, feuille, parametre);
            if strcmpi(char(parametre), 'Parent')
                valeur = [char(modele.nom) '/' parent];
            end
        end
        return
    end
    i = 0;
    for k = 1:numel(modele.blocs)
        if strcmp(modele.blocs{k}.nom, feuille)
            i = k;
            break
        end
    end
    if i == 0 && nargin == 2 && ~isempty(matlibre_sl_fiche('nom', nom))
        valeur = matlibre_sl_fiche('lire', modele, matlibre_sl_fiche('nom', nom));
        return
    end
    if i == 0
        error('Simulink:Commands:InvSimulinkObjectName', ['Invalid Simulink object name: ' ...
               'no block is named ''%s''.'], nom);
    end
    bloc = modele.blocs{i};
    if nargin < 3
        valeur = bloc;
        return
    end
    champ = char(parametre);
    switch lower(champ)
        case {'blocktype', 'type'}
            valeur = bloc.type;
            return
        case 'name'
            valeur = bloc.nom;
            return
        case 'parent'
            valeur = char(modele.nom);
            return
        case 'ports'
            [ne, ns] = matlibre_sl_ports(bloc);
            valeur = [ne, ns, 0, 0, 0, 0, 0, 0];
            return
    end
    if any(strcmp(matlibre_sl_masque('variables', bloc), champ))
        valeur = matlibre_sl_masque('lire', bloc, champ);
        return
    end
    switch lower(champ)
        case 'referenceblock'
            valeur = '';
            if isfield(bloc, 'reference')
                valeur = bloc.reference;
            end
            return
        case 'linkstatus'
            valeur = 'none';
            if isfield(bloc, 'reference')
                valeur = 'resolved';
            end
            return
    end
    entree = matlibre_sl_catalogue('type', bloc.type);
    if strcmpi(champ, 'ObjectParameters')
        valeur = parametresObjet(entree);
        return
    end
    if strcmpi(champ, 'DialogParameters')
        valeur = struct();
        for k = 1:size(entree.params, 1)
            nature = entree.params{k, 3};
            if iscell(nature)
                description = struct('Type', 'enum', 'Enum', {nature});
            else
                description = struct('Type', 'string', 'Enum', {{}});
            end
            valeur.(entree.params{k, 1}) = description;
        end
        return
    end
    % Les réglages du masque, que tout bloc peut porter : sans masque, Mask
    % vaut 'off' et les autres leur défaut.
    canon = matlibre_sl_masque('canon', champ);
    if ~isempty(canon)
        valeur = matlibre_sl_masque('reglage', bloc, canon);
        return
    end
    canon = matlibre_sl_catalogue('parametre', entree, champ);
    if isempty(canon)
        error('Simulink:Commands:ParamUnknown', ...
              'Block ''%s'' does not have a parameter named ''%s''.', feuille, champ);
    end
    if isfield(bloc.parametres, canon)
        valeur = bloc.parametres.(canon);
        return
    end
    for k = 1:size(entree.params, 1)
        if strcmp(entree.params{k, 1}, canon)
            valeur = entree.params{k, 2};
            return
        end
    end
    [connu, valeur] = defautCommun(modele, bloc, canon);
    if connu
        return
    end
    error('Simulink:Commands:ParamUnknown', ...
          'Block ''%s'' does not have a parameter named ''%s''.', feuille, champ);
end

% Ce que vaut un réglage que tout bloc porte quand on ne l'a pas posé : le
% défaut de Simulink, et pour Position le cadre que la mise en place donne
% au bloc — celui qu'OPEN_SYSTEM trace.
function [connu, valeur] = defautCommun(modele, bloc, nom)
    connu = true;
    switch nom
        case 'Position'
            g = matlibre_sl_geometrie(modele, []);   % sans les icônes, qui peuvent la lire
            k = find(strcmp({g.blocs.nom}, char(bloc.nom)), 1);
            valeur = [g.blocs(k).gauche, g.blocs(k).haut, g.blocs(k).droite, g.blocs(k).bas];
        case 'Orientation'
            valeur = 'right';
        case 'ForegroundColor'
            valeur = 'black';
        case 'BackgroundColor'
            valeur = 'white';
        case 'ShowName'
            valeur = 'on';
        case {'Description', 'Tag', 'Priority', 'AttributesFormatString'}
            valeur = '';
        case 'NamePlacement'
            valeur = 'normal';
        case 'FontSize'
            valeur = -1;
        case 'FontName'
            valeur = 'auto';
        case {'DropShadow', 'Commented'}
            valeur = 'off';
        case 'UserData'
            valeur = [];
        otherwise
            % un rappel que le bloc ne porte pas est vide
            connu = any(strcmp(nom, matlibre_sl_catalogue('rappels')));
            valeur = '';
    end
end

% Tous les paramètres d'un bloc, comme les décrit ObjectParameters : ceux
% de son dialogue, réglables, ceux que tout bloc porte, et ceux qui se
% lisent sans se régler.
function valeur = parametresObjet(entree)
    valeur = struct();
    for k = 1:size(entree.params, 1)
        nature = entree.params{k, 3};
        if iscell(nature)
            valeur.(entree.params{k, 1}) = struct('Type', 'enum', 'Enum', {nature}, ...
                                                  'Attributes', {{'read-write'}});
        else
            valeur.(entree.params{k, 1}) = struct('Type', 'string', 'Enum', {{}}, ...
                                                  'Attributes', {{'read-write'}});
        end
    end
    for nom = [{'Name', 'Mask', 'MaskType'}, matlibre_sl_catalogue('communs')]
        if ~isfield(valeur, nom{1})
            valeur.(nom{1}) = struct('Type', 'string', 'Enum', {{}}, 'Attributes', {{'read-write'}});
        end
    end
    for nom = {'Parent', 'BlockType', 'Ports', 'PortHandles', 'LinkStatus', 'ReferenceBlock', ...
               'DialogParameters', 'ObjectParameters', 'CompiledSampleTime', ...
               'CompiledPortWidths', 'CompiledPortDimensions', 'CompiledPortDimensionsMode', ...
               'CompiledPortDataTypes', ...
               'CompiledPortComplexSignals'}
        valeur.(nom{1}) = struct('Type', 'string', 'Enum', {{}}, 'Attributes', {{'read-only'}});
    end
end

% Ce que la compilation sait d'un bloc : sa période, la largeur, les
% dimensions, le type et la complexité de ses ports. Le modèle se compile
% le temps de la lecture, comme sous model([], [], [], 'compile').
function valeur = compile(modele, nom, champ)
    modele = matlibre_sl_modele(modele);
    prefixe = [char(modele.nom) '/'];
    if strncmp(nom, prefixe, numel(prefixe))
        nom = nom(numel(prefixe) + 1:end);
    end
    c = matlibre_sl_compiler(modele, struct('silencieux', true, 'tFinal', 0));
    k = find(strcmp(c.chemins, [prefixe nom]), 1);
    if isempty(k)
        error('Simulink:Commands:InvSimulinkObjectName', ...
              ['Invalid Simulink object name: no compiled block of ''%s'' is named ' ...
               '''%s''.'], char(modele.nom), nom);
    end
    entrees = c.entrees{k};
    sorties = c.portDebut(k) + (0:c.nOut(k) - 1);
    switch lower(champ)
        case 'compiledsampletime'
            t = c.cadence(k);
            if t == 0 && c.majeurSeul(k)
                valeur = [0 1];
            elseif isinf(t)
                valeur = [Inf 0];
            else
                valeur = [t c.decalage(k)];
            end
        case 'compiledportwidths'
            valeur = struct('Inport', largeurs(c, entrees), 'Outport', largeurs(c, sorties));
        case 'compiledportdimensions'
            valeur = struct('Inport', dimensions(c, entrees), 'Outport', dimensions(c, sorties));
        case 'compiledportdimensionsmode'
            % 1 pour un signal de taille variable, 0 sinon
            valeur = struct('Inport', modes(c, entrees), 'Outport', modes(c, sorties));
        case 'compiledportdatatypes'
            valeur = struct('Inport', {typesDesPorts(c, entrees)}, ...
                            'Outport', {typesDesPorts(c, sorties)});
        case 'compiledportcomplexsignals'
            valeur = struct('Inport', complexes(c, entrees), 'Outport', complexes(c, sorties));
        otherwise
            error('Simulink:Commands:ParamUnknown', ...
                  'Block ''%s'' does not have a parameter named ''%s''.', nom, champ);
    end
end

function w = largeurs(c, ports)
    w = ones(1, numel(ports));
    for i = 1:numel(ports)
        if ports(i) > 0
            w(i) = prod(c.dims{ports(i)});
        end
    end
end

% Les dimensions de chaque port, à la suite : [1 n] pour un vecteur, [2 l c]
% pour une matrice, comme Simulink les range.
function d = dimensions(c, ports)
    d = zeros(1, 0);
    for i = 1:numel(ports)
        taille = [1 1];
        if ports(i) > 0
            taille = c.dims{ports(i)};
        end
        if any(taille == 1)
            d = [d, 1, prod(taille)]; %#ok<AGROW>
        else
            d = [d, numel(taille), taille]; %#ok<AGROW>
        end
    end
end

function m = modes(c, ports)
    m = zeros(1, numel(ports));
    m(ports > 0) = c.varSize(ports(ports > 0));
end

function t = typesDesPorts(c, ports)
    t = cell(1, numel(ports));
    for i = 1:numel(ports)
        t{i} = 'double';
        if ports(i) > 0
            t{i} = matlibre_sl_types('nom', c.typePort(ports(i)));
        end
    end
end

function x = complexes(c, ports)
    x = false(1, numel(ports));
    for i = 1:numel(ports)
        if ports(i) > 0
            x(i) = logical(c.complexePort(ports(i)));
        end
    end
end

% Un réglage du modèle : Name, Blocks, un réglage de configuration — avec
% son défaut —, ou un réglage posé par ADD_PARAM. Un bloc qui porte le
% même nom l'emporte, pour qu'aucun bloc ne devienne illisible.
function [trouve, valeur] = reglageModele(modele, nom)
    trouve = true;
    valeur = [];
    for k = 1:numel(modele.blocs)
        if strcmp(modele.blocs{k}.nom, nom)
            trouve = false;
            return
        end
    end
    if strcmpi(nom, 'Name')
        valeur = modele.nom;
        return
    end
    if strcmpi(nom, 'ModelWorkspace')
        valeur = matlibre_sl_espace('lire', char(modele.nom));
        return
    end
    switch lower(nom)
        case 'simulationstatus'
            valeur = 'stopped';   % aucune simulation ne tourne quand on la lit
            return
        case 'simulationtime'
            valeur = 0;
            return
        case 'blockdiagramtype'
            valeur = 'model';
            if isfield(modele, 'parametres') && isfield(modele.parametres, 'BlockDiagramType')
                valeur = lower(char(modele.parametres.BlockDiagramType));
            end
            return
    end
    if strcmpi(nom, 'Blocks')
        valeur = cell(1, numel(modele.blocs));
        for i = 1:numel(modele.blocs)
            valeur{i} = modele.blocs{i}.nom;
        end
        return
    end
    canon = matlibre_sl_config('nom', nom);
    if ~isempty(canon)
        config = matlibre_sl_config('lire', modele);
        valeur = config.(canon);
        return
    end
    if isfield(modele, 'parametres') && isfield(modele.parametres, nom)
        valeur = modele.parametres.(nom);
        return
    end
    trouve = false;
end

function [parent, feuille] = decouper(modele, nom)
    parent = '';
    feuille = nom;
    for k = 1:numel(modele.blocs)
        if strcmp(modele.blocs{k}.nom, nom)
            return
        end
    end
    if ~any(nom == '/')
        return
    end
    prefixe = [char(modele.nom) '/'];
    if strncmp(nom, prefixe, numel(prefixe))
        [parent, feuille] = decouper(modele, nom(numel(prefixe) + 1:end));
        return
    end
    barre = find(nom == '/', 1, 'last');
    parent = nom(1:barre - 1);
    feuille = nom(barre + 1:end);
end
