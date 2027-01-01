function varargout = matlibre_sl_rappel(modele, nom, varargin)
%MATLIBRE_SL_RAPPEL Exécute les rappels d'un modèle et de ses blocs.
%   MATLIBRE_SL_RAPPEL(MODELE,NOM) évalue dans l'espace de travail de base
%   le code que le modèle porte dans son réglage NOM, s'il en porte un.
%   Ce sont les rappels de Simulink : PreLoadFcn et PostLoadFcn quand le
%   modèle se charge, InitFcn avant qu'il se compile — les variables
%   qu'il définit servent à ses blocs —, StartFcn quand la simulation
%   commence, StopFcn quand elle s'achève, PreSaveFcn et PostSaveFcn
%   autour d'un enregistrement, CloseFcn à la fermeture.
%
%   Les blocs portent aussi les leurs (page « Block Callbacks » de
%   Simulink) ; pendant l'un d'eux, GCB rend le bloc, GCBH sa poignée et
%   GCS le système qui le contient :
%   MODELE = MATLIBRE_SL_RAPPEL('tous',MODELE,NOM) exécute le rappel NOM
%   du modèle et de ses blocs, sous-systèmes compris, et rend le modèle
%   tel que ces codes l'ont laissé s'il est ouvert dans la session ;
%   MATLIBRE_SL_RAPPEL('blocs',MODELE,NOM) celui des blocs seuls ;
%   MATLIBRE_SL_RAPPEL('bloc',CHEMIN,BLOC,NOM) celui d'un bloc seul, et
%   MATLIBRE_SL_RAPPEL('branche',CHEMIN,BLOC,NOM) celui d'un bloc et de ce
%   qu'il contient. MATLIBRE_SL_RAPPEL('fermer',MODELE) et
%   MATLIBRE_SL_RAPPEL('detruire',MODELE) exécutent ceux qui précèdent et
%   qui suivent la fermeture du modèle.
%
%   Un bloc en commentaire et une variante inactive n'exécutent pas les
%   rappels du chargement, de la simulation et de l'enregistrement.
%
%   Une erreur dans le rappel est rendue en le nommant, avec le modèle ou
%   le bloc.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = set_param(new_system('rappels'), 'InitFcn', 'gainDuRappel = 3;');
%      matlibre_sl_rappel(m, 'InitFcn');
%      evalin('base', 'gainDuRappel')            % 3
%
%   Voir aussi SIM, LOAD_SYSTEM, SAVE_SYSTEM, SET_PARAM, GCB.
    if isstruct(modele)
        rappelDuModele(modele, nom);
        return
    end
    switch char(modele)
        case 'tous'
            varargout{1} = tous(nom, varargin{1});
        case 'blocs'
            rappelsDesBlocs(nom, char(nom.nom), varargin{1}, '');
        case 'bloc'
            rappelDuBloc(nom, varargin{:});
        case 'branche'
            branche(nom, varargin{1}, varargin{2});
        case 'fermer'
            % ModelCloseFcn et DeleteFcn des blocs, puis CloseFcn du modèle
            matlibre_sl_rappel('blocs', nom, 'ModelCloseFcn');
            matlibre_sl_rappel('blocs', nom, 'DeleteFcn');
            rappelDuModele(nom, 'CloseFcn');
        case 'detruire'
            matlibre_sl_rappel('blocs', nom, 'DestroyFcn');
        otherwise
            error('Simulink:Commands:InvalidAction', 'Action inconnue : %s.', char(modele));
    end
end

% Le rappel du modèle, puis celui de ses blocs ; pour StopFcn et
% PostSaveFcn, qui closent, l'inverse. Un modèle ouvert se relit ensuite :
% SET_PARAM(GCB,...) dans un InitFcn règle celui de la session.
function modele = tous(modele, nom)
    racine = char(modele.nom);
    dansLaSession = matlibre_sl_ouverts('connu', racine) && porte(modele, nom) && ...
                    isequal(matlibre_sl_ouverts('lire', racine), modele);
    closent = any(strcmp(nom, {'StopFcn', 'PostSaveFcn'}));
    if ~closent
        rappelDuModele(modele, nom);
        modele = relire(modele, racine, dansLaSession);
    end
    matlibre_sl_rappel('blocs', modele, nom);
    if closent
        rappelDuModele(modele, nom);
    end
    modele = relire(modele, racine, dansLaSession);
end

function modele = relire(modele, racine, dansLaSession)
    if dansLaSession && matlibre_sl_ouverts('connu', racine)
        modele = matlibre_sl_ouverts('lire', racine);
    end
end

