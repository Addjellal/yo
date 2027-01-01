function varargout = matlibre_sl_masque(action, varargin)
%MATLIBRE_SL_MASQUE Les masques des sous-systèmes : leurs paramètres, leur espace.
%   Un sous-système masqué montre des paramètres à lui, comme un bloc de
%   la bibliothèque : ses variables de masque. Les blocs qu'il contient
%   les nomment dans leurs propres paramètres — un gain réglé sur 'K' —,
%   et c'est la valeur du masque qui vaut, avant l'espace de travail.
%
%   Le masque se décrit comme dans Simulink, par les paramètres du bloc :
%   Mask ('on'), MaskVariables ('K=@1;nom=&2;' : la variable K prend la
%   première valeur, évaluée ; nom la deuxième, telle quelle),
%   MaskValueString (les valeurs, séparées par « | ») et MaskPrompts
%   (les libellés que la boîte de dialogue montre).
%
%   NOMS = MATLIBRE_SL_MASQUE('variables',BLOC) rend les noms des
%   variables du masque, cellule vide si le bloc n'est pas masqué.
%   V = MATLIBRE_SL_MASQUE('lire',BLOC,NOM) rend la valeur, en texte, de
%   la variable NOM ; BLOC = MATLIBRE_SL_MASQUE('poser',BLOC,NOM,V) la
%   change.
%   W = MATLIBRE_SL_MASQUE('espace',BLOC,PARENT,CHEMIN) évalue les
%   variables du masque dans l'espace PARENT — celui du masque qui
%   l'englobe, ou l'espace de travail — et rend la structure qui les
%   porte.
%   V = MATLIBRE_SL_MASQUE('evaluer',TEXTE,ESPACE,CHEMIN,NOM) évalue une
%   expression : les variables du masque d'abord, puis celles de l'espace
%   de travail.
%
%   Le reste sert la classe SIMULINK.MASK :
%   'masque' dit si le bloc est masqué, 'ouvre' si son masque lui donne un
%   espace. 'decrire' rend ses paramètres, une structure par paramètre
%   (Name, Prompt, Type, TypeOptions, Value, Evaluate...) ; 'poserListe'
%   les range. 'canon', 'reglage' et 'regler' lisent et posent les
%   réglages Mask..., MaskType, MaskDisplay, MaskStyles... de GET_PARAM et
%   SET_PARAM. 'demasquer' retire tout.
%   'promouvoir' donne aux blocs du dedans la valeur des paramètres promus.
%   'initialiser' exécute, sur un modèle qu'on va simuler, les codes
%   d'initialisation qui changent le contenu de leur bloc ; 'appliquer' le
%   fait pour un bloc de la session qu'on vient de régler. 'courant' dit
%   quel code s'exécute — celui d'un masque ou d'un rappel — : le champ
%   bloc est ce que GCB désigne alors, systeme ce que GCS désigne.
%   MATLIBRE_SL_MASQUE('courant',BLOC,SYSTEME) entre dans un rappel et rend
%   l'état d'avant, que MATLIBRE_SL_MASQUE('courant',AVANT) rétablit.
%   [W,S] = MATLIBRE_SL_MASQUE('contexte',MODELE,SYSTEME) rend l'espace dans
%   lequel les blocs du SYSTEME, chemin dans le MODELE, évaluent leurs masques,
%   et ce système, une fois exécutés les codes qui changent leur bloc ;
%   'variablesDe' rend MaskWSVariables d'un bloc, évalué là où il est.
%
%   MATLIBRE_SL_MASQUE('verifierNom',BLOC,NOM) refuse le nom d'un paramètre
%   de masque que le bloc porte déjà, et ('verifierPromu',BLOC,DESIGNATION) un
%   paramètre à promouvoir qu'il n'a pas.
%
%   Une valeur qui contient « | » s'écrit « \| » dans MaskValueString.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      b = struct('type', 'subsystem', 'nom', 's', 'parametres', ...
%                 struct('Mask', 'on', 'MaskVariables', 'K=@1;tau=@2;', ...
%                        'MaskValueString', '2|0.5'));
%      matlibre_sl_masque('lire', b, 'tau')                  % '0.5'
%      W = matlibre_sl_masque('espace', b, struct(), 's');
%      matlibre_sl_masque('evaluer', 'K / tau', W, 's/g', 'Gain')   % 4
%
%   Voir aussi SET_PARAM, GET_PARAM, ADD_BLOCK.
    switch char(action)
        case 'courant'
            varargout{1} = courant(varargin{:});
        case 'masque'
            varargout{1} = masque(varargin{1});
        case 'ouvre'
            varargout{1} = ouvre(varargin{1});
        case 'decrire'
            varargout{1} = decrire(varargin{1});
        case 'poserListe'
            varargout{1} = poserListe(varargin{:});
        case 'parametreVide'
            varargout{1} = parametreVide();
        case 'canon'
            varargout{1} = canon(varargin{1});
        case 'reglage'
            varargout{1} = lireReglage(varargin{:});
        case 'variablesDe'
            varargout{1} = variablesDe(varargin{:});
        case 'regler'
            varargout{1} = poserReglage(varargin{:});
        case 'demasquer'
            varargout{1} = demasquer(varargin{1});
        case 'champ'
            varargout{1} = poserChamp(varargin{:});
        case 'promouvoir'
            varargout{1} = promouvoir(varargin{:});
        case 'modifie'
            varargout{1} = modifie(varargin{1});
        case 'initialiser'
            varargout{1} = initialiser(varargin{:});
        case 'contexte'
            [varargout{1:2}] = contexte(varargin{:});
        case 'appliquer'
            appliquer(varargin{1});
        case 'lu'
            varargout{1} = lu(varargin{1});
        case 'ranger'
            rangerBloc(varargin{:});
        case 'copier'
            varargout{1} = copier(varargin{:});
        case 'commencer'
            varargout{1} = commencer(varargin{:});
        case 'verifierNom'
            verifierNom(varargin{:});
        case 'verifierPromu'
            verifierPromu(varargin{:});
        case 'variables'
            [varargout{1}, varargout{2}] = variables(varargin{1});
        case 'lire'
            varargout{1} = lire(varargin{:});
        case 'poser'
            varargout{1} = poser(varargin{:});
        case 'espace'
            varargout{1} = espace(varargin{:});
        case 'evaluer'
            varargout{1} = evaluer(varargin{:});
        otherwise
            error('Simulink:Masque:Action', 'Action inconnue : %s.', char(action));
    end
