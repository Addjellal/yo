function closeApp(f)
%CLOSEAPP Supprime une fenêtre d'application et ses composants.
%   CLOSEAPP(F) supprime la fenêtre F, créée par UIFIGURE, sans passer par
%   son CloseRequestFcn. CLOSEAPP sans argument supprime la figure courante.
%
%   Propre à MatLibre : dans MATLAB, on écrit DELETE(F), ou CLOSE(F) pour
%   que CloseRequestFcn soit appelé.
%
%   Exemple :
%      f = uifigure('Name', 'essai');
%      uibutton(f, 'Text', 'ok');
%      closeApp(f);
%      isvalid(f)                      % false
%
%   Voir aussi UIFIGURE, CLOSE, DELETE.
    if nargin < 1
        f = get(groot, 'CurrentFigure');
    end
    delete(f);
end
