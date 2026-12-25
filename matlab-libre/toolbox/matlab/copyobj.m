function nouvelles = copyobj(poignees, parents, mode)
%COPYOBJ Copie des objets graphiques dans un autre parent.
%   H = COPYOBJ(OBJETS,PARENT) copie les tracés, les textes et les lumières
%   OBJETS dans l'axe PARENT, ou des axes, avec ce qu'ils contiennent, dans
%   la figure PARENT, et rend les copies. Une copie a la classe et les
%   propriétés de son modèle ; changer l'une ne change pas l'autre.
%
%   OBJETS et PARENT peuvent être deux vecteurs de même longueur : chaque
%   objet va dans le parent de même rang. Un seul objet va dans chacun des
%   parents, et plusieurs objets dans un seul parent.
%
%   Une légende et une barre de couleurs se copient avec leur axe, quand on
%   donne les deux : COPYOBJ([AX,LGD],F).
%
%   Les fonctions de rappel (CreateFcn, DeleteFcn, ButtonDownFcn) ne sont
%   pas copiées, sauf avec COPYOBJ(...,"legacy").
%
%   Exemples :
%      figure(1); h = plot(1:10, (1:10).^2, 'r', 'LineWidth', 2);
%      figure(2); ax = gca;
%      c = copyobj(h, ax);
%      isequal(c.YData, h.YData)      % 1
%      c = copyobj(ax, figure(1));    % l'axe et sa courbe
%      close all
%
%   Voir aussi FINDOBJ, GET, SET, GCA, SUBPLOT.
    narginchk(2, 3);
    rappels = false;
    if nargin == 3
        if ~((ischar(mode) || isstring(mode)) && strcmpi(mode, 'legacy'))
            error('MATLAB:copyobj:InvalidOption', 'The third argument must be "legacy".');
        end
        rappels = true;
    end
    if isempty(poignees)
        nouvelles = gobjects(0, 0);
        return
    end
    n = max(numel(poignees), numel(parents));
    if ~isscalar(poignees) && ~isscalar(parents) && numel(poignees) ~= numel(parents)
        error('MATLAB:copyobj:SizeMismatch', ...
              'Object and parent arrays must be the same length.');
    end
    for k = 2:numel(poignees)
        for j = 1:k - 1
            if isequal(poignees(j), poignees(k)) && ...
                    (isscalar(parents) || isequal(parents(j), parents(k)))
                error('MATLAB:copyobj:Repeated', ...
                      'Cannot copy the same object more than once to the same parent.');
            end
        end
    end
    objet = @(k) poignees(min(k, numel(poignees)));
    parent = @(k) parents(min(k, numel(parents)));
    % Tout se vérifie avant la première copie : un refus n'en laisse aucune.
    % AXE(k) est le rang de l'axe d'une légende ou d'une barre de couleurs.
    axe = zeros(n, 1);
    for k = 1:n
        if ~any(strcmp(get(objet(k), 'Type'), {'legend', 'colorbar'}))
            matlibre_copier(objet(k), parent(k), 'permis');
            continue
        end
        for j = 1:n
            if matlibre_copier(objet(k), objet(j), 'axe')
                axe(k) = j;
            end
        end
        if axe(k) == 0
            error('MATLAB:copyobj:NoAxes', ...
                  'When copying a legend or a colorbar, you must also copy the associated axes.');
        end
    end
    nouvelles = gobjects(n, 1);
    reste = axe' == 0;
    while any(reste)
        % Les tracés d'un même axe d'arrivée, d'un coup : les barres d'un
        % groupe le restent.
        k = find(reste, 1);
        lot = k;
        if ~isscalar(poignees) && strcmp(get(parent(k), 'Type'), 'axes')
            lot = find(reste);
            if ~isscalar(parents)
                lot = lot(arrayfun(@(j) isequal(parent(j), parent(k)), lot));
            end
        end
        copies = matlibre_copier(arrayfun(objet, lot, 'UniformOutput', false), parent(k), ...
                                 rappels);
        if numel(lot) == n
            nouvelles = copies;
        else
            for j = 1:numel(lot)
                nouvelles(lot(j)) = copies(j);
            end
        end
        reste(lot) = false;
    end
    for k = find(axe)'
        nouvelles(k) = matlibre_copier(objet(k), nouvelles(axe(k)), rappels);
    end
    if isscalar(nouvelles)
        nouvelles = nouvelles(1);
    end
    if nargout == 0
        clear nouvelles;
    end
end
