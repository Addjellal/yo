% test_uifigure.m — « uifigure » et ses composants, sans fenêtre à l'écran.
% Les valeurs attendues viennent des pages de MathWorks (Figure, Button,
% StateButton, Label, EditField, NumericEditField, CheckBox, DropDown,
% ListBox, Slider, Spinner, TextArea, Switch, RadioButton, GridLayout,
% TabGroup, Tab, Panel, UIAxes, Gauge, Lamp, uialert, uiconfirm).
disp('--- uifigure ---');
close all force

%% ------------------------------------------------------------ la fenêtre
f = uifigure;
assert(isa(f, 'matlab.ui.Figure') && isvalid(f));
assert(isequal(f.Position(3:4), [560 420]));
assert(max(abs(f.Color - 0.9608)) < 1e-4);
assert(isempty(f.Name));
assert(strcmp(f.MenuBar, 'none') && strcmp(f.ToolBar, 'none'));
assert(strcmp(f.HandleVisibility, 'off'));
assert(strcmp(f.AutoResizeChildren, 'on') && strcmp(f.Scrollable, 'off'));
assert(isempty(f.Number));
assert(isempty(get(groot, 'CurrentFigure')), 'gcf ne la voit pas');
assert(isempty(findobj('Type', 'figure')));
assert(isequal(findall(groot, 'Type', 'figure'), f));
close all
assert(isvalid(f), 'close all laisse les poignees cachees');
g = figure('Visible', 'off');
assert(g.Number == 1, 'une application ne prend pas de numero');
figure(f);
assert(isequal(gcf, g), 'la montrer ne la rend pas courante');
close(g);
close(f);
assert(~isvalid(f));
f = uifigure('Name', 'Essai', 'Position', [100 100 300 200], 'Color', 'white');
assert(strcmp(f.Name, 'Essai') && isequal(f.Position, [100 100 300 200]));
assert(isequal(f.Color, [1 1 1]));
refuse(@() uifigure('Nimporte', 1));
refuse(@() uifigure('Name'));
close all force
assert(~isvalid(f));

%% ------------------------------------------------------------- le bouton
b = uibutton;                       % sans parent : une fenetre neuve
f = b.Parent;
assert(isa(b, 'matlab.ui.control.Button') && isa(f, 'matlab.ui.Figure'));
assert(isequal(f.Position(3:4), [560 420]));
assert(strcmp(b.Type, 'uibutton') && strcmp(b.Text, 'Button'));
assert(isequal(b.Position, [100 100 100 22]));
assert(strcmp(b.HorizontalAlignment, 'center') && strcmp(b.Enable, 'on'));
assert(b.FontSize == 12 && isequal(b.FontColor, [0 0 0]));
assert(isempty(b.Layout));
global traceApp                     %#ok<GVMIS>
traceApp = {};
b.ButtonPushedFcn = @(s, e) noter(s, e);
geste(b);
assert(numel(traceApp) == 1 && isequal(traceApp{1}.Source, b));
assert(strcmp(traceApp{1}.EventName, 'ButtonPushed'));
assert(isa(traceApp{1}, 'matlab.ui.eventdata.ButtonPushedData'));
b.Enable = 'off';
geste(b);
assert(numel(traceApp) == 1, 'un bouton grise ne repond pas');
b.Enable = true;
assert(strcmp(b.Enable, 'on') && b.Enable);
b.Text = {'deux', 'lignes'};
assert(isequal(b.Text, {'deux'; 'lignes'}));
b.BackgroundColor = '#FF8000';
assert(max(abs(b.BackgroundColor - [1 128/255 0])) < 1e-12);
c = b;
c.Text = 'Partage';
assert(strcmp(b.Text, 'Partage') && c == b, 'une poignee');
refuse(@() set(b, 'Nimporte', 1));
refuse(@() set(b, 'HorizontalAlignment', 'milieu'));
refuse(@() uibutton(f, 'style inconnu'));
refuse(@() uibutton(figure('Visible', 'off')));
close all
s = uibutton(f, 'state');
assert(isa(s, 'matlab.ui.control.StateButton') && strcmp(s.Type, 'uistatebutton'));
assert(strcmp(s.Text, 'State Button') && islogical(s.Value) && ~s.Value);
traceApp = {};
s.ValueChangedFcn = @noter;
geste(s);
assert(s.Value && numel(traceApp) == 1);
assert(traceApp{1}.Value && ~traceApp{1}.PreviousValue);
assert(strcmp(traceApp{1}.EventName, 'ValueChanged'));
s.Value = 0;
assert(numel(traceApp) == 1, 'le programme ne lance pas le rappel');
refuse(@() set(s, 'Value', 2));

