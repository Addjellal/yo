function h = findall(varargin)
%FINDALL Cherche tous les objets graphiques, cachés compris.
%   H = FINDALL(...) prend les mêmes arguments que FINDOBJ, et rend aussi
%   les objets dont HandleVisibility vaut 'off' ou 'callback'.
%
%   Exemple :
%      f = figure('Visible', 'off', 'HandleVisibility', 'off');
%      b = uicontrol(f, 'Tag', 'cache');
%      isempty(findobj('Tag', 'cache'))        % true
%      numel(findall(f, 'Tag', 'cache'))       % 1
%      delete(f)
%
%   Voir aussi FINDOBJ, ALLCHILD.
    h = matlibre_chercher_objets(true, varargin{:});
end
