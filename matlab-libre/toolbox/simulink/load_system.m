function modele = load_system(nom)
%LOAD_SYSTEM Relit un modèle enregistré, et l'ouvre dans la session.
%   MODELE = LOAD_SYSTEM(NOM) exécute le fichier NOM.m — celui qu'écrit
%   SAVE_SYSTEM, ou tout autre programme qui rend un modèle — et rend le
%   modèle obtenu. Le modèle est inscrit au registre de la session :
%   BDISLOADED répond vrai, et GCS le nomme.
%
%   Le chemin peut porter l'extension .m ou non. Un fichier .slx ou .mdl,
%   ceux qu'enregistre Simulink, se lit aussi : ses blocs, ses liens, ses
%   sous-systèmes et sa configuration deviennent un modèle de MatLibre
%   (voir MATLIBRE_SL_SLX). Les rappels PreLoadFcn et PostLoadFcn du
%   modèle s'exécutent au chargement, et LoadFcn de ses blocs entre eux.
%
%   Exemple :
%      m = new_system('petit');
%      m = add_block(m, 'constant', 'c', 'Value', 7);
%      chemin = save_system(m, [tempname() '.m']);
%      relu = load_system(chemin);
%      get_param(relu, 'c', 'Value')            % 7
%      bdclose('petit');
%      delete(chemin);
%
%   Voir aussi SAVE_SYSTEM, OPEN_SYSTEM, BDISLOADED, GCS, SIM.
    nom = char(nom);
    [dossier, base, extension] = fileparts(nom);
    if isempty(dossier) && isempty(extension)
        % Déjà dans la session : rien à relire, comme dans Simulink.
        if matlibre_sl_ouverts('connu', nom)
            modele = matlibre_sl_ouverts('lire', nom);
            return
        end
        % La bibliothèque de blocs de Simulink n'est pas un fichier ici :
        % ADD_BLOCK connaît ses chemins sans qu'on la charge.
        if any(strcmpi(nom, {'simulink', 'built-in'}))
            modele = [];
            return
        end
    end
    if strcmpi(extension, '.slx') || strcmpi(extension, '.mdl')
        modele = matlibre_sl_slx('lire', nom);
        modele = charge(modele, nom);
        return
    end
    chemin = fullfile(dossier, [base '.m']);
    if exist(chemin, 'file') ~= 2
        for autre = {'.slx', '.mdl'}
            if exist(fullfile(dossier, [base autre{1}]), 'file') == 2
                modele = matlibre_sl_slx('lire', fullfile(dossier, [base autre{1}]));
                modele = charge(modele, fullfile(dossier, [base autre{1}]));
                return
            end
        end
        error('Simulink:Commands:OpenSystemUnknownSystem', ...
              'Invalid Simulink object name: ''%s''.', nom);
    end
    % retenu avant de changer de dossier : le chemin est relatif à celui-ci
    fichier = matlibre_sl_nomme('chemin', chemin);
    ancien = pwd();
    if ~isempty(dossier)
        % Le fichier est appelé par son nom de base : il doit être
        % atteignable, et le dossier courant est le chemin le plus sûr.
        cd(dossier);
        nettoyage = onCleanup(@() cd(ancien));   %#ok<NASGU>
    end
    modele = feval(base);
    if ~isstruct(modele) || ~isfield(modele, 'blocs')
        error('Simulink:Commands:InvalidModel', ...
              'File ''%s'' does not return a model.', chemin);
    end
    modele = charge(modele, fichier);
end

% Le modèle est chargé : ses rappels PreLoadFcn puis PostLoadFcn, et le
% registre de la session.
function modele = charge(modele, fichier)
    matlibre_sl_rappel(modele, 'PreLoadFcn');
    matlibre_sl_ouverts('inscrire', modele.nom, modele, 0);
    matlibre_sl_nomme('fichier', modele.nom, fichier);
    nom = char(modele.nom);
    matlibre_sl_rappel('blocs', modele, 'LoadFcn');
    matlibre_sl_rappel(modele, 'PostLoadFcn');
    % ce que ces rappels changent n'est pas à enregistrer : Dirty reste 'off'
    if matlibre_sl_ouverts('connu', nom)
        modele = matlibre_sl_ouverts('lire', nom);
        matlibre_sl_ouverts('noter', nom, struct('Dirty', 'off'));
    end
end