%% ------------------------------------------------- etiquette, case, texte
t = uilabel(f);
assert(isa(t, 'matlab.ui.control.Label') && strcmp(t.Text, 'Label'));
assert(isequal(t.Position, [100 100 31 22]) && strcmp(t.BackgroundColor, 'none'));
assert(strcmp(t.HorizontalAlignment, 'left') && strcmp(t.VerticalAlignment, 'center'));
c = uicheckbox(f, 'Text', 'Grille', 'Value', 1);
assert(isa(c, 'matlab.ui.control.CheckBox') && c.Value && islogical(c.Value));
assert(isempty(c.ValueChangedFcn) && isequal(c.Position, [100 100 84 22]));
c.ValueChangedFcn = @noter;
traceApp = {};
geste(c);
assert(~c.Value && traceApp{1}.PreviousValue && ~traceApp{1}.Value);

e = uieditfield(f);
assert(isa(e, 'matlab.ui.control.EditField') && strcmp(e.Type, 'uieditfield'));
assert(ischar(e.Value) && isempty(e.Value) && isequal(e.CharacterLimits, [0 Inf]));
e.ValueChangedFcn = @noter;
e.ValueChangingFcn = @noter;
traceApp = {};
geste(e, 'bon', 'changing');
assert(isempty(e.Value), 'ValueChanging ne change pas encore Value');
assert(strcmp(traceApp{1}.EventName, 'ValueChanging') && strcmp(traceApp{1}.Value, 'bon'));
geste(e, 'bonjour');
assert(strcmp(e.Value, 'bonjour') && numel(traceApp) == 2);
assert(strcmp(traceApp{2}.Value, 'bonjour') && isempty(traceApp{2}.PreviousValue));
geste(e, 'bonjour');
assert(numel(traceApp) == 2, 'la meme valeur ne lance rien');
e.CharacterLimits = [1 3];
assert(isempty(e.Value), 'une valeur trop longue devient vide');
geste(e, 'quatre');
assert(isempty(e.Value) && numel(traceApp) == 2);
refuse(@() set(e, 'Value', 'quatre'));
e.Editable = 'off';
geste(e, 'non');
assert(isempty(e.Value));

%% ----------------------------------------------------- champ de nombre
n = uieditfield(f, 'numeric');
assert(isa(n, 'matlab.ui.control.NumericEditField'));
assert(strcmp(n.Type, 'uinumericeditfield') && n.Value == 0);
assert(isequal(n.Limits, [-Inf Inf]) && strcmp(n.ValueDisplayFormat, '%11.4g'));
assert(strcmp(n.HorizontalAlignment, 'right'));
n.ValueChangedFcn = @noter;
n.Limits = [2 10];
assert(n.Value == 2, 'Value revient dans Limits');
traceApp = {};
geste(n, '7.5');
assert(n.Value == 7.5 && traceApp{1}.PreviousValue == 2);
for refusee = {'abc', '', '11', '1+2', 'NaN', '3+2i'}
    geste(n, refusee{1});
