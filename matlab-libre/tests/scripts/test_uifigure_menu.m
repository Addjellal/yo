% test_uifigure_menu.m — « uimenu », « uicontextmenu » et « open », sans
% fenêtre à l'écran. Les valeurs attendues viennent des pages uimenu, Menu,
% uicontextmenu, ContextMenu et open de MathWorks.
disp('--- uimenu, uicontextmenu ---');
close all force
global traceApp                     %#ok<GVMIS>

%% --------------------------------------------- le menu d'une figure ordinaire
m = uimenu;                         % sans parent : la figure courante
f = m.Parent;
assert(isa(m, 'matlab.ui.container.Menu') && strcmp(m.Type, 'uimenu') && isequal(f, gcf));
assert(isempty(m.Text) && isempty(m.Accelerator) && isempty(m.Tooltip) && isempty(m.Children));
assert(strcmp(m.Separator, 'off') && strcmp(m.Checked, 'off') && strcmp(m.Enable, 'on'));
assert(strcmp(m.Visible, 'on') && isequal(m.ForegroundColor, [0 0 0]));
assert(isequal(m.MenuSelectedFcn, '') && isempty(m.ContextMenu));
refuse(@() m.BackgroundColor);
refuse(@() set(m, 'Type', 'autre'));
m.Text = '&Fichier';
a = uimenu(m, 'Text', 'Ouvrir', 'Accelerator', 'O');
b = uimenu(m, Text="Sauver", Separator="on", Checked=true);
c = uimenu('Parent', m, 'Text', '\default');
assert(strcmp(c.Text, 'default'), 'le mot reserve s''ecrit avec une barre');
assert(strcmp(a.Accelerator, 'O') && strcmp(b.Separator, 'on') && strcmp(b.Checked, 'on'));
refuse(@() set(a, 'Accelerator', 'OP'));
assert(isequal(m.Children, [c; b; a]), 'le dernier en tete');
m.Children = [a; b; c];
assert(isequal(m.Children, [a; b; c]) && a.Position == 3 && c.Position == 1);
refuse(@() set(m, 'Children', [a; b]));
c.Position = 3;
assert(isequal(m.Children, [c; a; b]));
c.Label = 'Fermer';                 % les noms d'avant R2017b
assert(strcmp(c.Text, 'Fermer') && strcmp(c.Label, 'Fermer'));
assert(~any(strcmp(fieldnames(get(c)), 'Label')), 'Label ne se liste plus');
c.Parent = f;
assert(isequal(m.Children, [a; b]) && isequal(c.Parent, f));
assert(any(arrayfun(@(h) isequal(h, c), findall(f, 'Type', 'uimenu'))));
assert(numel(findall(f, 'Type', 'uimenu')) == 4 && numel(findobj(m, 'Type', 'uimenu')) == 3);
assert(contains(evalc('disp(m.Children)'), 'Menu'));
refuse(@() uimenu(axes(f)));
refuse(@() uicontrol(m));
refuse(@() set(m, 'Parent', a));
delete(m);
assert(~isvalid(a) && ~isvalid(b) && isvalid(c));
close(f);

%% ------------------------------------------------------- choisir une ligne
f = uifigure;
m = uimenu(f, 'Text', 'Menu', 'MenuSelectedFcn', @noter);
a = uimenu(m, 'Text', 'Un', 'MenuSelectedFcn', {@noter, 'plus'});
traceApp = {};
geste(m);
geste(a);
assert(numel(traceApp) == 2 && isequal(traceApp{1}.Source, m) && isequal(traceApp{2}.Source, a));
assert(~isprop(traceApp{2}, 'ContextObject'));
a.Enable = 'off';
geste(a);
m.Enable = 'off';
a.Enable = 'on';
geste(a);
assert(numel(traceApp) == 2, 'un menu grise ne repond pas');
refuse(@() uimenu(uigridlayout(f)));
refuse(@() uibutton(m));
close(f);

%% -------------------------------------------------------- le menu contextuel
f = uifigure;
cm = uicontextmenu(f, 'ContextMenuOpeningFcn', @noter);
assert(isa(cm, 'matlab.ui.container.ContextMenu') && strcmp(cm.Type, 'uicontextmenu'));
assert(isequal(cm.Parent, f) && isempty(cm.Children));
assert(~any(ismember({'Visible', 'Position', 'Callback'}, fieldnames(get(cm)))));
m1 = uimenu(cm, 'Text', 'Un', 'MenuSelectedFcn', @noter);
m2 = uimenu(cm, 'Text', 'Deux');
assert(isequal(cm.Children, [m2; m1]) && isequal(m1.Parent, cm));
refuse(@() uicontextmenu(uipanel(f)));
refuse(@() uibutton(cm));
btn = uibutton(f);
assert(isempty(btn.ContextMenu) && isempty(f.ContextMenu));
refuse(@() set(btn, 'ContextMenu', m1));
refuse(@() set(btn, 'ContextMenu', 3));

