function uiwait(f, delai)
%UIWAIT Attend uiresume ou la fermeture d'une figure.
%   UIWAIT bloque l'exécution jusqu'à ce que UIRESUME soit appelé ou que
%   la figure courante soit supprimée. UIWAIT(F) attend la figure F ;
%   UIWAIT(F,DELAI) rend aussi la main au bout de DELAI secondes.
%
%   Dans le bureau, les rappels des contrôles s'exécutent pendant
%   l'attente : c'est ainsi qu'un bouton dont le rappel appelle
%   UIRESUME(GCBF) rend la main au programme. Ctrl-C l'interrompt.
%
%   Sans bureau (console, script en lot), il n'y a pas de fenêtre où
%   cliquer : une attente sans délai rendrait la main jamais. UIWAIT
%   avertit (MatLibre:uiwait:NoDisplay) et rend la main tout de suite ;
%   avec un délai, il attend ce délai. La documentation de MATLAB ne dit
%   rien de ce cas (hors-fonctions.md).
%
%   Dans une fenêtre UIFIGURE, UIWAIT rend la main aussitôt.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      uicontrol(f, 'String', 'Continuer', 'Callback', 'uiresume(gcbf)');
%      uiwait(f, 0.1);                 % rend la main au bout de 0,1 s
%      close(f)
%
%   Voir aussi UIRESUME, WAITFOR, UICONTROL, GCBF.
    if nargin >= 1 && isa(f, 'UIComposant')
        return;
    end
    if nargin < 1
        matlibre_ui_attendre();
    elseif nargin < 2
        matlibre_ui_attendre(f);
    else
        matlibre_ui_attendre(f, delai);
    end
end
