function h = gco(f)
%GCO Poignée de l'objet courant.
%   H = GCO rend la poignée de l'objet sur lequel on a cliqué en dernier
%   dans la figure courante ; H = GCO(F) interroge la figure F. C'est la
%   propriété CurrentObject de la figure. Sans clic, H est vide.
%
%   Comptent un clic sur un contrôle ou un composant, et un clic droit sur
%   n'importe quel objet de la figure.
%
%   Exemple :
%      figure; plot(1:3);
%      isempty(gco)                    % 1 : rien n'a ete designe
%
%   Voir aussi GCA, GCF, GCBO, FINDOBJ, UICONTEXTMENU.
    if nargin < 1
        f = get(groot, 'CurrentFigure');
        if isempty(f)
            h = [];
            return
        end
    end
    h = get(f, 'CurrentObject');
end