end
assert(n.Value == 7.5 && numel(traceApp) == 1, 'une saisie refusee ne change rien');
refuse(@() set(n, 'Value', 11));
refuse(@() set(n, 'Value', [3 4]));
refuse(@() set(n, 'Value', []));
n.LowerLimitInclusive = 'off';
refuse(@() set(n, 'Value', 2));
n.RoundFractionalValues = 'on';
assert(n.Value == 8);
geste(n, '4.2');
assert(n.Value == 4);
n.AllowEmpty = 'on';
geste(n, '');
assert(isempty(n.Value));
m = uieditfield(f, 'numeric', 'Value', 50, 'Limits', [0 60]);
assert(m.Value == 50, 'les limites se lisent avant la valeur');

%% ---------------------------------------------------- toupie, zone de texte
u = uispinner(f, 'Limits', [0 10], 'Step', 0.5, 'Value', 2.5);
assert(isa(u, 'matlab.ui.control.Spinner') && u.Value == 2.5 && u.Step == 0.5);
u.ValueChangedFcn = @noter;
traceApp = {};
geste(u, 3);
assert(u.Value == 3 && traceApp{1}.PreviousValue == 2.5);
z = uitextarea(f);
assert(isequal(z.Value, {''}) && strcmp(z.WordWrap, 'on'));
z.Value = ["un" "deux"];
assert(isequal(z.Value, {'un'; 'deux'}));
z.ValueChangedFcn = @noter;
traceApp = {};
geste(z, {'un', 'deux', 'trois'});
assert(numel(z.Value) == 3 && numel(traceApp{1}.PreviousValue) == 2);

%% ------------------------------------------------------ liste deroulante
d = uidropdown(f);
assert(isequal(d.Items, {'Option 1', 'Option 2', 'Option 3', 'Option 4'}));
assert(strcmp(d.Value, 'Option 1') && d.ValueIndex == 1 && isempty(d.ItemsData));
d.Items = {'Rouge', 'Vert', 'Bleu'};
assert(strcmp(d.Value, 'Rouge'));
d.Value = 'Vert';
d.Items = {'Noir', 'Vert'};
assert(strcmp(d.Value, 'Vert') && d.ValueIndex == 2, 'le choix reste');
refuse(@() set(d, 'Value', 'Rouge'));
d.ValueChangedFcn = @noter;
traceApp = {};
geste(d, 1);
assert(strcmp(d.Value, 'Noir') && strcmp(traceApp{1}.PreviousValue, 'Vert'));
assert(traceApp{1}.ValueIndex == 1 && traceApp{1}.PreviousValueIndex == 2);
assert(~traceApp{1}.Edited);
d.ItemsData = [10 20];
assert(d.Value == 10);
d.Value = 20;
assert(d.ValueIndex == 2);
refuse(@() set(d, 'Value', 'Vert'));
d.ItemsData = {'x', [1 2 3]};
assert(isequal(d.Value, [1 2 3]));
d.ItemsData = [];
assert(strcmp(d.Value, 'Vert'));
d.Editable = 'on';
geste(d, 'Mauve');
assert(strcmp(d.Value, 'Mauve') && isempty(d.ValueIndex) && traceApp{end}.Edited);
assert(strcmp(uidropdown(f, 'Value', 'b', 'Items', {'a', 'b'}).Value, 'b'));

%% -------------------------------------------------------- zone de liste
l = uilistbox(f, 'Items', {'a', 'b', 'c'});
assert(strcmp(l.Value, 'a') && strcmp(l.Multiselect, 'off'));
l.Value = {};
assert(isempty(l.Value) && iscell(l.Value) && isempty(l.ValueIndex));
l.Multiselect = 'on';
l.Value = {'a', 'c'};
assert(isequal(l.Value, {'a', 'c'}) && isequal(l.ValueIndex, [1 3]));
l.ValueChangedFcn = @noter;
traceApp = {};
geste(l, [2 3]);
assert(isequal(l.Value, {'b', 'c'}) && isequal(traceApp{1}.PreviousValue, {'a', 'c'}));
l.ItemsData = [4 5 6];
assert(isequal(l.Value, [5 6]));

