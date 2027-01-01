function uialert(f, message, titre, varargin)
%UIALERT Montre un message dans une fenêtre d'application.
%   UIALERT(F,MESSAGE,TITRE) montre MESSAGE et un bouton OK par-dessus la
%   fenêtre F, créée par UIFIGURE. MESSAGE est un texte, ou une cellule de
%   textes : une ligne par case. La fonction rend la main tout de suite.
%   UIALERT(...,Nom,Valeur,...) la règle :
%      'Icon'         'error' (par défaut), 'warning', 'info', 'question',
%                     'success' ou ''
%      'Modal'        true (par défaut) : la fenêtre attend derrière
%      'CloseFcn'     la fonction appelée quand on ferme la boîte
%      'Interpreter'  'none' (par défaut), 'tex', 'latex' ou 'html'
%
%   Sans bureau, le message s'écrit dans la console.
%
%   Exemple :
%      f = uifigure;
%      uialert(f, 'Fichier introuvable.', 'Ouverture', 'Icon', 'warning');
%      close(f)
%
%   Voir aussi UICONFIRM, UIPROGRESSDLG, UIFIGURE, ERRORDLG, WARNDLG, MSGBOX.
    narginchk(3, inf);
    o = matlibre_options_dialogue('uialert', varargin, ...
        struct('Icon', 'error', 'Modal', true, 'CloseFcn', '', ...
               'Interpreter', 'none'));
    matlibre_dialogue_app('alert', f, message, titre, {'OK'}, 1, 1, ...
                          o.Icon, o.Modal, o.Interpreter, o.CloseFcn, false);
end
