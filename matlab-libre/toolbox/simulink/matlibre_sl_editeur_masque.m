function varargout = matlibre_sl_editeur_masque(action, modele, varargin)
%MATLIBRE_SL_EDITEUR_MASQUE Ce que l'éditeur de masque lit et range.
%   F = MATLIBRE_SL_EDITEUR_MASQUE('lire',MODELE,BLOC) rend le masque d'un
%   bloc du modèle, tout en texte :
%     masque       vrai si le bloc est masqué
%     reglages     n sur 3 : le réglage Mask..., sa valeur, son défaut
%     parametres   une cellule par paramètre, de paires : 'Name', son nom,
%                  'Type', son type, 'TypeOptions', un choix par ligne...
%
%   MODELE = MATLIBRE_SL_EDITEUR_MASQUE('poser',MODELE,BLOC,REGLAGES,
%   PARAMETRES) pose ce masque sur le bloc, à la place du sien : les
%   paramètres dans cet ordre, et les réglages, en paires. Ce qu'on ne dit
%   pas prend son défaut. MODELE = ...('demasquer',MODELE,BLOC) retire tout.
%
%   [T,REFUS,JOUE] = MATLIBRE_SL_EDITEUR_MASQUE('verifier',MODELE,SYSTEME,
%   BLOC,REGLAGES,PARAMETRES) essaie sans rien ranger, sur un bloc du SYSTEME,
%   chemin dans le MODELE. T dit ce qui ne va pas, et il est vide quand tout
%   va ; REFUS est vrai si ce masque ne peut pas se poser, et faux si seule
%   une valeur ou le code d'initialisation ne s'évalue pas. Un code qui
%   changerait le modèle n'est pas exécuté : JOUE est alors faux, et seules
%   les valeurs sont évaluées.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('masques'), 'gain', 'g', 'Gain', '2*K');
%      m = matlibre_sl_editeur_masque('poser', m, 'g', {'MaskType', 'Double'}, ...
%                                     {{'Name', 'K', 'Value', '3'}});
%      get_param(m, 'g', 'K')                    % '3'
%      F = matlibre_sl_editeur_masque('lire', m, 'g');
%      F.masque                                  % true
%
%   Voir aussi SIMULINK.MASK, SIMULINK.MASKPARAMETER, MATLIBRE_SL_MASQUE.
    if strcmp(action, 'verifier')
        [varargout{1:3}] = verifier(modele, varargin{:});
        return
    end
    k = matlibre_sl_indice(modele, varargin{1});
    bloc = modele.blocs{k};
    switch action
        case 'lire'
            varargout{1} = lire(bloc);
        case 'poser'
            modele.blocs{k} = poser(bloc, varargin{2:end});
            varargout{1} = modele;
        case 'demasquer'
            modele.blocs{k} = matlibre_sl_masque('demasquer', bloc);
            varargout{1} = modele;
        otherwise
            error('Simulink:Masque:Action', 'Action inconnue : %s.', char(action));
    end
end

% Les réglages que l'éditeur montre ; les listes par paramètre en sont
% absentes, PARAMETRES les porte.
function noms = reglagesMontres()
    noms = {'MaskType', 'MaskDescription', 'MaskHelp', 'MaskInitialization', 'MaskDisplay', ...
            'MaskSelfModifiable', 'MaskIconFrame', 'MaskIconOpaque', 'MaskIconRotate', ...
            'MaskPortRotate', 'MaskIconUnits', 'MaskRunInitForIconRedraw'};
end

function v = defaut(nom)
    v = matlibre_sl_masque('reglage', struct('nom', '', 'parametres', struct()), nom);
end

