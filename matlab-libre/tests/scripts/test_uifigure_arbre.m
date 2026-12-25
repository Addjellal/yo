% test_uifigure_arbre.m — « uitree » et « uitreenode », sans fenêtre à
% l'écran. Les valeurs attendues viennent des pages de MathWorks (Tree,
% CheckBoxTree, TreeNode, uitree, uitreenode, expand, collapse, move).
disp('--- uitree ---');
close all force
global traceApp                     %#ok<GVMIS>

%% ------------------------------------------------------ l'arbre par défaut
t = uitree;                         % sans parent : une fenetre neuve
f = t.Parent;
assert(isa(t, 'matlab.ui.container.Tree') && isa(f, 'matlab.ui.Figure'));
assert(strcmp(t.Type, 'uitree') && isequal(t.Position, [20 20 100 300]));
assert(isequal(t.InnerPosition, t.Position) && isequal(t.OuterPosition, t.Position));
assert(isempty(t.SelectedNodes) && isempty(t.Children));
assert(strcmp(t.Multiselect, 'off') && strcmp(t.Editable, 'off'));
assert(strcmp(t.Enable, 'on') && strcmp(t.Visible, 'on'));
assert(isequal(t.SelectionChangedFcn, '') && isequal(t.NodeExpandedFcn, ''));
assert(isequal(t.BackgroundColor, [1 1 1]));
refuse(@() t.CheckedNodes);
close(f);
n = uitreenode;                     % sans parent : la fenetre et l'arbre
assert(isa(n, 'matlab.ui.container.TreeNode') && strcmp(n.Type, 'uitreenode'));
assert(strcmp(n.Text, 'Tree Node') && isempty(n.NodeData) && isempty(n.Icon));
assert(isa(n.Parent, 'matlab.ui.container.Tree'));
assert(isa(n.Parent.Parent, 'matlab.ui.Figure'));
refuse(@() n.Position);
close(n.Parent.Parent);

%% ------------------------------------------------- les nœuds et leur ordre
f = uifigure;
t = uitree(f, 'Position', [20 20 150 150]);
coureurs = uitreenode(t, Text="Runners", NodeData=[]);
cyclistes = uitreenode(t, 'Text', 'Cyclists');
joe = uitreenode(coureurs, 'Text', 'Joe', 'NodeData', [40 1.67 58]);
linda = uitreenode(coureurs, 'Text', 'Linda', 'NodeData', [49 1.83 90]);
rajeev = uitreenode(cyclistes, 'Text', 'Rajeev', 'NodeData', [25 1.47 53]);
assert(ischar(coureurs.Text), 'un scalaire string se range en vecteur de caracteres');
assert(isequal(t.Children, [coureurs; cyclistes]), 'dans l''ordre de l''ecran');
assert(isequal(size(coureurs.Children), [2 1]) && coureurs.Children(2) == linda);
assert(isequal(joe.Parent, coureurs) && isequal(coureurs.Parent, t));
assert(isequal(linda.NodeData, [49 1.83 90]));
tous = [coureurs.Children; cyclistes.Children];
assert(isequal({tous.Text}, {'Joe', 'Linda', 'Rajeev'}));
assert(isequal(size(vertcat(tous.NodeData)), [3 3]));
assert(isequal(f.Children, t), 'un noeud n''est pas un enfant de la figure');

anne = uitreenode(cyclistes, rajeev, 'before', 'Text', 'Anne');
paul = uitreenode(cyclistes, anne, 'Text', 'Paul');
assert(isequal({cyclistes.Children.Text}, {'Anne', 'Paul', 'Rajeev'}));
refuse(@() uitreenode(cyclistes, joe));
refuse(@() uitreenode(cyclistes, anne, 'dessus'));
refuse(@() uitreenode(f));
refuse(@() uitreenode(uipanel(f)));
refuse(@() uibutton(t));
refuse(@() uitree(uibuttongroup(f)));
refuse(@() uitree(f, 'liste'));
refuse(@() uitree(figure('Visible', 'off')));
close all

