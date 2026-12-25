function scroll(comp, varargin)
%SCROLL Fait défiler un conteneur, une liste, un arbre, un texte, un tableau.
%   SCROLL(C,LIEU) va au bord LIEU d'un conteneur C : 'top', 'bottom',
%   'left' ou 'right'. SCROLL(C,'right','bottom') va dans un coin.
%   SCROLL(C,COMP) montre le composant COMP.
%   SCROLL(C,X,Y), ou SCROLL(C,[X Y]), met le point (X,Y), en pixels depuis
%   le coin inférieur gauche de C, dans le coin inférieur gauche de ce qu'on
%   voit. Dans une grille plus haute que son conteneur, Y est négatif.
%   C est une UIFIGURE, une UIGRIDLAYOUT, un UIPANEL, un UIBUTTONGROUP ou un
%   UITAB. Il ne défile que si Scrollable y vaut 'on' et si ce qu'il porte
%   dépasse, en haut ou à droite.
%
%   SCROLL(T,'top') et SCROLL(T,'bottom') déplacent un UITEXTAREA, un UITREE,
%   un UILISTBOX ou un UITABLE.
%   SCROLL(ARBRE,NOEUD) montre un nœud ; SCROLL(LISTE,ELEMENT), un élément
%   d'Items ou d'ItemsData.
%   SCROLL(TABLE,'left'), SCROLL(TABLE,'right'), SCROLL(TABLE,'row',I),
%   SCROLL(TABLE,'column',J), SCROLL(TABLE,'cell',[I J]) déplacent un tableau.
%
%   Exemple :
%      f = uifigure('Position', [100 100 300 300], 'Scrollable', 'on');
%      b = uibutton(f, 'Position', [400 150 100 22]);
%      scroll(f, 'right')
%      isInScrollView(f, b)            % 1
%      close(f)
%
%   Voir aussi ISINSCROLLVIEW, UIFIGURE, UIGRIDLAYOUT, UIPANEL, UITABLE.
    narginchk(2, 3);
    if ~isscalar(comp)
        error('MatLibre:scroll:InvalidContainer', 'Specify a single UI component.');
    elseif isa(comp, 'matlab.ui.control.Table')
        defilerTable(comp, varargin);
    elseif isa(comp, 'matlab.ui.container.Tree') || ...
            isa(comp, 'matlab.ui.container.CheckBoxTree')
        narginchk(2, 2);
        defilerArbre(comp, varargin{1});
    elseif isa(comp, 'matlab.ui.control.ListBox')
        narginchk(2, 2);
        defilerListe(comp, varargin{1});
    elseif isa(comp, 'matlab.ui.control.TextArea')
        narginchk(2, 2);
        matlibre_defiler(comp, bord(varargin{1}, {'top', 'bottom'}));
    else
        defilerConteneur(comp, varargin);
    end
end

function defilerConteneur(c, args)
    vue = matlibre_vue_defilement(c);
    premier = args{1};
    if estTexte(premier)
        x = NaN;
        y = NaN;
        for k = 1:numel(args)
            if k == 1 && numel(args) == 2
                lieu = bord(args{k}, {'left', 'right', 'top', 'bottom'});
            elseif numel(args) == 2 && ~isnan(x)
                lieu = bord(args{k}, {'top', 'bottom'});
            elseif numel(args) == 2
                lieu = bord(args{k}, {'left', 'right'});
            else
                lieu = bord(args{k}, {'top', 'bottom', 'left', 'right'});
            end
            switch lieu
                case 'top', y = Inf;
                case 'bottom', y = -Inf;
                case 'left', x = -Inf;
                case 'right', x = Inf;
            end
        end
        matlibre_defiler(c, x, y);
    elseif isnumeric(premier)
        lieu = [args{:}];
        if ~isnumeric(lieu) || numel(lieu) ~= 2 || (numel(args) == 2 && ~isscalar(premier)) || ...
                any(lieu ~= fix(lieu)) || lieu(1) < 0
            error('MatLibre:scroll:InvalidCoordinates', ...
                  ['Specify the coordinates as a nonnegative integer x and an integer y, ' ...
                   'or as a two-element vector [x y].']);
        end
        matlibre_defiler(c, double(lieu(1)), double(lieu(2)));
    else
        if numel(args) > 1 || ~isscalar(premier)
            error('MatLibre:scroll:InvalidLocation', 'Specify a single UI component.');
        end
        [vue, place] = matlibre_vue_defilement(c, premier);
        matlibre_defiler(c, approcher(vue(1), vue(3), place(1), place(3), false), ...
                         approcher(vue(2), vue(4), place(2), place(4), true));
    end
