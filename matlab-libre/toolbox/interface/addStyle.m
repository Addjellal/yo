function addStyle(comp, s, cible, indice)
%ADDSTYLE Pose un style sur un composant, ou sur une de ses parties.
%   ADDSTYLE(COMP,S) pose sur tout le composant COMP, un UITABLE, un UITREE,
%   un UILISTBOX ou un UIDROPDOWN d'une fenêtre UIFIGURE, le style S que
%   UISTYLE a créé.
%   ADDSTYLE(COMP,S,CIBLE,INDICE) le pose sur une partie :
%      un tableau : 'row' ou 'column' et des numéros, 'cell' et une matrice
%         [ligne colonne ; ...] ; pour une table, 'column' et des noms ;
%      un arbre : 'node' ou 'subtree' et des nœuds, 'level' et des niveaux ;
%      une liste : 'item' et des numéros.
%
%   Le dernier style posé l'emporte là où plusieurs disent la même chose.
%   COMP.StyleConfigurations les énumère dans l'ordre. Changer S ensuite ne
%   change pas le composant.
%
%   Exemple :
%      f = uifigure;
%      t = uitable(f, 'Data', magic(4));
%      addStyle(t, uistyle('BackgroundColor', 'cyan'), 'row', [1 3])
%      t.StyleConfigurations
%      close(f)
%
%   Voir aussi UISTYLE, REMOVESTYLE, UITABLE, UITREE.
    narginchk(2, 4);
    genre = matlibre_styles(comp);
    if ~isa(s, 'matlab.ui.style.Style') || ~isscalar(s)
        error('MatLibre:style:InvalidStyle', ...
              'The second argument must be a Style object created with uistyle.');
    end
    if nargin < 3
        cible = genre;
    end
    if ~(ischar(cible) || (isstring(cible) && isscalar(cible)))
        error('MatLibre:style:InvalidTarget', 'The style target must be text.');
    end
    cible = lower(char(cible));
    switch genre
        case 'table', permis = {'table', 'row', 'column', 'cell'};
        case 'tree', permis = {'tree', 'node', 'level', 'subtree'};
        otherwise, permis = {genre, 'item'};
    end
    if ~any(strcmp(cible, permis))
        error('MatLibre:style:InvalidTarget', ...
              'The style target must be one of these values: ''%s''.', ...
              strjoin(permis, ''', '''));
    end
    if strcmp(cible, genre)
        if nargin > 3 && ~isempty(char(indice))
            error('MatLibre:style:InvalidIndex', ...
                  'The style target index must be empty when the target is ''%s''.', cible);
        end
        indice = '';
    elseif nargin < 4
        error('MatLibre:style:InvalidIndex', 'Specify the index of the ''%s'' target.', cible);
    else
        indice = verifier(comp, cible, indice);
    end
    [~, poses] = matlibre_styles(comp);
    poses(end + 1, 1:3) = {cible, indice, s};
    matlibre_styles(comp, poses);
end

function indice = verifier(comp, cible, indice)
    if any(strcmp(cible, {'node', 'subtree'}))
        if ~isa(indice, 'matlab.ui.container.TreeNode')
            error('MatLibre:style:InvalidIndex', ...
                  'Specify a TreeNode object, or a vector of them.');
        end
        return
    end
    texte = ischar(indice) || isstring(indice) || iscellstr(indice);
    if strcmp(cible, 'column') && texte
        if isstring(indice) && isscalar(indice)
            indice = char(indice);
        elseif isstring(indice)
            indice = cellstr(indice);
        end
        donnees = comp.Data;
        if ~istable(donnees)
            error('MatLibre:style:InvalidIndex', ...
                  'Column names can be used only when the table data is a table array.');
        end
        if ~all(ismember(indice, donnees.Properties.VariableNames))
            error('MatLibre:style:InvalidIndex', ...
                  'The column names must be variable names of the table array.');
        end
        return
    end
    bon = isnumeric(indice) && isreal(indice) && ~issparse(indice) && ...
          all(indice(:) >= 1 & indice(:) == fix(indice(:)));
    if strcmp(cible, 'cell')
        if ~bon || ~(isempty(indice) || (ndims(indice) == 2 && size(indice, 2) == 2))
            error('MatLibre:style:InvalidIndex', ...
                  'Specify the cells as an n-by-2 array of positive integers.');
        end
    elseif ~bon || ~(isempty(indice) || isvector(indice))
        error('MatLibre:style:InvalidIndex', ...
              'Specify a positive integer, or a vector of positive integers.');
    end
end
