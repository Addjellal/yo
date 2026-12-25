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
    % Des tracés d'une même sorte, d'un coup : les barres d'un groupe le
    % restent.
    if isscalar(parents) && ~isscalar(poignees) && isprop(poignees(1), 'XData') && ...
            ~strcmp(class(poignees), 'matlab.graphics.Graphics')
        nouvelles = matlibre_copier(poignees, parents, rappels);
        if nargout == 0
            clear nouvelles;
        end
        return
    end
    objet = @(k) poignees(min(k, numel(poignees)));
    parent = @(k) parents(min(k, numel(parents)));
    nouvelles = gobjects(n, 1);
    % Les légendes et les barres de couleurs vont sur la copie de leur axe,
    % qu'il faut donc avoir faite.
    attache = false(n, 1);
    for k = 1:n
        attache(k) = any(strcmp(get(objet(k), 'Type'), {'legend', 'colorbar'}));
        if ~attache(k)
            nouvelles(k) = matlibre_copier(objet(k), parent(k), rappels);
        end
    end
    for k = find(attache)'
        axe = [];
        for j = find(~attache)'
            if matlibre_copier(objet(k), objet(j), 'axe')
                axe = nouvelles(j);
            end
        end
        if isempty(axe)
            error('MATLAB:copyobj:NoAxes', ...
                  'When copying a legend or a colorbar, you must also copy the associated axes.');
        end
        nouvelles(k) = matlibre_copier(objet(k), axe, rappels);
    end
    if isscalar(nouvelles)
        nouvelles = nouvelles(1);
    end
    if nargout == 0
        clear nouvelles;
    end
end