end

% Le plus petit déplacement qui montre [debut, debut+taille]. Ce qui est plus
% grand que la vue se montre par son début, le haut pour la verticale.
function v = approcher(v, longueur, debut, taille, parLeHaut)
    if taille > longueur
        v = debut;
        if parLeHaut
            v = debut + taille - longueur;
        end
    elseif debut < v
        v = debut;
    elseif debut + taille > v + longueur
        v = debut + taille - longueur;
    end
end

function defilerArbre(arbre, lieu)
    if estTexte(lieu)
        matlibre_defiler(arbre, bord(lieu, {'top', 'bottom'}));
        return
    end
    numero = 0;
    if isa(lieu, 'matlab.ui.container.TreeNode') && isscalar(lieu)
        numero = matlibre_numero_noeud(arbre, lieu);
    end
    if numero == 0
        error('MatLibre:scroll:InvalidNode', ...
              'Specify ''top'', ''bottom'', or a single node of the tree.');
    end
    matlibre_defiler(arbre, numero);
end

function defilerListe(liste, lieu)
    if estTexte(lieu) && any(strcmpi(char(lieu), {'top', 'bottom'}))
        matlibre_defiler(liste, lower(char(lieu)));
        return
    end
    rang = [];
    if estTexte(lieu)
        rang = find(strcmp(char(lieu), liste.Items), 1);
    end
    valeurs = liste.ItemsData;
    for k = 1:min(numel(valeurs), numel(liste.Items))
        if ~isempty(rang)
            break
        end
        if iscell(valeurs)
            trouve = isequal(valeurs{k}, lieu);
        else
            trouve = isequal(valeurs(k), lieu);
        end
        if trouve
            rang = k;
        end
    end
    if isempty(rang)
        error('MatLibre:scroll:InvalidItem', ...
              'Specify ''top'', ''bottom'', or an element of Items or ItemsData.');
    end
    matlibre_defiler(liste, rang);
end

function defilerTable(t, args)
    if numel(args) == 1
        matlibre_defiler(t, bord(args{1}, {'top', 'bottom', 'left', 'right'}));
        return
    end
    cible = bord(args{1}, {'row', 'column', 'cell'});
    indice = args{2};
    combien = 1 + strcmp(cible, 'cell');
    if ~isnumeric(indice) || numel(indice) ~= combien || ...
            any(indice(:) < 1 | indice(:) ~= fix(indice(:)))
        error('MatLibre:scroll:InvalidIndex', ...
              ['Specify the index as a positive integer, or as a two-element vector of ' ...
               'positive integers for a cell.']);
    end
    [m, n] = size(t.DisplayData);
    lieu = [0 0];
    switch cible
        case 'row', lieu(1) = indice;
        case 'column', lieu(2) = indice;
        case 'cell', lieu = double(indice(:)');
    end
    if any(lieu > [m n])
        error('MatLibre:scroll:InvalidIndex', 'The index exceeds the size of the table data.');
    end
    matlibre_defiler(t, lieu);
end

function mot = bord(mot, permis)
    if estTexte(mot)
        mot = lower(char(mot));
    end
    if ~ischar(mot) || ~any(strcmp(mot, permis))
        error('MatLibre:scroll:InvalidLocation', ...
              'The scroll location must be one of these values: ''%s''.', ...
              strjoin(permis, ''', '''));
    end
end

function oui = estTexte(v)
    oui = (ischar(v) && isrow(v)) || (isstring(v) && isscalar(v));
end