% « collapse », « expand », « move » (leurs pages).
move(cyclistes, coureurs, 'before');
assert(isequal({t.Children.Text}, {'Cyclists', 'Runners'}));
move(cyclistes, coureurs);
assert(isequal({t.Children.Text}, {'Runners', 'Cyclists'}));
move(paul, joe);                    % un frere d'un autre parent donne le sien
assert(isequal(paul.Parent, coureurs));
assert(isequal({coureurs.Children.Text}, {'Joe', 'Paul', 'Linda'}));
paul.Parent = cyclistes;
assert(isequal({cyclistes.Children.Text}, {'Anne', 'Rajeev', 'Paul'}), 'en dernier');
refuse(@() move(t, joe));
refuse(@() move(joe, linda, 'ici'));
refuse(@() move(coureurs, joe));    % dans lui-meme
refuse(@() expand(f));
refuse(@() expand(t, 'tout'));

% findall : niveau après niveau.
trouves = findall(t, 'Type', 'uitreenode');
assert(isequal({trouves.Text}, {'Runners', 'Cyclists', 'Joe', 'Linda', 'Anne', ...
                                'Rajeev', 'Paul'}));
assert(isequal(findall(t, 'Text', 'Anne'), anne));

%% ------------------------------------------------------------ la sélection
t.SelectionChangedFcn = @noter;
traceApp = {};
t.SelectedNodes = joe;
assert(isequal(t.SelectedNodes, joe) && isempty(traceApp), 'le programme ne lance rien');
refuse(@() set(t, 'SelectedNodes', [joe linda]));
refuse(@() set(t, 'SelectedNodes', t));
refuse(@() set(t, 'SelectedNodes', 3));
geste(t, linda);
assert(isequal(t.SelectedNodes, linda) && numel(traceApp) == 1);
e = traceApp{1};
assert(isa(e, 'matlab.ui.eventdata.SelectedNodesChangedData'));
assert(strcmp(e.EventName, 'SelectionChanged') && isequal(e.Source, t));
assert(isequal(e.SelectedNodes, linda) && isequal(e.PreviousSelectedNodes, joe));
assert(isequal(e.SelectedNodes.NodeData, [49 1.83 90]));
geste(t, linda);
assert(numel(traceApp) == 1, 'le meme noeud ne lance rien');
t.Multiselect = 'on';
t.SelectedNodes = [joe linda];
assert(isequal(t.SelectedNodes, [joe; linda]), 'une colonne');
geste(t, [joe anne]);
assert(isequal(traceApp{2}.SelectedNodes, [joe; anne]));
delete(anne);
assert(isequal(t.SelectedNodes, joe), 'un noeud supprime n''est plus choisi');
t.Multiselect = 'off';
assert(isequal(t.SelectedNodes, joe));
t.SelectedNodes = [];
assert(isempty(t.SelectedNodes));
t.Enable = 'off';
geste(t, linda);
assert(isempty(t.SelectedNodes), 'un arbre grise ne repond pas');
t.Enable = 'on';

%% ------------------------------------------- déplier, replier, écrire, cliquer
t.NodeExpandedFcn = @noter;
t.NodeCollapsedFcn = @noter;
traceApp = {};
expand(t);
assert(isempty(traceApp), 'expand ne lance pas NodeExpandedFcn');
geste(coureurs, 'expand');
assert(isempty(traceApp), 'il l''est deja');
geste(coureurs, 'collapse');
geste(coureurs, 'expand');
assert(numel(traceApp) == 2);
assert(strcmp(traceApp{1}.EventName, 'NodeCollapsed') && isequal(traceApp{1}.Node, coureurs));
assert(isa(traceApp{2}, 'matlab.ui.eventdata.NodeExpandedData'));
assert(isequal(traceApp{2}.Source, t) && strcmp(traceApp{2}.EventName, 'NodeExpanded'));
geste(joe, 'expand');
assert(numel(traceApp) == 2, 'rien a deplier sous une feuille');
collapse(t);
geste(cyclistes, 'expand');
assert(numel(traceApp) == 3, 'collapse l''avait replie');
collapse(t, 'all');
expand(coureurs);
geste(coureurs, 'collapse');
assert(numel(traceApp) == 4);

