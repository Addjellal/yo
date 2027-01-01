function choix = uiconfirm(f, message, titre, varargin)
%UICONFIRM Pose une question dans une fenêtre d'application.
%   CHOIX = UICONFIRM(F,MESSAGE,TITRE) montre MESSAGE et les boutons OK et
%   Cancel par-dessus la fenêtre F, créée par UIFIGURE, attend la réponse
%   et rend le texte du bouton pressé.
%   UICONFIRM(...) sans sortie n'attend pas : la réponse va à CloseFcn.
%   UICONFIRM(...,Nom,Valeur,...) la règle :
%      'Options'        les textes des boutons, quatre au plus
%      'DefaultOption'  le bouton de la touche Entrée (texte ou rang)
%      'CancelOption'   le bouton de la touche Échap (texte ou rang)
%      'Icon'           'question' (par défaut), 'error', 'warning',
%                       'info', 'success' ou ''
%      'CloseFcn'       la fonction appelée à la réponse ; son événement
%                       porte SelectedOption et SelectedOptionIndex
%      'Interpreter'    'none' (par défaut), 'tex', 'latex' ou 'html'
%
%   Sans bureau, personne ne peut répondre : demander CHOIX est une erreur
%   (MatLibre:dialog:NoDisplay).
%
%   Exemple :
%      f = uifigure;
%      uiconfirm(f, 'Fermer le document ?', 'Fermeture', ...
%                'Options', {'Fermer', 'Garder'}, ...
%                'CloseFcn', @(source, e) disp(e.SelectedOption));
%      close(f)
%
%   Voir aussi UIALERT, UIPROGRESSDLG, UIFIGURE, QUESTDLG.
    narginchk(3, inf);
    o = matlibre_options_dialogue('uiconfirm', varargin, ...
        struct('Options', {{'OK', 'Cancel'}}, 'DefaultOption', [], ...
               'CancelOption', [], 'Icon', 'question', 'CloseFcn', '', ...
               'Interpreter', 'none'));
    options = cellstr(o.Options);
    if isempty(options) || numel(options) > 4
        error('MatLibre:dialog:Options', ...
              'Options must contain from one to four elements.');
    end
    % La page donne le premier bouton pour défaut, et le dernier de
    % {'OK','Cancel'} pour annulation : avec un seul bouton, c'est lui.
    defaut = rang(o.DefaultOption, options, 1, 'DefaultOption');
    annuler = rang(o.CancelOption, options, min(2, numel(options)), 'CancelOption');
    reponse = matlibre_dialogue_app('confirm', f, message, titre, options, ...
        defaut, annuler, o.Icon, true, o.Interpreter, o.CloseFcn, nargout > 0);
    if nargout > 0
        choix = reponse;
    end
end

function k = rang(option, options, defaut, nom)
%RANG Le rang d'un bouton, donné par son texte ou par son rang.
    if isempty(option)
        k = defaut;
        return
    end
    if isnumeric(option)
        k = double(option);
    else
        k = find(strcmp(char(option), options), 1);
    end
    if ~isscalar(k) || k ~= floor(k) || k < 1 || k > numel(options)
        error('MatLibre:dialog:Options', ...
              '%s must be an element of Options, or its index.', nom);
    end
end