%% -------------------------------------------------- curseur, interrupteur
r = uislider(f);
assert(isequal(r.Limits, [0 100]) && r.Value == 0);
assert(isequal(r.Position, [100 100 150 3]) && isequal(r.MajorTicks, 0:20:100));
assert(isequal(r.MinorTicks, 0:4:100) && strcmp(r.MajorTicksMode, 'auto'));
assert(isequal(r.MajorTickLabels, {'0', '20', '40', '60', '80', '100'}));
assert(abs(r.Step - 0.1) < 1e-12 && strcmp(r.StepMode, 'auto'));
r.Value = 80;
r.Limits = [0 50];
assert(r.Value == 50);
refuse(@() set(r, 'Value', 60));
refuse(@() set(r, 'Limits', [5 5]));
r.Step = 5;
assert(strcmp(r.StepMode, 'manual'));
r.ValueChangedFcn = @noter;
r.ValueChangingFcn = @noter;
traceApp = {};
geste(r, 12, 'changing');
assert(r.Value == 50 && traceApp{1}.Value == 10, 'le pouce suit les pas');
geste(r, 13);
assert(r.Value == 15 && traceApp{2}.PreviousValue == 50);
r.MajorTicks = [0 25 50];
assert(strcmp(r.MajorTicksMode, 'manual'));
r.Orientation = 'vertical';
assert(isequal(r.Position(3:4), [3 150]));
i = uiswitch(f);
assert(isa(i, 'matlab.ui.control.Switch') && strcmp(i.Value, 'Off'));
assert(isequal(i.Items, {'Off', 'On'}) && strcmp(i.Orientation, 'horizontal'));
i.ValueChangedFcn = @noter;
traceApp = {};
geste(i, 2);
assert(strcmp(i.Value, 'On') && strcmp(traceApp{1}.PreviousValue, 'Off'));
assert(isa(uiswitch(f, 'toggle'), 'matlab.ui.control.ToggleSwitch'));
assert(strcmp(uiswitch(f, 'rocker').Orientation, 'vertical'));
close all force

%% --------------------------------------------------- panneau et groupe
f = uifigure;
p = uipanel(f, 'Title', 'Options');
assert(strcmp(p.Units, 'pixels') && isequal(p.Position, [20 20 260 221]));
c = uicheckbox(p);
assert(isequal(c.Parent, p) && isequal(p.Children, c));
g = uibuttongroup(f);
r1 = uiradiobutton(g);
r2 = uiradiobutton(g, 'Text', 'B');
r3 = uiradiobutton(g, 'Text', 'C');
assert(strcmp(r1.Text, 'Radio Button') && r1.Value && ~r2.Value);
assert(isequal(g.SelectedObject, r1) && numel(g.Buttons) == 3);
r2.Value = 1;
assert(~r1.Value && isequal(g.SelectedObject, r2));
r2.Value = 0;
assert(r1.Value, 'le premier reprend le choix');
r1.Value = 0;
assert(r2.Value, 'ou le deuxieme si c''etait lui');
g.SelectionChangedFcn = @noter;
traceApp = {};
geste(r3);
assert(isequal(traceApp{1}.OldValue, r2) && isequal(traceApp{1}.NewValue, r3));
assert(isequal(traceApp{1}.Source, g));
geste(r3);
assert(numel(traceApp) == 1);
g2 = uibuttongroup(f);
b1 = uitogglebutton(g2);
assert(b1.Value && strcmp(b1.Text, 'Toggle Button'));
assert(isa(b1, 'matlab.ui.control.ToggleButton'));
refuse(@() uicontrol(f));
close all force