end

function oui = masque(bloc)
    oui = isfield(bloc, 'parametres') && isfield(bloc.parametres, 'Mask') && ...
          strcmpi(char(bloc.parametres.Mask), 'on');
end

% Les noms, le rang de la valeur de chacun, et s'il s'évalue (@) ou se
% prend tel quel (&).
function [noms, details] = variables(bloc)
    noms = {};
    details = struct('rang', {}, 'evalue', {});
    if ~masque(bloc) || ~isfield(bloc.parametres, 'MaskVariables')
        return
    end
    for morceau = strsplit(char(bloc.parametres.MaskVariables), ';')
        texte = strtrim(morceau{1});
        if isempty(texte)
            continue
        end
        jetons = regexp(texte, '^([A-Za-z]\w*)\s*=\s*([@&])\s*(\d+)$', 'tokens', 'once');
        if isempty(jetons)
            error('Simulink:Masks:InvalidMaskVariables', ...
                  ['Mask variable ''%s'' of block ''%s'' cannot be parsed: write ' ...
                   '''name=@1;'' for an evaluated value, ''name=&1;'' for ' ...
                   'text.'], texte, bloc.nom);
        end
        noms{end + 1} = jetons{1}; %#ok<AGROW>
        details(end + 1) = struct('rang', str2double(jetons{3}), ...
                                  'evalue', jetons{2} == '@'); %#ok<AGROW>
    end
end

function valeurs = valeursDe(bloc)
    valeurs = {};
    if isfield(bloc.parametres, 'MaskValueString')
        % « \| » est une barre dans une valeur
        texte = strrep(char(bloc.parametres.MaskValueString), '\|', char(1));
        valeurs = strrep(strsplit(texte, '|'), char(1), '|');
    end
end

function texte = valeursJointes(valeurs)
    texte = strjoin(strrep(valeurs, '|', '\|'), '|');
end

function v = lire(bloc, nom)
    [noms, details] = variables(bloc);
    rang = find(strcmp(noms, nom), 1);
    if isempty(rang)
        error('Simulink:Masks:UnknownParameter', ...
              'The mask of block ''%s'' has no variable ''%s''.', bloc.nom, nom);
    end
    valeurs = valeursDe(bloc);
    v = '';
    if details(rang).rang <= numel(valeurs)
        v = valeurs{details(rang).rang};
    end
end

function bloc = poser(bloc, nom, v)
    [noms, details] = variables(bloc);
    rang = find(strcmp(noms, nom), 1);
    if isempty(rang)
        error('Simulink:Masks:UnknownParameter', ...
              'The mask of block ''%s'' has no variable ''%s''.', bloc.nom, nom);
    end
    if isnumeric(v) || islogical(v)
        if isscalar(v)
            v = num2str(double(v), 17);
        else
            v = mat2str(double(v), 17);
        end
    end
    v = char(v);
    P = decrire(bloc);
    if strcmp(P(rang).Type, 'checkbox')
        v = matlibre_sl_parametre('choix', v, nom, {'on', 'off'});
    elseif aChoix(P(rang))
        v = matlibre_sl_parametre('choix', v, nom, P(rang).TypeOptions);
    end
    valeurs = valeursDe(bloc);
    valeurs(end + 1:details(rang).rang) = {''};
    valeurs{details(rang).rang} = v;
    bloc.parametres.MaskValueString = valeursJointes(valeurs);
    if strcmp(P(rang).Type, 'promote') && ~isempty(strtrim(v))
        bloc = regler(bloc, P(rang).TypeOptions, v);
    end
end

% Un menu, ou des boutons dont un seul s'enfonce : la valeur est un des
% choix de TypeOptions.
function oui = aChoix(p)
    oui = any(strcmp(p.Type, {'popup', 'radiobutton'})) && ~isempty(p.TypeOptions);
end

% L'espace d'un masque. MODE 'icone' : un paramètre qui ne s'évalue pas vaut
% [], et un code qui change le bloc ne tourne pas ; 'parametres' : de même,
% et sans aucun code.
function W = espace(bloc, parent, chemin, mode)
    if nargin < 2 || isempty(parent)
        parent = struct();
    end
    if nargin < 3
        chemin = bloc.nom;
    end
    if nargin < 4
        mode = '';
    end
    if isfield(bloc, 'espaceInit')
        W = bloc.espaceInit;   % son code vient de tourner : voir INITIALISER
        return
    end
    icone = any(strcmp(mode, {'icone', 'parametres'}));
    W = parent;
    P = decrire(bloc);
    for k = 1:numel(P)
        try
            W.(P(k).Name) = valeurDansEspace(P(k), parent, bloc.nom, chemin);
        catch erreur
            if ~icone
                rethrow(erreur);
            end
            % « Simulink sets the parameter value to [] » : une variable qui
            % manque n'empêche pas de montrer le bloc
            W.(P(k).Name) = [];
        end
    end
    code = texteDe(bloc, 'MaskInitialization');
    if isempty(strtrim(code)) || strcmp(mode, 'parametres') || (icone && modifie(code))
        return
    end
    W = executerInitialisation(code, W, chemin);
end

% Ce que vaut un paramètre dans l'espace du masque : un texte quand il ne
% s'évalue pas ; sinon 0 ou 1 pour une case à cocher, le rang du choix pour
% un menu, et la valeur de l'expression pour le reste.
function v = valeurDansEspace(p, parent, nomBloc, chemin)
    texte = strtrim(p.Value);
    if strcmp(p.Evaluate, 'off')
        v = texte;
        return
    end
    if isempty(texte)
        if strcmp(p.Type, 'promote')
            v = [];
            return
        end
        error('Simulink:Masks:EmptyValue', ...
              'Mask variable ''%s'' of block ''%s'' has no value.', p.Name, chemin);
    end
    if strcmp(p.Type, 'checkbox') && any(strcmpi(texte, {'on', 'off'}))
        v = double(strcmpi(texte, 'on'));
        return
    end
    if aChoix(p)
        v = find(strcmp(p.TypeOptions, texte), 1);
        if isempty(v)
            error('Simulink:Masks:InvalidPopupValue', ...
                  ['Parameter ''%s'' of block ''%s'' is ''%s'', which is not one of its ' ...
                   'choices: %s.'], p.Name, nomBloc, texte, strjoin(p.TypeOptions, ', '));
        end
        return
    end
    try
        v = evaluerBrut(texte, parent, chemin, p.Name);
    catch erreur
        if ~strcmp(p.Type, 'promote')
            rethrow(erreur);
        end
        v = texte;   % le choix d'un menu, une liste de signes : ce n'est pas une valeur
    end
end

function v = evaluer(texte, W, chemin, nom)
    v = evaluerBrut(char(texte), W, chemin, nom);
    if ~isnumeric(v) && ~islogical(v)
        error('Simulink:Commands:ParametreNonNumerique', ...
              ['Parameter ''%s'' of block ''%s'' is ''%s'', which gives a %s: a ' ...
               'number is required.'], nom, chemin, texte, class(v));
    end
    v = double(v);
end

% L'évaluation se fait ici, dans un espace à part : les variables du
% masque y sont posées, et celles de l'espace de travail qu'on nomme sans
% qu'un masque les porte y sont copiées. Les noms propres à la fonction
% commencent par matlibre__ : une variable de masque ne les heurte pas.
function matlibre__v = evaluerBrut(matlibre__texte, matlibre__W, matlibre__chemin, ...
                                   matlibre__nom)
    matlibre__noms = fieldnames(matlibre__W);
    for matlibre__k = 1:numel(matlibre__noms)
        eval([matlibre__noms{matlibre__k} ' = matlibre__W.(matlibre__noms{matlibre__k});']);
    end
    matlibre__ids = unique(regexp(matlibre__texte, '[A-Za-z]\w*', 'match'));
    % l'espace de travail du modèle passe avant celui de base
    % dans un modèle référencé, c'est son espace de travail qui compte, non
    % celui du modèle qui le référence
    matlibre__source = matlibre__chemin;
    if isfield(matlibre__W, 'matlibre__modele')
        matlibre__source = matlibre__W.matlibre__modele;
    end
    [matlibre__nomsM, matlibre__valeursM, matlibre__dico] = ...
        matlibre_sl_espace('variables', matlibre__source);
    matlibre__base = matlibre_sl_espace('base', matlibre__source);
    for matlibre__k = 1:numel(matlibre__ids)
        matlibre__id = matlibre__ids{matlibre__k};
        if any(strcmp(matlibre__noms, matlibre__id)) || strncmp(matlibre__id, 'matlibre__', 10)
            continue
        end
        matlibre__j = find(strcmp(matlibre__nomsM, matlibre__id), 1);
        if ~isempty(matlibre__j) && matlibre__dico(matlibre__j) && matlibre__base && ...
           matlibre_sl_double(matlibre__id, matlibre__valeursM{matlibre__j})
            error('Simulink:Data:DuplicateDefinition', ...
                  ['La variable ' ...
                   '''%s'', que lit le parametre ''%s'' du bloc ''%s'', est definie ' ...
                   'dans le dictionnaire de donnees du modele et, autrement, dans l''espace de ' ...
                   'travail de base : retirez-la de l''un des deux, ou posez ' ...
                   'EnableAccessToBaseWorkspace a ''off''.'], matlibre__id, matlibre__nom, ...
                  matlibre__chemin);
        end
        if ~isempty(matlibre__j)
            matlibre__x = matlibre__valeursM{matlibre__j};
            if isa(matlibre__x, 'Simulink.Parameter')
                matlibre__x = matlibre_sl_parametre('valeur', matlibre__x, matlibre__id, ...
                                                    matlibre__chemin, matlibre__nom);
            end
            eval([matlibre__id ' = matlibre__x;']);
        elseif matlibre__base && evalin('base', ...
                                        sprintf('exist(''%s'', ''var'')', matlibre__id)) == 1
            matlibre__x = evalin('base', matlibre__id);
            % un Simulink.Parameter y vaut sa valeur, comme hors masque
            if isa(matlibre__x, 'Simulink.Parameter')
                matlibre__x = matlibre_sl_parametre('valeur', matlibre__x, matlibre__id, ...
                                                    matlibre__chemin, matlibre__nom);
            end
            eval([matlibre__id ' = matlibre__x;']);
        end
    end
    try
        matlibre__v = eval(matlibre__texte);
    catch matlibre__err
        if ~matlibre__base
            error('Simulink:Data:BaseWorkspaceAccessDisabled', ...
                  ['Le parametre ''%s'' du bloc ''%s'' vaut ''%s'', et cette expression ne ' ...
                   's''evalue ni dans l''espace du masque, ni dans celui du modele, ni dans ' ...
                   'son dictionnaire de donnees ; l''espace de travail de base lui est ferme ' ...
                   '(EnableAccessToBaseWorkspace vaut ''off'') : %s'], matlibre__nom, ...
                  matlibre__chemin, matlibre__texte, matlibre__err.message);
        end
        error('Simulink:Commands:ParametreNonEvalue', ...
              ['Parameter ''%s'' of block ''%s'' is ''%s'', and this expression cannot ' ...
               'be evaluated in the mask workspace or in the base workspace: %s'], ...
              matlibre__nom, matlibre__chemin, matlibre__texte, matlibre__err.message);
    end