% Ce rappel est-il posé quelque part, dans le modèle ou l'un de ses blocs ?
function oui = porte(systeme, nom)
    oui = ~isempty(codeDe(systeme, nom));
    k = 1;
    while ~oui && k <= numel(systeme.blocs)
        bloc = systeme.blocs{k};
        interieur = interieurDe(bloc);
        oui = ~isempty(codeDe(bloc, nom)) || (~isempty(interieur) && porte(interieur, nom));
        k = k + 1;
    end
end

function rappelDuModele(modele, nom)
    code = codeDe(modele, nom);
    if isempty(code)
        return
    end
    % pendant le rappel d'un modèle, le système courant est ce modèle
    avant = matlibre_sl_masque('courant', '', char(modele.nom));
    try
        evalin('base', code);
    catch err
        matlibre_sl_masque('courant', avant);
        error('Simulink:Engine:CallbackEvalErr', ...
              'Error evaluating %s callback of model ''%s'': %s', nom, char(modele.nom), ...
              err.message);
    end
    matlibre_sl_masque('courant', avant);
end

% Le code d'un rappel, '' s'il n'est pas posé. SET_PARAM range les noms tels
% que Simulink les écrit ; un fichier d'un autre outil, parfois autrement.
function code = codeDe(porteur, nom)
    code = '';
    if ~isfield(porteur, 'parametres') || ~isstruct(porteur.parametres)
        return
    end
    p = porteur.parametres;
    if isfield(p, nom)
        code = p.(nom);
    else
        noms = fieldnames(p);
        k = find(strcmpi(noms, nom), 1);
        if ~isempty(k)
            code = p.(noms{k});
        end
    end
    if isstring(code)
        code = char(code);
    end
    if ~ischar(code) || isempty(strtrim(code))
        code = '';
    end
end

function S = interieurDe(bloc)
    S = [];
    for champ = {'Model', 'Modele'}
        if isfield(bloc.parametres, champ{1}) && isstruct(bloc.parametres.(champ{1})) && ...
           isfield(bloc.parametres.(champ{1}), 'blocs')
            S = bloc.parametres.(champ{1});
        end
    end
end

% CHEMIN nomme le système dans la session ; PORTEUR est le bloc qui le
% contient, '' pour le modèle.
function rappelsDesBlocs(systeme, chemin, nom, porteur)
    actifs = true(1, numel(systeme.blocs));
    if any(strcmp(nom, {'LoadFcn', 'InitFcn', 'StartFcn', 'StopFcn', 'PauseFcn', 'ContinueFcn', ...
                        'PreSaveFcn', 'PostSaveFcn', 'ModelCloseFcn'}))
        actifs = calcules(systeme, chemin, porteur);
    end
    for k = find(actifs)
        bloc = systeme.blocs{k};
        branche([chemin '/' char(bloc.nom)], bloc, nom);
    end
end

% Un bloc et ce qu'il contient : lui d'abord, sauf pour NameChangeFcn, que
% Simulink appelle sur les descendants avant le sous-système.
function branche(chemin, bloc, nom)
    dedans = interieurDe(bloc);
    apres = strcmp(nom, 'NameChangeFcn');
    if ~apres
        rappelDuBloc(chemin, bloc, nom);
    end
    if ~isempty(dedans)
        rappelsDesBlocs(dedans, chemin, nom, bloc);
    end
    if apres
        rappelDuBloc(chemin, bloc, nom);
    end
end

% Les blocs qui comptent dans l'itération en cours : ni ceux qu'on a mis en
% commentaire, ni les variantes inactives.
function oui = calcules(systeme, chemin, porteur)
    oui = true(1, numel(systeme.blocs));
    for k = 1:numel(systeme.blocs)
        p = systeme.blocs{k}.parametres;
        oui(k) = ~(isfield(p, 'Commented') && any(strcmpi(char(p.Commented), {'on', 'through'})));
    end
    if ~isstruct(porteur) || ~isfield(porteur.parametres, 'Variant') || ...
       ~strcmpi(char(porteur.parametres.Variant), 'on')
        return
    end
    try
        [active, choix] = matlibre_sl_varianteActive(systeme, porteur.parametres, chemin);
    catch
        return   % le dépliage dira ce qui ne va pas
    end
    inactifs = choix;
    if active > 0
        inactifs(active) = [];
    end
    oui(inactifs) = false;
end

function rappelDuBloc(chemin, bloc, nom)
    code = codeDe(bloc, nom);
    if isempty(code)
        return
    end
    avant = matlibre_sl_masque('courant', chemin, '');
    try
        evalin('base', code);
    catch err
        matlibre_sl_masque('courant', avant);
        error('Simulink:Engine:CallbackEvalErr', ...
              'Error evaluating %s callback of block ''%s'': %s', nom, chemin, err.message);
    end
    matlibre_sl_masque('courant', avant);
end