t.NodeTextChangedFcn = @noter;
geste(joe, 'text', 'Jo');
assert(strcmp(joe.Text, 'Joe'), 'Editable vaut ''off''');
t.Editable = 'on';
geste(joe, 'text', 'Jo');
assert(strcmp(joe.Text, 'Jo') && numel(traceApp) == 5);
assert(strcmp(traceApp{5}.Text, 'Jo') && strcmp(traceApp{5}.PreviousText, 'Joe'));
assert(isequal(traceApp{5}.Node, joe) && strcmp(traceApp{5}.EventName, 'NodeTextChanged'));

t.ClickedFcn = @noter;
t.DoubleClickedFcn = @noter;
traceApp = {};
geste(joe, 'click');
ou = traceApp{1}.InteractionInformation;
assert(isequal(ou.Node, joe) && ou.Level == 2);
assert(numel(ou.Location) == 2 && numel(ou.ScreenLocation) == 2);
assert(isa(traceApp{1}, 'matlab.ui.eventdata.ClickedData'));
geste(t, [], 'doubleclick');
ou = traceApp{2}.InteractionInformation;
assert(isempty(ou.Node) && isempty(ou.Level), 'a cote de tout noeud');
assert(strcmp(traceApp{2}.EventName, 'DoubleClicked'));

% Supprimer un nœud emporte les siens ; DeleteFcn passe pour chacun.
traceApp = {};
linda.DeleteFcn = @(s, ~) disparu(s);
delete(coureurs);
assert(~isvalid(coureurs) && ~isvalid(joe) && isequal(traceApp, {'Linda'}));
assert(isequal(t.Children, cyclistes));

%% ------------------------------------------------------- l'arbre à cases
c = uitree(f, 'checkbox');
assert(isa(c, 'matlab.ui.container.CheckBoxTree') && strcmp(c.Type, 'uicheckboxtree'));
assert(isequal(c.Position, [20 20 150 300]) && isempty(c.CheckedNodes));
refuse(@() c.Multiselect);
a = uitreenode(c, 'Text', 'A');
a1 = uitreenode(a, 'Text', 'A1');
a2 = uitreenode(a, 'Text', 'A2');
b = uitreenode(c, 'Text', 'B');
b1 = uitreenode(b, 'Text', 'B1');
b11 = uitreenode(b1, 'Text', 'B11');
b12 = uitreenode(b1, 'Text', 'B12');
c.CheckedNodes = a;                 % « all the children [...] are added »
assert(isequal(c.CheckedNodes, [a; a1; a2]));
c.CheckedNodes = [b12 b11];         % « the parent node is automatically added »
assert(isequal(c.CheckedNodes, [b; b1; b11; b12]), 'niveau apres niveau');
c.CheckedNodes = [];
assert(isempty(c.CheckedNodes));
c.CheckedNodesChangedFcn = @noter;
c.SelectionChangedFcn = @noter;
traceApp = {};
geste(b11, 'check');
e = traceApp{1};
assert(isa(e, 'matlab.ui.eventdata.CheckedNodesChangedData'));
assert(strcmp(e.EventName, 'CheckedNodesChanged') && isequal(e.Source, c));
assert(isequal(e.CheckedNodes, b11) && isempty(e.PreviousCheckedNodes));
assert(isequal(e.IndeterminateCheckedNodes, [b; b1]));
assert(isequal(e.LeafCheckedNodes, b11) && isempty(e.ParentCheckedNodes));
geste(b12, 'check');
e = traceApp{2};
assert(isequal(e.CheckedNodes, [b; b1; b11; b12]) && isequal(e.PreviousCheckedNodes, b11));
assert(isequal(e.ParentCheckedNodes, [b; b1]) && isequal(e.LeafCheckedNodes, [b11; b12]));
assert(isempty(e.IndeterminateCheckedNodes));
assert(isequal(e.PreviousIndeterminateCheckedNodes, [b; b1]));
assert(isequal(e.PreviousLeafCheckedNodes, b11) && isempty(e.PreviousParentCheckedNodes));
geste(b, 'uncheck');
assert(isempty(c.CheckedNodes) && numel(traceApp) == 3, 'tout ce qu''il porte');
geste(b, 'uncheck');
assert(numel(traceApp) == 3);
geste(c, a);
assert(isequal(c.SelectedNodes, a) && isempty(c.CheckedNodes), 'choisir ne coche pas');
refuse(@() set(c, 'SelectedNodes', [a b]));
refuse(@() set(c, 'CheckedNodes', cyclistes));   % d'un autre arbre