end

% --- le code d'initialisation --------------------------------------------

% « Initialization commands run in the mask workspace, not the base
% workspace » : le code ne voit que les variables du masque, et celles qu'il
% pose y restent. Pendant qu'il tourne, GCB est ce bloc.
function W = executerInitialisation(code, W, chemin)
    avant = courant();
    courant(struct('bloc', chemin, 'systeme', systemeDuBloc(chemin), 'masque', chemin));
    try
        W = executerCode(code, W);
    catch erreur
        courant(avant);
        error('Simulink:Masking:Bad_Init_Commands', ...
              'Initialization commands of block ''%s'' cannot be evaluated: %s', chemin, ...
              erreur.message);
    end
    courant(avant);
end

function matlibre__W = executerCode(matlibre__code, matlibre__W)
    matlibre__noms = fieldnames(matlibre__W);
    for matlibre__k = 1:numel(matlibre__noms)
        eval([matlibre__noms{matlibre__k} ' = matlibre__W.(matlibre__noms{matlibre__k});']);
    end
    eval(matlibre__code);
    matlibre__noms = who;
    for matlibre__k = 1:numel(matlibre__noms)
        if ~strncmp(matlibre__noms{matlibre__k}, 'matlibre__', 10) && ...
           ~strcmp(matlibre__noms{matlibre__k}, 'ans')
            matlibre__W.(matlibre__noms{matlibre__k}) = eval(matlibre__noms{matlibre__k});
        end
    end