%% ------------------------------------------------------------ la grille
f = uifigure('Position', [100 100 400 300]);
g = uigridlayout(f);
assert(isa(g, 'matlab.ui.container.GridLayout'));
assert(isequal(g.RowHeight, {'1x', '1x'}) && isequal(g.ColumnWidth, {'1x', '1x'}));
assert(isequal(g.Padding, [10 10 10 10]) && g.RowSpacing == 10 && g.ColumnSpacing == 10);
b1 = uibutton(g); b2 = uibutton(g); b3 = uibutton(g);
assert(isa(b1.Layout, 'matlab.ui.layout.GridLayoutOptions'));
assert(isequal([b1.Layout.Row b1.Layout.Column], [1 1]));
assert(isequal([b2.Layout.Row b2.Layout.Column], [1 2]));
assert(isequal([b3.Layout.Row b3.Layout.Column], [2 1]));
assert(isequal(b1.Position, [10 155 185 135]) && isequal(b2.Position, [205 155 185 135]));
g.ColumnWidth = {100, '2x', '1x'};
g.RowHeight = {22, '1x'};
assert(isequal(b1.Position, [10 268 100 22]));
b2.Layout.Column = [2 3];
assert(isequal(b2.Layout.Column, [2 3]) && isequal(b2.Position, [120 268 270 22]));
b3.Layout.Row = 1; b3.Layout.Column = 1;
g.RowHeight = {30};
assert(isequal(b3.Position, [10 260 100 30]));
refuse(@() set(b1, 'Position', [1 1 10 10]));
refuse(@() poserLigne(b1, 0));
refuse(@() poserLigne(b1, 1.5));
refuse(@() set(g, 'RowHeight', {'large'}));
refuse(@() set(g, 'Position', [0 0 1 1]));
b3.Layout.Row = 4;
assert(isequal(g.RowHeight, {30, '1x', '1x', '1x'}), 'la grille s''agrandit');
g.RowHeight = {30};
assert(numel(g.RowHeight) == 4, 'une ligne occupee ne s''en va pas');
g = uigridlayout(uipanel(f), [3 1], 'Padding', 0, 'RowSpacing', 0);
assert(numel(g.RowHeight) == 3 && numel(g.ColumnWidth) == 1);
assert(isequal(g.Padding, [0 0 0 0]));
a1 = uilabel(g); a2 = uilabel(g); a3 = uilabel(g); a4 = uilabel(g);
assert(a4.Layout.Row == 4 && numel(g.RowHeight) == 4, 'grille pleine');
g.RowHeight = {'fit', 'fit', 'fit', '1x'};
assert(a1.Position(4) >= 15 && a1.Position(4) <= 30, 'fit se mesure');
assert(numel(g.Children) == 4 && isequal(a3.Parent, g) && a2.Position(4) > 0);
interne = uigridlayout(g);
assert(interne.Layout.Row == 5, 'une grille dans une grille');
close all force

%% ---------------------------------------------------------- les onglets
f = uifigure;
g = uitabgroup(f);
assert(strcmp(g.Units, 'pixels') && strcmp(g.TabLocation, 'top'));
assert(isempty(g.SelectedTab));
t1 = uitab(g); t2 = uitab(g, 'Title', 'Deux');
assert(isequal(g.SelectedTab, t1) && isequal(g.Children, [t1; t2]));
g.SelectionChangedFcn = @noter;
traceApp = {};
g.SelectedTab = t2;
assert(isempty(traceApp) && isequal(g.SelectedTab, t2));
geste(g, t1);
assert(isequal(traceApp{1}.OldValue, t2) && isequal(traceApp{1}.NewValue, t1));
delete(t1);
assert(isequal(g.SelectedTab, t2));
refuse(@() uitab(f));
refuse(@() uibutton(g));
b = uibutton(t2);
assert(isequal(findall(f, 'Type', 'uibutton'), b));
close all force
f = figure('Visible', 'off');
g = uitabgroup;                       % dans la figure courante
assert(isequal(g.Parent, f) && isequal(g.Position, [0 0 1 1]));
o = uitab(g);
c = uicontrol(o, 'Style', 'pushbutton');
assert(isequal(c.Parent, o));
close all