% Sans menu, un clic droit ne fait que se dire.
traceApp = {};
droit(btn);
assert(isempty(traceApp) && strcmp(f.SelectionType, 'alt') && isequal(f.CurrentObject, btn));
btn.ContextMenu = cm;
assert(isequal(btn.ContextMenu, cm));
droit(btn, [110 115]);
e = traceApp{1};
assert(strcmp(e.EventName, 'ContextMenuOpening') && isequal(e.Source, cm));
assert(isequal(e.ContextObject, btn) && isequal(e.InteractionInformation.Location, [110 115]));
assert(isequal(size(e.InteractionInformation.ScreenLocation), [1 2]));
assert(strcmp(cm.Visible, 'on') && isequal(cm.Position, [110 115]));
geste(m1);
e = traceApp{2};
assert(strcmp(e.EventName, 'MenuSelected') && isequal(e.Source, m1));
assert(isequal(e.ContextObject, btn) && isequal(e.InteractionInformation.Location, [110 115]));
btn.Enable = 'off';
droit(btn);
assert(numel(traceApp) == 2, 'un composant grise ne repond pas');

% Un arbre, un de ses nœuds, une liste, un tableau, la fenêtre.
traceApp = {};
t = uitree(f, 'ContextMenu', cm);
n = uitreenode(t);
n2 = uitreenode(n);
droit(n2);
i = traceApp{1}.InteractionInformation;
assert(isequal(traceApp{1}.ContextObject, t) && isequal(i.Node, n2) && i.Level == 2);
droit(t);
i = traceApp{2}.InteractionInformation;
assert(isempty(i.Node) && isempty(i.Level));
autre = uicontextmenu(f, 'ContextMenuOpeningFcn', @noter);
uimenu(autre);
n.ContextMenu = autre;
droit(n);
assert(isequal(traceApp{3}.Source, autre) && isequal(traceApp{3}.ContextObject, n));
l = uilistbox(f, 'ContextMenu', cm);
droit(l, [5 5 3]);
assert(traceApp{4}.InteractionInformation.Item == 3);
u = uitable(f, 'Data', magic(3), 'ContextMenu', cm);
droit(u, [5 5 2 3]);
i = traceApp{5}.InteractionInformation;
assert(i.Row == 2 && i.Column == 3 && i.DisplayRow == 2 && i.DisplayColumn == 3);
assert(~i.RowHeader && ~i.ColumnHeader);
droit(u, [5 5 0 3 0 1]);
i = traceApp{6}.InteractionInformation;
assert(isempty(i.Row) && i.Column == 3 && i.ColumnHeader);
u.ColumnSortable = true;                           % Row et Column comptent dans Data
u.ColumnRearrangeable = 'on';
matlibre_declencher_controle(u, 'sort', 1);
matlibre_declencher_controle(u, 'rearrange', [1 2]);
u.ContextMenu = uicontextmenu(f, 'ContextMenuOpeningFcn', @noter);
droit(u, [5 5 1 2]);
i = traceApp{7}.InteractionInformation;
assert(i.DisplayRow == 1 && i.DisplayColumn == 2 && i.Row == 2 && i.Column == 1);
f.ContextMenu = cm;
droit(f);
assert(isequal(traceApp{8}.ContextObject, f));

% Le rappel peut renoncer à montrer le menu.
cm.ContextMenuOpeningFcn = @(src, evt) set(src, 'Visible', 'off');
droit(f);
assert(strcmp(cm.Visible, 'off'));

% Le menu supprimé, plus rien ne le désigne.
delete(cm);
assert(isempty(btn.ContextMenu) && isempty(t.ContextMenu) && isempty(f.ContextMenu));
assert(~isvalid(m1));
droit(f);

%% ---------------------------------------------------------------------- open
cm = uicontextmenu(f, 'ContextMenuOpeningFcn', @noter);
m = uimenu(cm, 'MenuSelectedFcn', @noter);
traceApp = {};
open(cm, 250, 240);
assert(isempty(traceApp) && isequal(cm.Position, [250 240]), 'open ne lance pas le rappel');
open(cm, [100 150]);
assert(isequal(cm.Position, [100 150]));
geste(m);
assert(~isprop(traceApp{1}, 'ContextObject'), 'personne n''a clique');
refuse(@() open(cm));
refuse(@() open(cm, [1 2 3]));
close(f);

