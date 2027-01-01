% test_uifigure_couleur.m — « uicolorpicker » et « focus », sans fenêtre à
% l'écran. Les valeurs attendues viennent des pages uicolorpicker,
% ColorPicker et focus de MathWorks.
disp('--- uicolorpicker ---');
close all force

%% ---------------------------------------------------- les valeurs par défaut
c = uicolorpicker;                  % sans parent : une fenetre neuve
f = c.Parent;
assert(isa(f, 'matlab.ui.Figure') && isa(c, 'matlab.ui.control.ColorPicker'));
assert(strcmp(c.Type, 'uicolorpicker') && isequal(c.Value, [1 0 0]));
assert(isequal(c.Position, [100 100 38 22]));
assert(isequal(c.InnerPosition, c.Position) && isequal(c.OuterPosition, c.Position));
assert(strcmp(c.Icon, '') && strcmp(c.Enable, 'on') && strcmp(c.Visible, 'on'));
assert(isempty(c.ValueChangedFcn) && isempty(c.Tooltip) && isempty(c.Layout));
assert(numel(c.BackgroundColor) == 3);
c.Position(3:4) = [100 30];
assert(isequal(c.Position, [100 100 100 30]));

%% ------------------------------------------- une couleur, sous ses écritures
ecrits = {'green', [0 1 0]; 'b', [0 0 1]; "yellow", [1 1 0]; '#FF8800', [255 136 0] / 255; ...
          "#f80", [255 136 0] / 255; [0.4 0.6 0.7], [0.4 0.6 0.7]};
for k = 1:size(ecrits, 1)
    c.Value = ecrits{k, 1};
    assert(isequal(c.Value, ecrits{k, 2}), 'Value se relit en triplet');
end
for faux = {[1 2 3], [1 0], 'pourpre', 'none', 3, {}, [0 0 NaN]}
    refuse(@() set(c, 'Value', faux{1}));
end
assert(isequal(c.Value, [0.4 0.6 0.7]), 'un refus ne change rien');
c.BackgroundColor = 'w';
assert(isequal(c.BackgroundColor, [1 1 1]));
refuse(@() c.FontSize);             % pas de texte, pas de police

%% ------------------------------------------------------------------ l'icône
for nom = {'fill', 'line', 'text', ''}
    c.Icon = nom{1};
    assert(strcmp(c.Icon, nom{1}));
end
c.Icon = "FILL";
assert(strcmp(c.Icon, 'fill'));
c.Icon = zeros(8, 8, 3);
c.Icon = eye(4);
assert(isequal(c.Icon, eye(4)), 'une image en gris aussi');
refuse(@() set(c, 'Icon', 'introuvable.png'));

%% ---------------------------------------------------------------- les gestes
c.Value = 'red';
c.ValueChangedFcn = @(s, e) set(s, 'UserData', [s.UserData, {e}]);
matlibre_declencher_controle(c, [0 0 1]);
e = c.UserData{1};
assert(isequal(c.Value, [0 0 1]) && isequal(e.Value, [0 0 1]));
assert(isequal(e.PreviousValue, [1 0 0]) && strcmp(e.EventName, 'ValueChanged'));
assert(isa(e, 'matlab.ui.eventdata.ValueChangedData') && e.Source == c);
matlibre_declencher_controle(c, 'blue');
c.Value = 'k';
assert(numel(c.UserData) == 1, 'ni la meme couleur, ni le programme');
c.Value = [0.4 0.6 0.7];
matlibre_declencher_controle(c, [102 153 179] / 255);
assert(numel(c.UserData) == 1 && isequal(c.Value, [0.4 0.6 0.7]), ...
       'la meme, a la finesse de l''ecran');
c.Enable = 'off';
matlibre_declencher_controle(c, [0 1 0]);
assert(isequal(c.Value, [0.4 0.6 0.7]), 'inactif, rien ne change');
close(f)

%% --------------------------------------------------- dans une grille : l'exemple
fig = uifigure;
g = uigridlayout(fig);
g.RowHeight = {'1x', 'fit'};
g.ColumnWidth = {'1x', 'fit', 'fit', '1x'};
ax = uiaxes(g);
ax.Layout.Row = 1;
ax.Layout.Column = [1 4];
p = plot(ax, 1:3, [2 1 3]);
lbl = uilabel(g, Text="Plot color:");
lbl.Layout.Row = 2;
lbl.Layout.Column = 2;
c = uicolorpicker(g, Value=p.Color, ...
                  ValueChangedFcn=@(src, event) set(p, 'Color', event.Value));
c.Layout.Row = 2;
c.Layout.Column = 3;
assert(max(abs(c.Value - p.Color)) < 1e-12);
assert(c.Layout.Row == 2 && c.Layout.Column == 3);
assert(isequal(round(c.Position(3:4)), [38 22]), 'fit : sa taille repliee');
matlibre_declencher_controle(c, 'magenta');
assert(isequal(p.Color, [1 0 1]));

%% --------------------------------------------------------------------- focus
focus(c)
focus(uibutton(fig))
c.Enable = 'off';
focus(c)
refuse(@() focus(lbl));
refuse(@() focus(g));
refuse(@() focus(fig));
refuse(@() focus(3));
refuse(@() focus([c c]));
close(fig)
disp('uicolorpicker : ok');

function refuse(appel)
    try
        appel();
    catch
        return
    end
    error('MatLibre:essai', 'une erreur etait attendue : %s', func2str(appel));
end
