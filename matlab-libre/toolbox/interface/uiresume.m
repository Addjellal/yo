function uiresume(f)
%UIRESUME Reprend l'exécution suspendue par uiwait.
%   UIRESUME(F) rend la main au UIWAIT qui attend la figure F ;
%   UIRESUME, à celui qui attend la figure courante. On l'appelle
%   d'ordinaire depuis un rappel : UIRESUME(GCBF). Sans attente en cours,
%   il ne fait rien.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      uiresume(f)                     % aucune attente : sans effet
%      close(f)
%
%   Voir aussi UIWAIT, WAITFOR, GCBF.
    if nargin >= 1 && isa(f, 'UIComposant')
        return;
    end
    if nargin < 1
        matlibre_ui_reprendre();
    else
        matlibre_ui_reprendre(f);
    end
end
