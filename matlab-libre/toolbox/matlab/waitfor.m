function waitfor(h, propriete, valeur)
%WAITFOR Attend la suppression d'un objet ou le changement d'une propriété.
%   WAITFOR(H) bloque l'exécution jusqu'à ce que l'objet H soit supprimé
%   (une figure fermée, par exemple) ; si H n'existe pas, il rend la main
%   aussitôt.
%   WAITFOR(H,PROP) attend que la propriété PROP change, ou que H soit
%   supprimé.
%   WAITFOR(H,PROP,VALEUR) attend qu'elle prenne VALEUR ; si elle la vaut
%   déjà, il rend la main aussitôt.
%
%   Dans le bureau, les rappels s'exécutent pendant l'attente, et Ctrl-C
%   l'interrompt. Sans bureau, personne ne peut cliquer : WAITFOR avertit
%   (MatLibre:waitfor:NoDisplay) et rend la main (hors-fonctions.md).
%
%   Exemple :
%      f = figure('Visible', 'off');
%      b = uicontrol(f, 'Style', 'togglebutton');
%      waitfor(b, 'Value', 0);         % la vaut déjà : rend la main
%      close(f)
%      waitfor(f);                     % supprimée : rend la main
%
%   Voir aussi UIWAIT, UIRESUME, DRAWNOW.
    if nargin < 1
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    elseif nargin == 1
        matlibre_attendre_objet(h);
    elseif nargin == 2
        matlibre_attendre_objet(h, propriete);
    else
        matlibre_attendre_objet(h, propriete, valeur);
    end
end
