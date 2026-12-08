function s = guihandles(h)
%GUIHANDLES Structure des objets d'une interface, par leur Tag.
%   S = GUIHANDLES(H) rend une structure dont chaque champ porte le Tag
%   d'un objet de la figure de H, et vaut cet objet. Les objets sans Tag,
%   ou dont le Tag n'est pas un nom de variable valide, sont omis ; deux
%   objets de même Tag donnent un vecteur.
%   S = GUIHANDLES travaille sur la figure courante.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      uicontrol(f, 'Style', 'edit', 'Tag', 'saisie');
%      s = guihandles(f);
%      get(s.saisie, 'Style')          % 'edit'
%      close(f)
%
%   Voir aussi GUIDATA, FINDOBJ, UICONTROL.
    if nargin < 1
        h = gcf;
    end
    if ~strcmp(class(h), 'matlab.ui.Figure')
        h = ancestor(h, 'figure');
    end
    objets = findall(h);
    s = struct();
    for k = 1:numel(objets)
        o = objets(k);
        try
            etiquette = get(o, 'Tag');
        catch
            continue;
        end
        if isempty(etiquette) || ~isvarname(etiquette)
            continue;
        end
        o = matlibre_homogeneiser(o);
        if isfield(s, etiquette)
            s.(etiquette) = [s.(etiquette); o];
        else
            s.(etiquette) = o;
        end
    end
end