%% ------------------------------------------------------------- les axes
f = uifigure;
a = uiaxes(f);
assert(isa(a, 'matlab.ui.control.UIAxes') && strcmp(a.Type, 'axes'));
assert(isequal(a.Position, [10 10 400 300]) && strcmp(a.Units, 'pixels'));
assert(isequal(a.Parent, f) && isequal(f.Children, a));
h = plot(a, 1:3, [2 4 3]);
assert(isequal(h.Parent, a) && isequal(a.Children, h));
title(a, 'Mesures'); xlabel(a, 'n'); a.XLim = [0 4]; grid(a, 'on');
assert(strcmp(a.Title.String, 'Mesures') && isequal(xlim(a), [0 4]));
assert(numel(findall(f, 'Type', 'line')) == 1);
colormap(a, 'gray');
assert(isempty(get(groot, 'CurrentFigure')), 'tracer n''ouvre pas de figure');
a2 = uiaxes(f, 'Position', [420 10 100 100], 'XLim', [0 7]);
assert(isequal(a2.XLim, [0 7]) && isequal(a2.Position, [420 10 100 100]));
bar(a2, [1 2 3]);
assert(numel(a.Children) == 1, 'chacun ses courbes');
cla(a);
assert(isempty(a.Children) && isvalid(a));
a.Visible = 'off';
delete(a);
assert(~isvalid(a) && isvalid(a2) && isequal(f.Children, a2));
g = uigridlayout(f, [1 1]);
a3 = uiaxes(g);
assert(isequal(a3.Position, [10 10 540 400]));
close all force

%% ------------------------------------------- cadran, voyant, tableau
f = uifigure;
j = uigauge(f);
assert(isa(j, 'matlab.ui.control.Gauge') && isequal(j.Limits, [0 100]));
assert(isequal(j.Position, [100 100 120 120]) && isempty(j.ScaleColors));
j.Value = 40;
assert(j.Value == 40);
assert(isa(uigauge(f, 'linear'), 'matlab.ui.control.LinearGauge'));
q = uigauge(f, 'ninetydegree');
assert(strcmp(q.Orientation, 'northwest') && strcmp(q.Type, 'uininetydegreegauge'));
q = uigauge(f, 'semicircular');
assert(strcmp(q.Orientation, 'north'));
v = uilamp(f);
assert(isequal(v.Color, [0 1 0]) && isequal(v.Position, [100 100 20 20]));
v.Color = [1 0 0];
assert(isequal(v.Color, [1 0 0]));
t = uitable(f, 'Data', table([1; 2], {'a'; 'b'}, 'VariableNames', {'n', 'l'}));
assert(istable(t.Data) && isa(t, 'matlab.ui.control.Table'));
t.Data = {1, 'x'; 2, 'y'};
assert(isequal(t.Data, {1, 'x'; 2, 'y'}) && strcmp(t.ColumnName, 'numbered'));

