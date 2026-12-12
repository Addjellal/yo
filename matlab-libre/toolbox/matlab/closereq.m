function closereq(~, ~)
%CLOSEREQ Rappel de fermeture par défaut d'une figure.
%   CLOSEREQ supprime la figure courante : c'est la valeur par défaut de
%   CloseRequestFcn, que CLOSE et la croix de la fenêtre appellent. Dans
%   un CloseRequestFcn écrit à la main, DELETE(F) supprime la figure sans
%   rappeler CloseRequestFcn.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      closereq
%      ishghandle(f)                   % false
%
%   Voir aussi CLOSE, DELETE, FIGURE.
    f = get(groot, 'CurrentFigure');
    if ~isempty(f)
        delete(f);
    end
end