%% ------------------------------------------------- dans une figure ordinaire
f = figure;
cm = uicontextmenu;                 % sans parent : la figure courante
assert(isequal(cm.Parent, f));
uimenu(cm, 'Text', 'Menu1');
traceApp = {};
cm.ContextMenuOpeningFcn = @noter;
p = plot(1:10, 'ContextMenu', cm);
assert(isequal(p.ContextMenu, cm));
droit(p);
assert(numel(traceApp) == 1 && ~isprop(traceApp{1}, 'ContextObject'));
assert(isequal(f.CurrentObject, p) && isequal(gco, p) && isequal(gco(f), p));
droit(gca);
assert(numel(traceApp) == 1 && isequal(gco, gca), 'l''axe n''a pas de menu');
p.HitTest = 'off';
ax = gca;
ax.ContextMenu = cm;
droit(p);
assert(numel(traceApp) == 2 && isequal(gco, ax), 'le clic va a l''axe');
b = uicontrol('Style', 'pushbutton', 'UIContextMenu', cm);
assert(isequal(b.ContextMenu, cm));
droit(b);
assert(numel(traceApp) == 3);
refuse(@() open(cm, 10, 10));       % une figure « uifigure » seulement
g = figure;
q = plot(1:3, 'ContextMenu', cm);
droit(q);
assert(numel(traceApp) == 3, 'le menu d''une autre figure ne s''ouvre pas');
delete(cm);
assert(isempty(p.ContextMenu) && isempty(ax.ContextMenu) && isempty(b.ContextMenu));
assert(isempty(q.ContextMenu));
close([f g]);
%% ---------------------------------------------------------- CurrentObject
f = figure('Visible', 'off');
b = uicontrol(f);
f.CurrentObject = b;
assert(isequal(gco(f), b));
f.CurrentObject = [];
assert(isempty(gco(f)));
g = figure('Visible', 'off');
refuse(@() set(g, 'CurrentObject', b));
s = plot(axes(f), 1:3);
f.CurrentObject = s;
assert(isequal(gco(f), s));
delete(s);
assert(isempty(gco(f)) && isempty(f.CurrentObject), 'un objet supprime n''est plus courant');
b.Callback = @(s, ~) supprimer(s);
geste(b);
global courant                      %#ok<GVMIS>
assert(isequal(courant, {true, true}), 'delete(src) dans son rappel');
assert(isempty(get(f).CurrentObject));
close([f g]);
%% --------------------------------------------------------- open d'un fichier
fichier = [tempname '.mat'];
valeur = 3;
save(fichier, 'valeur');
lu = open(string(fichier));
assert(lu.valeur == 3);
delete(fichier);
refuse(@() open('pas_de_ce_nom.txt'));
% Sans bureau, l'éditeur et l'éditeur de variables se refusent sous leur nom.
assert(strcmp(refus('test_uifigure_bidon_absent'), 'MATLAB:open:fileNotFound'));
locale = 3;
try
    open locale
    assert(false);
catch e
    assert(strcmp(e.identifier, 'MatLibre:sansBureau') && startsWith(e.message, 'openvar'), ...
           'open voit la variable de qui l''appelle');
end
assert(strcmp(refus('uifigure'), 'MatLibre:sansBureau'), 'une fonction du chemin');
assert(strcmp(refus('uifigure.m'), 'MatLibre:sansBureau'));
assert(strcmp(refus('sin'), 'MatLibre:sansBureau'));
dossier = tempname;
mkdir(dossier);
fclose(fopen(fullfile(dossier, 'LICENSE'), 'w'));
assert(strcmp(refus(fullfile(dossier, 'LICENSE')), 'MatLibre:open:UnsupportedFile'), ...
       'un fichier sans extension');
rmdir(dossier, 's');
fprintf('Menus : tout est conforme.\n');

function noter(~, evenement, varargin)
    global traceApp                 %#ok<GVMIS>
    traceApp{end+1} = evenement;
end

function supprimer(s)
    global courant                  %#ok<GVMIS>
    f = s.Parent;
    delete(s);
    courant = {isempty(gco(f)), isempty(f.CurrentObject)};
end

function identifiant = refus(nom)
    identifiant = '';
    try
        open(nom);
    catch e
        identifiant = e.identifier;
    end
end

function geste(varargin)
    matlibre_declencher_controle(varargin{:});
end

function droit(h, varargin)
    matlibre_declencher_controle(h, 'context', varargin{:});
end

function refuse(f)
    refusee = false;
    try
        f();
    catch
        refusee = true;
    end
    assert(refusee, func2str(f));
end