%% ------------------------------------------------------------- dialogue
traceApp = {};
evalc('uialert(f, "Introuvable", "Fichier", "CloseFcn", @noter)');
assert(isempty(findall(f, 'Type', 'uialert')));
geste(f);
assert(numel(traceApp) == 1 && strcmp(traceApp{1}.DialogTitle, 'Fichier'));
evalc(['uiconfirm(f, ''Fermer ?'', ''Fin'', ''Options'', {''Oui'', ''Non''}, ' ...
       '''CloseFcn'', @noter)']);
geste(f, 2);
assert(traceApp{2}.SelectedOptionIndex == 2);
assert(strcmp(traceApp{2}.SelectedOption, 'Non') && isequal(traceApp{2}.Source, f));
assert(strcmp(traceApp{2}.EventName, 'ConfirmDialogClosed'));
refuse(@() uialert(figure('Visible', 'off'), 'a', 'b'));
close all
refuse(@() uiconfirm(f, 'a', 'b', 'Options', {'1', '2', '3', '4', '5'}));
try
    reponse = uiconfirm(f, 'a', 'b');
    error('MatLibre:essai', 'sans bureau, personne ne peut repondre');
catch err
    assert(strcmp(err.identifier, 'MatLibre:dialog:NoDisplay'));
end
evalc('uialert(f, ''x'', ''y'', ''CloseFcn'', @noter)');
close(f);
assert(numel(traceApp) == 3, 'fermer la figure ferme la boite');

%% ----------------------------------- attente, fermeture, parcours, get
f = uifigure('CloseRequestFcn', @(s, e) noter(s, e));
traceApp = {};
close(f);
assert(isvalid(f) && numel(traceApp) == 1);
f.CloseRequestFcn = 'closereq';
tic;
uiwait(f, 0.05);
assert(toc >= 0.04);
uiresume(f);
b = uibutton(f, 'Tag', 'ok');
u = uilabel(f, 'UserData', 7);
assert(isequal(f.Children, [u; b]));
assert(isequal(findall(f, 'Tag', 'ok'), b));
s = get(u);
assert(s.UserData == 7 && strcmp(s.Text, 'Label'));
assert(contains(evalc('disp(b)'), 'Button'));
b.DeleteFcn = @noter;
delete(b);
assert(~isvalid(b) && numel(traceApp) == 2 && isequal(f.Children, u));
panneau = uipanel(f);
u.Parent = panneau;
assert(isequal(panneau.Children, u));
delete(panneau);
assert(~isvalid(u));
close(f);

%% ------------------------------------------- une application complete
addpath(fullfile(fileparts(mfilename('fullpath')), 'imbriquees'));
app = appCompteur();
geste(app.bouton);
geste(app.bouton);
assert(strcmp(app.etiquette.Text, '2'));
app.curseur.Value = 3;
geste(app.bouton);
assert(strcmp(app.etiquette.Text, '5'));
closeApp(app.figure);
assert(~isvalid(app.bouton));
clear global traceApp
%% -------------------------------------------- défauts trouvés à la relecture
% clf d'une fenêtre d'application n'en fait pas la figure courante.
close all;
f = uifigure('Visible', 'off');
uibutton(f);
clf(f);
assert(isempty(f.Children) && isempty(get(groot, 'CurrentFigure')));
% La racine ne liste pas une poignée cachée, findobj non plus, ni ce que la
% figure contient ; findall les rend.
assert(isempty(get(groot, 'Children')));
b = uibutton(f, 'Tag', 'go');
assert(isempty(findobj(f, 'Tag', 'go')) && isequal(findall(f, 'Tag', 'go'), b));
f.HandleVisibility = 'on';
assert(any(get(groot, 'Children') == f) && isequal(findobj(f, 'Tag', 'go'), b));

% La valeur d'un geste reste dans Limits, l'arrondi compris.
s = uislider(f, 'Limits', [0 pi]);
matlibre_declencher_controle(s, pi);
assert(s.Value <= s.Limits(2) && s.Value == pi);

% Déplacer l'onglet montré : l'ancien groupe montre une autre page.
g1 = uitabgroup(f);
g2 = uitabgroup(f);
t1 = uitab(g1); t2 = uitab(g1); t3 = uitab(g2);
t1.Parent = g2;
assert(isequal(g1.SelectedTab, t2) && isequal(g2.SelectedTab, t3));
% Déplacer un bouton choisi : un seul reste choisi.
p1 = uibuttongroup(f);
p2 = uibuttongroup(f);
r1 = uiradiobutton(p1); r2 = uiradiobutton(p2);
r1.Parent = p2;
assert(~r1.Value && r2.Value && isequal(p2.SelectedObject, r2));

% InnerPosition : en lecture seule pour un panneau et un groupe de boutons ;
% réécrite telle quelle, elle ne déplace pas un groupe d'onglets.
assert(strcmp(identifiantErreur(@() set(uipanel(f), 'InnerPosition', [1 1 9 9])), ...
              'MATLAB:hg:propswch:PropertyReadOnly'));
assert(strcmp(identifiantErreur(@() set(p1, 'InnerPosition', [1 1 9 9])), ...
              'MATLAB:hg:propswch:PropertyReadOnly'));
for cote = {'top', 'bottom', 'left', 'right'}
    g1.TabLocation = cote{1};
    g1.Position = [30 40 300 200];
    g1.InnerPosition = g1.InnerPosition;
    assert(max(abs(g1.Position - [30 40 300 200])) < 1e-9);
end

% Changer Limits garde une valeur permise.
n = uieditfield(f, 'numeric', 'Value', 5, 'RoundFractionalValues', 'on');
n.Limits = [6.5 20];
assert(n.Value == 7);
n.Limits = [0 6.5];
assert(n.Value == 6);
n = uispinner(f, 'Limits', [0 100], 'Value', 5, 'LowerLimitInclusive', 'off');
n.Limits = [50 100];
assert(n.Value > 50 && n.Value < 50.001);
n.UpperLimitInclusive = 'off';
n.Limits = [0 20];
assert(n.Value < 20 && n.Value > 19.999);
n = uieditfield(f, 'numeric', 'Value', 5, 'RoundFractionalValues', 'on');
assert(~isempty(identifiantErreur(@() set(n, 'Limits', [6.2 6.8]))));
assert(strcmp(n.RoundFractionalValues, 'off') && n.Value == 6.2);

% Une création qui échoue ne laisse pas de fenêtre.
avant = numel(findall(groot, 'Type', 'figure'));
assert(~isempty(identifiantErreur(@() uibutton('Txt', 'OK'))));
assert(~isempty(identifiantErreur(@() uitab('Txt', 'OK'))));
assert(numel(findall(groot, 'Type', 'figure')) == avant);

% Deux graduations voisines ne s'écrivent pas pareil.
s = uislider(f, 'Limits', [2000000 2000100]);
assert(numel(unique(s.MajorTickLabels)) == numel(s.MajorTicks));
assert(strcmp(s.MajorTickLabels{2}, sprintf('%d', s.MajorTicks(2))));
delete(f);

% Après la suppression de l'onglet montré, l'export dessine l'autre.
f = uifigure('Visible', 'off');
g = uitabgroup(f, 'Position', [10 10 500 380]);
t1 = uitab(g); t2 = uitab(g);
a = uiaxes(t2); plot(a, 1:3); title(a, 'Seconde');
fichier = [tempname '.svg'];
saveas(f, fichier);
assert(~contains(fileread(fichier), 'Seconde'));
delete(t1);
saveas(f, fichier);
assert(contains(fileread(fichier), 'Seconde'));
delete(fichier);
delete(f);

% Dans une figure ordinaire, une page a la taille de la zone de son groupe.
f = figure('Visible', 'off', 'Position', [1 1 400 300]);
t = uitab(uitabgroup(f));
b = uicontrol(t, 'Units', 'normalized', 'Position', [0 0 1 1]);
b.Units = 'pixels';
assert(isequal(b.Position(3:4), t.Position(3:4)) && b.Position(3) == 398);
close(f);

disp('uifigure : toutes les verifications passent');

function geste(h, varargin)
%GESTE Ce que l'utilisateur ferait dans la fenêtre.
    matlibre_declencher_controle(h, varargin{:});
end

function noter(~, e)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = e;
end

function poserLigne(b, ligne)
    b.Layout.Row = ligne;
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

function id = identifiantErreur(f)
%IDENTIFIANTERREUR L'identifiant de l'erreur que lève F, vide sinon.
    id = '';
    try
        f();
    catch e
        id = e.identifier;
    end
end
