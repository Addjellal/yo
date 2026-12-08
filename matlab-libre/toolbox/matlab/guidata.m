function donnees = guidata(h, donnees)
%GUIDATA Range ou relit les données d'une interface.
%   GUIDATA(H,DONNEES) range DONNEES dans la figure de H (H lui-même si
%   c'est une figure, sinon la figure qui le contient). Une figure ne
%   garde qu'une valeur : un nouvel appel remplace la précédente ; une
%   structure en porte plusieurs.
%   DONNEES = GUIDATA(H) les relit ; vide si rien n'est rangé.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      b = uicontrol(f, 'String', 'OK');
%      guidata(b, struct('compte', 3));
%      s = guidata(f);
%      s.compte                        % 3
%      close(f)
%
%   Voir aussi GUIHANDLES, UICONTROL, GCBO.
    if nargin < 1
        error('MATLAB:narginchk:notEnoughInputs', 'Not enough input arguments.');
    end
    if nargin == 2
        matlibre_guidata(h, donnees);
        clear donnees
    else
        donnees = matlibre_guidata(h);
    end
end