function f = lire(bloc)
    f = struct('masque', matlibre_sl_masque('masque', bloc));
    noms = reglagesMontres();
    f.reglages = cell(numel(noms), 3);
    for k = 1:numel(noms)
        f.reglages(k, :) = {noms{k}, char(matlibre_sl_masque('reglage', bloc, noms{k})), ...
                            defaut(noms{k})};
    end
    P = matlibre_sl_masque('decrire', bloc);
    f.parametres = cell(1, numel(P));
    for k = 1:numel(P)
        valeurs = struct2cell(P(k));
        choix = cellfun(@iscell, valeurs);
        valeurs(choix) = cellfun(@(c) strjoin(c, newline), valeurs(choix), ...
                                 'UniformOutput', false);
        f.parametres{k} = reshape([fieldnames(P), valeurs].', 1, []);
    end
end

function bloc = poser(bloc, reglages, parametres)
    P = repmat(matlibre_sl_masque('parametreVide'), 1, numel(parametres));
    for k = 1:numel(parametres)
        P(k) = parametre(bloc, parametres{k}, k);
        matlibre_sl_masque('verifierNom', bloc, P(k).Name);
        if strcmp(P(k).Type, 'promote')
            cellfun(@(c) matlibre_sl_masque('verifierPromu', bloc, c), P(k).TypeOptions);
        end
        if any(strcmp({P(1:k - 1).Name}, P(k).Name))
            error('Simulink:Masking:DuplicateParameterName', ...
                  'The mask already has a parameter named ''%s''.', P(k).Name);
        end
    end
    avant = matlibre_sl_masque('decrire', bloc);
    bloc = matlibre_sl_masque('poserListe', bloc, P);
    noms = reglagesMontres();
    for k = 1:numel(noms)
        j = find(strcmp(reglages(1:2:end), noms{k}), 1);
        if ~isempty(j)
            bloc = matlibre_sl_masque('regler', bloc, noms{k}, reglages{2 * j});
        elseif isfield(bloc.parametres, noms{k})
            bloc.parametres = rmfield(bloc.parametres, noms{k});
        end
    end
    % Une valeur neuve passe par la voie de SET_PARAM : elle refuse un choix
    % que le menu n'a pas, et règle les blocs d'un paramètre promu.
    for k = 1:numel(P)
        j = find(strcmp({avant.Name}, P(k).Name), 1);
        if isempty(j) || ~isequal(avant(j).Value, P(k).Value) || ...
           ~isequal(avant(j).TypeOptions, P(k).TypeOptions) || ...
           ~strcmp(avant(j).Type, P(k).Type)
            bloc = matlibre_sl_masque('poser', bloc, P(k).Name, P(k).Value);
        end
    end
end

function p = parametre(bloc, paires, rang)
    noms = paires(1:2:end);
    j = find(strcmp(noms, 'TypeOptions'), 1);
    if ~isempty(j)
        choix = strtrim(strsplit(paires{2 * j}, newline));
        paires{2 * j} = choix(~cellfun(@isempty, choix));
    end
    j = find(strcmp(noms, 'Name'), 1);
    if isempty(j) || isempty(paires{2 * j})
        error('Simulink:Masking:InvalidParameterName', ...
              'Mask parameter number %d has no name.', rang);
    end
    j = find(strcmp(noms, 'Value'), 1);
    if any(strcmp(paires(2:2:end), 'promote')) && (isempty(j) || isempty(paires{2 * j}))
        % un paramètre qu'on promeut prend la valeur qu'il a dans son bloc
        if ~isempty(j)
            paires(2 * j - 1:2 * j) = [];
        end
        p = matlibre_sl_masque('commencer', matlibre_sl_masque('poserListe', bloc, ...
                               repmat(matlibre_sl_masque('parametreVide'), 1, 0)), paires{:});
        return
    end
    p = matlibre_sl_masque('parametreVide');
    for k = 1:2:numel(paires)
        p = matlibre_sl_masque('champ', p, paires{k}, paires{k + 1});
    end
end

function [t, refus, joue] = verifier(modele, systeme, nom, reglages, parametres)
    t = '';
    refus = true;
    joue = true;
    try
        [W, S] = matlibre_sl_masque('contexte', modele, systeme);
        bloc = poser(S.blocs{matlibre_sl_indice(S, nom)}, reglages, parametres);
        refus = false;
        if matlibre_sl_masque('modifie', ...
                              char(matlibre_sl_masque('reglage', bloc, 'MaskInitialization')))
            joue = false;
            bloc.parametres = rmfield(bloc.parametres, 'MaskInitialization');
        end
        bloc = rmfield(bloc, intersect(fieldnames(bloc), {'espaceInit'}));
        etapes = {char(modele.nom), systeme, nom};
        matlibre_sl_masque('espace', bloc, W, strjoin(etapes(~cellfun(@isempty, etapes)), '/'));
    catch erreur
        t = erreur.message;
    end
end