% Ajouter, retirer, déplacer : les parents suivent leurs enfants.
c.CheckedNodes = [a b11];
a3 = uitreenode(a, 'Text', 'A3');
assert(ismember(a3, c.CheckedNodes), 'l''enfant d''un noeud coche l''est');
delete(b12);
assert(isequal({c.CheckedNodes.Text}, {'A', 'B', 'A1', 'A2', 'A3', 'B1', 'B11'}));
b13 = uitreenode(b, 'Text', 'B2');
geste(b13, 'uncheck');
assert(~ismember(b, c.CheckedNodes));
delete(b1);
assert(~ismember(b, c.CheckedNodes), 'il ne reste que B2, decoche');
delete(b13);
assert(~ismember(b, c.CheckedNodes), 'sans enfant, il garde sa case vide');
a1.Parent = b;
assert(isequal(b.Children, a1) && ismember(b, c.CheckedNodes));

%% ---------------------------------------------------- dans une grille, vue
g = uigridlayout(uifigure, [1 2]);
t = uitree(g);
assert(t.Layout.Row == 1 && t.Layout.Column == 1 && t.Position(3) > 200);
n = uitreenode(t, 'Text', 'Fruits');
n(2) = uitreenode(n(1), 'Text', 'Banane');
texte = evalc('n(1)');
assert(contains(texte, 'TreeNode (Fruits)') && contains(texte, 'NodeData'));
texte = evalc('n');
assert(contains(texte, 'TreeNode array'));
s = get(t);
assert(isfield(s, 'SelectedNodes') && isequal(s.Children, n(1)));
close all force
assert(~isvalid(n(1)) && ~isvalid(t));

% Un nœud coché passe dans un autre arbre : ses nouveaux parents le comptent.
f = uifigure;
t = uitree(f, 'checkbox');
u = uitree(f, 'checkbox');
a = uitreenode(t, 'Text', 'a');
b = uitreenode(t, 'Text', 'b');
p = uitreenode(u, 'Text', 'p');
c = uitreenode(p, 'Text', 'c');
t.CheckedNodes = [a; b];
v = uitreenode(u, 'Text', 'v');
b.Parent = v;
assert(isequal(u.CheckedNodes, [v; b]) || isequal(u.CheckedNodes, [b; v]), ...
       'tous les enfants de v sont coches');
b.Parent = t;
delete(v);
a.Parent = p;
assert(isequal(u.CheckedNodes, a) && isequal(t.CheckedNodes, b), 'p ne l''est qu''en partie');
delete(c);
assert(numel(u.CheckedNodes) == 2, 'p l''est : son seul enfant est coche');
q = uitreenode(u, 'Text', 'q');
r = uitreenode(q, 'Text', 'r');
move(b, r);
delete(r);
assert(numel(u.CheckedNodes) == 4);
s = uitreenode(uitreenode(u, 'Text', 's'), 'Text', 'enfant').Parent;
a.Parent = s;
s.Children(1).Parent = p;
assert(any(arrayfun(@(n) isequal(n, s), u.CheckedNodes)), 'il ne reste que le coche');

% Un nœud d'une fenêtre fermée n'en désigne pas un autre de même numéro.
g = uifigure;
v = uitree(g);
m = uitreenode(v);
n = uitreenode(m);
close(g);
h = uifigure;
w = uitree(h);
x = uitreenode(w);
y = uitreenode(x);
refuse(@() expand([x m]));
refuse(@() expand(m));
close all force

disp('uitree : toutes les verifications passent');

function geste(h, varargin)
%GESTE Ce que l'utilisateur ferait dans la fenêtre.
    matlibre_declencher_controle(h, varargin{:});
end

function noter(~, e)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = e;
end

function disparu(s)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = s.Text;
end

function refuse(f)
%REFUSE Vérifie que F lève une erreur.
    leve = false;
    try
        f();
    catch
        leve = true;
    end
    assert(leve, 'erreur attendue : %s', func2str(f));
end