end

% Le code en cours : le bloc et le système que GCB et GCS désignent, et le
% bloc masqué dont l'initialisation tourne.
function avant = courant(etat, systeme)
    persistent actuel
    if isempty(actuel)
        actuel = struct('bloc', '', 'systeme', '', 'masque', '');
    end
    avant = actuel;
    if nargin == 1
        actuel = etat;
    elseif nargin == 2
        if isempty(systeme)
            systeme = systemeDuBloc(etat);
        end
        actuel = struct('bloc', etat, 'systeme', systeme, 'masque', avant.masque);
    end
end

function systeme = systemeDuBloc(chemin)
    systeme = chemin(1:max(0, find(chemin == '/', 1, 'last') - 1));
end

% Le code change-t-il le modèle, ou ne calcule-t-il que des variables ? Une
% fonction de l'utilisateur, ou un texte qui s'exécute, peut le changer sans
% que cela se lise ici : le code tourne alors comme s'il le changeait.
function oui = modifie(code)
    oui = ~isempty(regexp(code, ['\<(set_param|add_block|delete_block|add_line|delete_line|' ...
                                 'replace_block|add_param|deleteContents|eval|evalin|evalc|' ...
                                 'feval|run|str2func)\>'], 'once'));
    if oui || isempty(strtrim(code))
        return
    end
    persistent racine
    if isempty(racine)
        racine = fileparts(fileparts(mfilename('fullpath')));
    end
    % les mots du code, hors des commentaires et des textes
    nu = regexprep(code, '''[^''\n]*''|"[^"\n]*"|%[^\n]*', ' ');
    mots = unique(regexp(nu, '\.?\w+', 'match'));    % « .champ » n'est pas un nom
    for mot = mots(cellfun(@isvarname, mots))
        if exist(mot{1}, 'file') == 2 && ~startsWith(which(mot{1}), racine)
            oui = true;
            return
        end
    end
end

function oui = aModifier(modele)
    oui = false;
    for k = 1:numel(modele.blocs)
        b = modele.blocs{k};
        if ouvre(b) && modifie(texteDe(b, 'MaskInitialization'))
            oui = true;
            return
        end
        dedans = interieurDe(b);
        if ~isempty(dedans) && aModifier(dedans)
            oui = true;
            return
        end
    end
end

function dedans = interieurDe(bloc)
    dedans = [];
    if strcmp(bloc.type, 'subsystem') && isfield(bloc.parametres, 'Model') && ...
       isstruct(bloc.parametres.Model) && isfield(bloc.parametres.Model, 'blocs')
        dedans = bloc.parametres.Model;
    end
end

% Les codes qui changent leur bloc le désignent par son nom, dans la
% session : le modèle à simuler y prend sa place le temps qu'ils tournent,
% du masque le plus extérieur au plus intérieur. Les variables calculées
% restent dans le bloc (espaceInit) : le code ne tourne qu'une fois.
function modele = initialiser(modele, W0)
    if nargin < 2
        W0 = struct();
    end
    if ~isfield(modele, 'nom') || ~aModifier(modele)
        return
    end
    nom = char(modele.nom);
    connu = matlibre_sl_ouverts('connu', nom);
    if connu
        avant = matlibre_sl_ouverts('lire', nom);
        figureAvant = matlibre_sl_ouverts('figure', nom);
        info = matlibre_sl_ouverts('info', nom);
    end
    matlibre_sl_ouverts('inscrire', nom, modele);
    try
        espaces = parcourir(nom, '', W0, {});
        modele = matlibre_sl_ouverts('lire', nom);
    catch erreur
        remettre();
        rethrow(erreur);
    end
    remettre();
    for k = 1:size(espaces, 1)
        modele = marquer(modele, espaces{k, 1}, espaces{k, 2});
    end

    function remettre()
        if connu
            matlibre_sl_ouverts('inscrire', nom, avant, figureAvant);
            matlibre_sl_ouverts('noter', nom, info);
        else
            matlibre_sl_ouverts('retirer', nom);
        end
    end
end

function espaces = parcourir(racine, systeme, W, espaces)
    S = matlibre_sl_dedans(matlibre_sl_ouverts('lire', racine), systeme);
    noms = cellfun(@(b) char(b.nom), S.blocs, 'UniformOutput', false);
    noms = noms(calcules(racine, systeme, S));
    for k = 1:numel(noms)
        chemin = noms{k};
        if ~isempty(systeme)
            chemin = [systeme '/' chemin]; %#ok<AGROW>
        end
        bloc = blocDe(racine, systeme, noms{k});
        if isempty(bloc)
            continue   % le code d'un autre l'a retiré
        end
        % seuls comptent les masques sur le chemin d'un code qui change son
        % bloc : les autres s'évaluent au dépliage, s'ils y viennent
        if ~aModifier(struct('blocs', {{bloc}}))
            continue
        end
        interieur = W;
        if ouvre(bloc)
            interieur = initialiserBloc(bloc, racine, chemin, W);
            espaces(end + 1, :) = {chemin, interieur}; %#ok<AGROW>
            bloc = blocDe(racine, systeme, noms{k});
        end
        if ~isempty(bloc) && ~isempty(interieurDe(bloc))
            espaces = parcourir(racine, chemin, interieur, espaces);
        end
    end
end

% Les blocs d'un système qui calculeront : dans un sous-système à variantes,
% la seule variante active.
function oui = calcules(racine, systeme, S)
    oui = true(1, numel(S.blocs));
    if isempty(systeme)
        return
    end
    [dessus, feuille] = couper(systeme);
    porteur = blocDe(racine, dessus, feuille);
    if ~isfield(porteur.parametres, 'Variant') || ~strcmpi(char(porteur.parametres.Variant), 'on')
        return
    end
    try
        [k, choix] = matlibre_sl_varianteActive(S, porteur.parametres, [racine '/' systeme]);
    catch
        return   % le dépliage dira ce qui ne va pas
    end
    oui(choix) = false;
    if k > 0
        oui(choix(k)) = true;
    end
end

% « an error is generated if a masked library block tries to modify its
% contents in any way » sans SelfModifiable.
function W = initialiserBloc(bloc, racine, chemin, parent)
    W = espace(bloc, parent, [racine '/' chemin]);
    if ~isfield(bloc, 'reference') || isempty(bloc.reference) || ...
       strcmp(lireReglage(bloc, 'MaskSelfModifiable'), 'on')
        return
    end
    [systeme, feuille] = couper(chemin);
    apres = blocDe(racine, systeme, feuille);
    if ~isequal(interieurDe(bloc), interieurDe(apres))
        error('Simulink:Masks:NotSelfModifiable', ...
              ['The initialization commands of block ''%s'' modify its contents: this ' ...
               'library block must be self-modifiable (MaskSelfModifiable ''on'').'], ...
              [racine '/' chemin]);
    end
end

function bloc = blocDe(racine, systeme, nom)
    S = matlibre_sl_dedans(matlibre_sl_ouverts('lire', racine), systeme);
    bloc = [];
    for k = 1:numel(S.blocs)
        if strcmp(S.blocs{k}.nom, nom)
            bloc = S.blocs{k};
        end
    end
end

function [systeme, feuille] = couper(chemin)
    barre = find(chemin == '/', 1, 'last');
    if isempty(barre)
        systeme = '';
        feuille = chemin;
    else
        systeme = chemin(1:barre - 1);
        feuille = chemin(barre + 1:end);
    end
end

function modele = marquer(modele, chemin, W)
    [systeme, feuille] = couper(chemin);
    S = matlibre_sl_dedans(modele, systeme);
    k = matlibre_sl_indice(S, feuille);
    S.blocs{k}.espaceInit = W;
    modele = matlibre_sl_remplacer(modele, systeme, S);
end

function [W, S] = contexte(modele, systeme)
    W = struct();
    try
        modele = initialiser(modele);
    catch
        % un code qui échoue le dira à la simulation, et par son icône
    end
    S = modele;
    chemin = char(modele.nom);
    for etape = strsplit(systeme, '/')
        if isempty(etape{1})
            continue
        end
        parent = S.blocs{matlibre_sl_indice(S, etape{1})};
        chemin = [chemin '/' etape{1}]; %#ok<AGROW>
        if ouvre(parent)
            W = espaceMontre(parent, W, chemin);
        end
        S = interieurDe(parent);
    end
end

% L'espace d'un masque qu'on ne fait que montrer : un code qui échoue laisse
% les paramètres, et n'empêche pas d'ouvrir le bloc pour le réparer.
function W = espaceMontre(bloc, parent, chemin)
    try
        W = espace(bloc, parent, chemin, 'icone');
    catch
        W = espace(bloc, parent, chemin, 'parametres');
    end
end

% Les variables du masque d'un bloc, évaluées là où il est dans le modèle.
function V = variablesDe(modele, chemin)
    [systeme, feuille] = couper(chemin);
    [parent, S] = contexte(modele, systeme);
    bloc = S.blocs{matlibre_sl_indice(S, feuille)};
    V = variablesEspace(espace(bloc, parent, [char(modele.nom) '/' chemin], 'icone'));
end

% SET_PARAM vient de régler un bloc de la session : si son code change son
% contenu, il tourne aussitôt, comme dans Simulink.
function appliquer(cheminComplet)
    barre = find(cheminComplet == '/', 1);
    if isempty(barre)
        return
    end
    racine = cheminComplet(1:barre - 1);
    chemin = cheminComplet(barre + 1:end);
    etat = courant();
    if startsWith([cheminComplet '/'], [etat.masque '/']) && ~isempty(etat.masque)
        return   % c'est ce code-là qui règle le bloc
    end
    [systeme, feuille] = couper(chemin);
    bloc = blocDe(racine, systeme, feuille);
    if isempty(bloc) || ~ouvre(bloc) || ~modifie(texteDe(bloc, 'MaskInitialization'))
        return
    end
    W = struct();
    etapes = strsplit(systeme, '/');
    dessus = '';
    for k = 1:numel(etapes)
        if isempty(etapes{k})
            continue
        end
        parent = blocDe(racine, dessus, etapes{k});
        if ~isempty(dessus)
            dessus = [dessus '/']; %#ok<AGROW>
        end
        dessus = [dessus etapes{k}]; %#ok<AGROW>
        if ouvre(parent)
            W = espaceMontre(parent, W, [racine '/' dessus]);
        end
    end
    try
        initialiserBloc(bloc, racine, chemin, W);
    catch erreur
        % une variable peut venir plus tard : la simulation la réclamera
        if ~any(strcmp(erreur.identifier, {'Simulink:Commands:ParametreNonEvalue', ...
                                           'Simulink:Masks:EmptyValue'}))
            rethrow(erreur);
        end
    end
end

% --- les paramètres promus -------------------------------------------------

% Un paramètre de type 'promote' règle ceux du dedans que nomme TypeOptions
% ('bloc/Gain', ou 'Gain' pour un bloc qui n'est pas un sous-système).
function bloc = promouvoir(bloc, W)
    P = decrire(bloc);
    for k = 1:numel(P)
        if ~strcmp(P(k).Type, 'promote') || isempty(strtrim(P(k).Value))
            continue
        end
        bloc = regler(bloc, P(k).TypeOptions, W.(P(k).Name));
    end
end

function bloc = regler(bloc, designations, v)
    for j = 1:numel(designations)
        [cible, parametre] = verifierPromu(bloc, designations{j});
        if isempty(cible)
            bloc.parametres.(parametre) = v;
        else
            bloc.parametres.Model = set_param(bloc.parametres.Model, cible, parametre, v);
        end
    end
end

% Le bloc du dedans, vide pour BLOC lui-même, et le paramètre que désigne un
% paramètre promu. Un nom que le bloc n'a pas se refuse : rangé, il
% arrêterait toutes les simulations, même une fois le masque retiré.
function [cible, parametre] = verifierPromu(bloc, designation)
    [cible, parametre] = couper(designation);
    if isempty(cible)
        nom = matlibre_sl_catalogue('parametre', matlibre_sl_catalogue('type', bloc.type), ...
                                    parametre);
        if isempty(nom)
            error('Simulink:Masking:InvalidPromotion', ...
                  'Block ''%s'' does not have a parameter named ''%s'' to promote.', ...
                  bloc.nom, parametre);
        end
        parametre = nom;
        return
    end
    S = interieurDe(bloc);
    if isempty(S)
        error('Simulink:Masking:InvalidPromotion', ...
              'Block ''%s'' has no block named ''%s'' to promote a parameter from.', ...
              bloc.nom, cible);
    end
    get_param(S, cible, parametre);
end

% « The mask parameter name must not match the built-in parameter name »
% (page de Simulink.MaskParameter) : SET_PARAM ne saurait plus lequel régler,
% et un masque qui aurait un Position ne se déplacerait plus. Model est le
% rangement de MatLibre, non un paramètre de Simulink.
function verifierNom(bloc, nom)
    S = struct('nom', 'm', 'blocs', {{bloc}});
    pris = [fieldnames(get_param(S, bloc.nom, 'ObjectParameters')); {'Type'}];
    if any(strcmp(setdiff(pris, {'Model'}), nom)) || strcmp(canon(nom), nom)
        error('Simulink:Masking:InvalidParameterName', ...
              ['Mask parameter name ''%s'' is not valid: block ''%s'' already has a ' ...
               'built-in parameter with this name.'], nom, bloc.nom);
    end
end

% --- les blocs de la session, pour SIMULINK.MASK ---------------------------

function bloc = lu(objet)
    [racine, chemin, genre] = matlibre_sl_nomme('systeme', objet);
    bloc = [];
    if strcmp(genre, 'bloc')
        [systeme, feuille] = couper(chemin);
        bloc = blocDe(racine, systeme, feuille);
    end
end

function rangerBloc(objet, bloc)
    [racine, chemin] = matlibre_sl_nomme('systeme', objet);
    [systeme, feuille] = couper(chemin);
    modele = matlibre_sl_ouverts('lire', racine);
    S = matlibre_sl_dedans(modele, systeme);
    S.blocs{matlibre_sl_indice(S, feuille)} = bloc;
    matlibre_sl_nomme('ranger', racine, matlibre_sl_remplacer(modele, systeme, S));
    appliquer([racine '/' chemin]);
end

% Le masque de SOURCE remplace celui de BLOC.
function bloc = copier(bloc, source)
    bloc = demasquer(bloc);
    noms = reglages();
    noms = [noms(:, 1); {'BlockDVGIcon'}];
    for k = 1:numel(noms)
        if isfield(source.parametres, noms{k})
            bloc.parametres.(noms{k}) = source.parametres.(noms{k});
        end
    end
end

% La description d'un paramètre neuf : ce qu'on n'en dit pas prend son
% défaut, qui dépend de son type.
function p = commencer(bloc, varargin)
    P = decrire(bloc);
    pris = {P.Name};
    p = parametreVide();
    if mod(numel(varargin), 2) ~= 0
        error('Simulink:Masking:Arguments', ...
              'The properties of a mask parameter must be name-value pairs.');
    end
    dits = cellfun(@char, varargin(1:2:end), 'UniformOutput', false);
    for k = 1:numel(dits)
        p = poserChamp(p, dits{k}, varargin{2 * k});
    end
    if ~isempty(p.Name)
        verifierNom(bloc, p.Name);
    end
    if isempty(p.Name)
        rang = numel(P) + 1;
        while any(strcmp(pris, sprintf('Parameter%d', rang)))
            rang = rang + 1;
        end
        p.Name = sprintf('Parameter%d', rang);
    elseif any(strcmp(pris, p.Name))
        rang = 1;
        while any(strcmp(pris, sprintf('%s%d', p.Name, rang)))
            rang = rang + 1;
        end
        warning('Simulink:Masking:DuplicateParameterName', ...
                'The mask already has a parameter named ''%s'': the new one is named ''%s%d''.', ...
                p.Name, p.Name, rang);
        p.Name = sprintf('%s%d', p.Name, rang);
    end
    if any(strcmpi(dits, 'Value'))
        return
    end
    switch p.Type
        case 'checkbox'
            p.Value = 'on';
        case {'popup', 'radiobutton'}
            p.Value = '';
            if ~isempty(p.TypeOptions)
                p.Value = p.TypeOptions{1};
            end
        case 'combobox'
            p.Value = '';
            if ~isempty(p.TypeOptions)
                p.Value = p.TypeOptions{1};
            end
        case 'listbox'
            p.Value = ['{' char([39 39]) '}'];
        case 'promote'
            p.Value = valeurPromue(bloc, p.TypeOptions);
        otherwise
            p.Value = '[]';
    end
end

function v = valeurPromue(bloc, designations)
    v = '';
    if isempty(designations)
        return
    end
    [cible, parametre] = couper(designations{1});
    if isempty(cible)
        S = struct('nom', 'm', 'blocs', {{bloc}});
        cible = bloc.nom;
    else
        S = interieurDe(bloc);
    end
    if isempty(S)
        error('Simulink:Masking:InvalidPromotion', ...
              'Block ''%s'' has no block named ''%s'' to promote a parameter from.', ...
              bloc.nom, cible);
    end
    v = get_param(S, cible, parametre);
    if ~ischar(v)
        v = matlibre_sl_nomme('reglage', parametre, v);
    end
end

% --- les réglages Mask... ----------------------------------------------------

function oui = ouvre(bloc)
    oui = masque(bloc) && (~isempty(texteDe(bloc, 'MaskVariables')) || ...
                           ~isempty(texteDe(bloc, 'MaskInitialization')));
end

function t = texteDe(bloc, champ)
    t = '';
    if isfield(bloc.parametres, champ)
        t = char(bloc.parametres.(champ));
    end
end

% Les réglages d'un masque : leur défaut, et leurs choix. Une liste a une
% valeur par paramètre.
function T = reglages()
    oui = {'off', 'on'};
    T = {'Mask', 'off', oui; 'MaskType', '', ''; 'MaskDescription', '', ''; ...
         'MaskHelp', '', ''; 'MaskInitialization', '', ''; 'MaskDisplay', '', ''; ...
         'MaskSelfModifiable', 'off', oui; 'MaskIconFrame', 'on', oui; ...
         'MaskIconOpaque', 'opaque', {'opaque', 'transparent', 'opaque-with-ports'}; ...
         'MaskIconRotate', 'none', {'none', 'port'}; ...
         'MaskPortRotate', 'default', {'default', 'physical'}; ...
         'MaskIconUnits', 'autoscale', {'autoscale', 'pixels', 'normalized'}; ...
         'MaskRunInitForIconRedraw', 'off', {'off', 'on', 'analyze', 'auto'}; ...
         'MaskCallbackFile', '', ''; 'MaskVariables', '', ''; 'MaskValueString', '', ''; ...
         'MaskPrompts', {}, 'liste'; 'MaskStyles', 'edit', 'liste'; ...
         'MaskEnables', 'on', 'liste'; 'MaskVisibilities', 'on', 'liste'; ...
         'MaskCallbacks', '', 'liste'; 'MaskTunableValues', 'on', 'liste'; ...
         'MaskToolTipsDisplay', 'on', 'liste'; 'MaskVarAliases', '', 'liste'; ...
         'MaskTabNames', '', 'liste'; 'MaskConstraintNames', '', 'liste'; ...
         'MaskBehaviors', '', 'liste'; ...
         'MaskValues', '', 'liste'; 'MaskNames', '', 'lecture'; ...
         'MaskWSVariables', '', 'lecture'};
end

% L'écriture en un seul texte de certaines listes : son séparateur.
function T = textes()
    T = {'MaskPromptString', 'MaskPrompts', '|'; 'MaskStyleString', 'MaskStyles', ','; ...
         'MaskEnableString', 'MaskEnables', ','; ...
         'MaskVisibilityString', 'MaskVisibilities', ','; ...
         'MaskCallbackString', 'MaskCallbacks', '|'; ...
         'MaskTunableValueString', 'MaskTunableValues', ','; ...
         'MaskToolTipString', 'MaskToolTipsDisplay', ','; ...
         'MaskTabNameString', 'MaskTabNames', ','};
end

function nom = canon(demande)
    nom = '';
    if ~strncmpi(demande, 'Mask', 4)
        return
    end
    tous = [reglages(); textes()];
    k = find(strcmpi(tous(:, 1), demande), 1);
    if ~isempty(k)
        nom = tous{k, 1};
    end
end

function v = lireReglage(bloc, nom)
    T = textes();
    k = find(strcmp(T(:, 1), nom), 1);
    if ~isempty(k)
        v = strjoin(reshape(lireReglage(bloc, T{k, 2}), 1, []), T{k, 3});
        return
    end
    switch nom
        case 'MaskValues'
            P = decrire(bloc);
            v = {P.Value}.';
            return
        case 'MaskNames'
            v = reshape(variables(bloc), [], 1);
            return
        case 'MaskWSVariables'
            v = variablesEspace(espace(bloc, struct(), bloc.nom, 'icone'));
            return
    end
    T = reglages();
    k = find(strcmp(T(:, 1), nom), 1);
    if ~isequal(T{k, 3}, 'liste')
        v = T{k, 2};
        if isfield(bloc.parametres, nom)
            v = bloc.parametres.(nom);
        end
        return
    end
    n = numel(variables(bloc));
    v = {};
    if isfield(bloc.parametres, nom)
        v = cellstr(bloc.parametres.(nom));
    end
    v = reshape(v, [], 1);
    noms = variables(bloc);
    for j = numel(v) + 1:n
        if strcmp(nom, 'MaskPrompts')
            v{j, 1} = noms{j};
        else
            v{j, 1} = T{k, 2};
        end
    end
end

function S = variablesEspace(W)
    noms = fieldnames(W);
    S = struct('Name', noms.', 'Value', struct2cell(W).');
end

function bloc = poserReglage(bloc, nom, v)
    T = textes();
    k = find(strcmp(T(:, 1), nom), 1);
    if ~isempty(k)
        bloc = poserReglage(bloc, T{k, 2}, decouper(char(v), T{k, 3}));
        return
    end
    T = reglages();
    k = find(strcmp(T(:, 1), nom), 1);
    nature = T{k, 3};
    if isequal(nature, 'lecture')
        error('Simulink:Commands:SetParamReadOnly', 'Parameter %s of block ''%s'' is read-only.', ...
              nom, bloc.nom);
    elseif strcmp(nom, 'MaskValues')
        P = decrire(bloc);
        v = cellstr(v);
        for j = 1:min(numel(P), numel(v))
            bloc = poser(bloc, P(j).Name, v{j});
        end
    elseif isequal(nature, 'liste')
        bloc.parametres.(nom) = reshape(cellstr(v), 1, []);
    elseif iscell(nature)
        v = char(v);
        % les écritures plus anciennes, que ses pages emploient encore
        anciens = {'MaskIconOpaque', 'on', 'opaque'; 'MaskIconOpaque', 'off', 'transparent'; ...
                   'MaskIconRotate', 'on', 'port'; 'MaskIconRotate', 'off', 'none'; ...
                   'MaskIconUnits', 'pixel', 'pixels'};
        j = find(strcmp(anciens(:, 1), nom) & strcmpi(anciens(:, 2), v), 1);
        if ~isempty(j)
            v = anciens{j, 3};
        end
        bloc.parametres.(nom) = matlibre_sl_parametre('choix', v, nom, nature);
    else
        bloc.parametres.(nom) = char(v);
    end
end

% Coupe aux séparateurs qui ne sont pas entre parenthèses : le style
% « popup(a|b),edit » en compte deux.
function morceaux = decouper(texte, separateur)
    morceaux = {};
    if isempty(texte)
        return
    end
    profondeur = cumsum((texte == '(') - (texte == ')'));
    bornes = [0, find(texte == separateur & profondeur == 0), numel(texte) + 1];
    for k = 1:numel(bornes) - 1
        morceaux{k} = texte(bornes(k) + 1:bornes(k + 1) - 1); %#ok<AGROW>
    end
end

function bloc = demasquer(bloc)
    noms = reglages();
    noms = noms(:, 1);
    presents = noms(isfield(bloc.parametres, noms));
    bloc.parametres = rmfield(bloc.parametres, presents);
end

% --- les paramètres du masque --------------------------------------------------

function p = parametreVide()
    p = struct('Name', '', 'Alias', '', 'Prompt', '', 'Value', '', 'Type', 'edit', ...
               'TypeOptions', {{}}, 'Evaluate', 'on', 'Tunable', 'on', 'ReadOnly', 'off', ...
               'Hidden', 'off', 'NeverSave', 'off', 'Enabled', 'on', 'Visible', 'on', ...
               'ShowTooltip', 'on', 'Callback', '', 'TabName', '', 'ConstraintName', '');
end

function p = poserChamp(p, nom, v)
    champsDits = fieldnames(p);
    k = find(strcmpi(champsDits, nom), 1);
    if isempty(k)
        error('Simulink:Masking:UnknownProperty', ...
              'Unrecognized property ''%s'' for class ''Simulink.MaskParameter''.', nom);
    end
    nom = champsDits{k};
    marche = {'on', 'off'};
    switch nom
        case 'Type'
            v = matlibre_sl_parametre('choix', v, nom, ...
                {'edit', 'checkbox', 'popup', 'combobox', 'listbox', 'radiobutton', 'slider', ...
                 'dial', 'spinbox', 'unit', 'textarea', 'promote', 'min', 'max', 'unidt'});
        case 'TypeOptions'
            v = reshape(cellstr(v), 1, []);
        case {'Evaluate', 'ReadOnly', 'Hidden', 'NeverSave', 'Enabled', 'Visible', 'ShowTooltip'}
            v = matlibre_sl_parametre('choix', v, nom, marche);
        case 'Tunable'
            v = matlibre_sl_parametre('choix', v, nom, [marche, {'run-to-run'}]);
        case 'Name'
            v = char(v);
            if ~isvarname(v)
                error('Simulink:Masking:InvalidParameterName', ...
                      ['Mask parameter name ''%s'' is not valid: it must be a valid ' ...
                       'MATLAB variable name.'], v);
            end
        case 'Value'
            if isnumeric(v) || islogical(v)
                v = mat2str(double(v), 17);
            elseif iscell(v)
                v = ['{' strjoin(cellfun(@citer, v, 'UniformOutput', false), ',') '}'];
            end
            v = char(v);
        otherwise
            v = char(v);
    end
    p.(nom) = v;
end

function t = citer(t)
    t = [char(39) strrep(char(t), char(39), char([39 39])) char(39)];
end

% Le champ de la description, et la liste qui la porte.
function T = champs()
    T = {'Prompt', 'MaskPrompts'; 'Enabled', 'MaskEnables'; 'Visible', 'MaskVisibilities'; ...
         'Callback', 'MaskCallbacks'; 'Tunable', 'MaskTunableValues'; ...
         'ShowTooltip', 'MaskToolTipsDisplay'; 'Alias', 'MaskVarAliases'; ...
         'TabName', 'MaskTabNames'; 'ConstraintName', 'MaskConstraintNames'};
end

function P = decrire(bloc)
    [noms, details] = variables(bloc);
    modeleVide = parametreVide();
    P = repmat(modeleVide, 1, numel(noms));
    if isempty(noms)
        return
    end
    valeurs = valeursDe(bloc);
    T = champs();
    for c = 1:size(T, 1)
        T{c, 3} = {};
        if isfield(bloc.parametres, T{c, 2})
            T{c, 3} = cellstr(bloc.parametres.(T{c, 2}));
        end
    end
    styles = listeDe(bloc, 'MaskStyles');
    conduites = listeDe(bloc, 'MaskBehaviors');
    for k = 1:numel(noms)
        r = details(k).rang;
        P(k).Name = noms{k};
        P(k).Prompt = noms{k};
        if ~details(k).evalue
            P(k).Evaluate = 'off';
        end
        if r <= numel(valeurs)
            P(k).Value = valeurs{r};
        end
        for c = 1:size(T, 1)
            if r <= numel(T{c, 3})
                P(k).(T{c, 1}) = T{c, 3}{r};
            end
        end
        if r <= numel(styles)
            jetons = regexp(styles{r}, '^\s*(\w+)\s*(?:\((.*)\))?\s*$', 'tokens', 'once');
            if ~isempty(jetons)
                P(k).Type = lower(jetons{1});
                if numel(jetons) > 1 && ~isempty(jetons{2})
                    P(k).TypeOptions = strsplit(jetons{2}, '|');
                end
            end
        end
        if r <= numel(conduites)
            for mot = strsplit(conduites{r}, ',')
                if ~isempty(mot{1})
                    P(k).(mot{1}) = 'on';
                end
            end
        end
    end
end

function v = listeDe(bloc, nom)
    v = {};
    if isfield(bloc.parametres, nom)
        v = cellstr(bloc.parametres.(nom));
    end
end

% Range la description : les listes qui ne disent que des défauts ne
% s'écrivent pas.
function bloc = poserListe(bloc, P)
    n = numel(P);
    variablesMasque = '';
    styles = cell(1, n);
    conduites = cell(1, n);
    for k = 1:n
        signe = '@';
        if strcmp(P(k).Evaluate, 'off')
            signe = '&';
        end
        variablesMasque = [variablesMasque sprintf('%s=%s%d;', P(k).Name, signe, k)]; %#ok<AGROW>
        styles{k} = P(k).Type;
        if ~isempty(P(k).TypeOptions)
            styles{k} = [P(k).Type '(' strjoin(P(k).TypeOptions, '|') ')'];
        end
        mots = {'ReadOnly', 'Hidden', 'NeverSave'};
        conduites{k} = strjoin(mots(cellfun(@(m) strcmp(P(k).(m), 'on'), mots)), ',');
    end
    bloc.parametres.Mask = 'on';
    bloc.parametres.MaskVariables = variablesMasque;
    bloc.parametres.MaskValueString = valeursJointes({P.Value});
    bloc = poserOuRetirer(bloc, 'MaskStyles', styles, 'edit');
    bloc = poserOuRetirer(bloc, 'MaskBehaviors', conduites, '');
    T = champs();
    vide = parametreVide();
    for c = 1:size(T, 1)
        bloc = poserOuRetirer(bloc, T{c, 2}, {P.(T{c, 1})}, vide.(T{c, 1}));
    end
end

function bloc = poserOuRetirer(bloc, nom, valeurs, defaut)
    if all(strcmp(valeurs, defaut)) && ~strcmp(nom, 'MaskPrompts')
        if isfield(bloc.parametres, nom)
            bloc.parametres = rmfield(bloc.parametres, nom);
        end
    else
        bloc.parametres.(nom) = valeurs;
    end
end
