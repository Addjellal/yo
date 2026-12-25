% L'aspect des textes : text, title, xlabel..., et l'étiquette d'une droite
% constante, d'après les pages « Text Properties » et « ConstantLine
% Properties ».
close all; figure; ax = axes; plot(1:5); xlim([0 10]); ylim([0 10]);

% --- Les valeurs d'office ----------------------------------------------------
t = text(2, 3, 'bonjour');
assert(isequal(t.Position, [2 3 0]) && strcmp(t.Units, 'data'));
assert(strcmp(t.FontWeight, 'normal') && strcmp(t.FontAngle, 'normal'));
assert(strcmp(t.EdgeColor, 'none') && strcmp(t.BackgroundColor, 'none'));
assert(strcmp(t.LineStyle, '-') && t.LineWidth == 0.5 && t.Margin == 3);
assert(t.Rotation == 0 && strcmp(t.Clipping, 'off'));
assert(strcmp(t.HorizontalAlignment, 'left') && strcmp(t.VerticalAlignment, 'middle'));

% --- Écrites, relues, dessinées ------------------------------------------------
t = text(5, 5, 'mot', 'Color', 'r', 'FontWeight', 'bold', 'FontAngle', 'italic', ...
    'Rotation', 30, 'BackgroundColor', [1 1 0], 'EdgeColor', 'k', 'FontSize', 14);
assert(isequal(t.Color, [1 0 0]) && strcmp(t.FontWeight, 'bold') && t.FontSize == 14);
assert(isequal(t.BackgroundColor, [1 1 0]) && t.Rotation == 30);
svg = matlibre_svg();
assert(~isempty(strfind(svg, 'rotate(-30')));      % sens trigonométrique
assert(~isempty(strfind(svg, 'font-style="italic"')));
assert(~isempty(strfind(svg, '#FFFF00')));
t.Visible = 'off';
assert(isempty(strfind(matlibre_svg(), 'rotate(-30')));
refus = '';
try, t.FontWeight = 'gras'; catch err, refus = err.message; end
assert(~isempty(strfind(refus, 'FontWeight')));

% --- Extent : [gauche bas largeur hauteur], en lecture seule --------------------
t = text(2, 5, 'large');
e = t.Extent;
assert(numel(e) == 4 && abs(e(1) - 2) < 0.05 && e(3) > 0 && e(4) > 0);
assert(abs(e(2) + e(4) / 2 - 5) < 0.05);            % 'middle' : centré sur 5
grand = text(2, 5, 'large', 'FontSize', 22);
assert(grand.Extent(3) > 1.5 * e(3));
droite = text(2, 5, 'large', 'HorizontalAlignment', 'right');
assert(abs(droite.Extent(1) + droite.Extent(3) - 2) < 0.05);
refus = false;
try, t.Extent = [0 0 1 1]; catch, refus = true; end
assert(refus);

% --- Units : mesuré depuis le coin bas gauche de l'axe ---------------------------
t = text(2, 5, 'ici');
t.Units = 'normalized';
assert(max(abs(t.Position(1:2) - [0.2 0.5])) < 1e-9);
t.Units = 'data';
assert(max(abs(t.Position(1:2) - [2 5])) < 1e-9);
t.Units = 'inches'; pouces = t.Position;
t.Units = 'centimeters';
assert(max(abs(t.Position(1:2) - 2.54 * pouces(1:2))) < 1e-9);
t.Units = 'points';
assert(max(abs(t.Position(1:2) - 72 * pouces(1:2))) < 1e-9);
% Donnée en fraction, la place suit l'axe et non les données.
n = text(0.5, 0.5, 'milieu', 'Units', 'normalized');
xlim([0 100]);
assert(isequal(n.Position(1:2), [0.5 0.5]));
n.Units = 'data';
assert(max(abs(n.Position(1:2) - [50 5])) < 1e-9);
xlim([0 10]);

% --- Un nombre pour texte : sprintf('%g') ------------------------------------------
t = text(1, 1, 'a'); t.String = 0.25;
assert(strcmp(t.String, '0.25'));

% --- Le titre et les étiquettes des axes --------------------------------------------
h = title('Titre', 'Color', 'b', 'FontAngle', 'italic', 'FontSize', 20);
assert(isequal(h.Color, [0 0 1]) && h.FontSize == 20 && strcmp(h.FontWeight, 'bold'));
x = xlabel('abscisses');
assert(strcmp(x.FontWeight, 'normal') && x.FontSize == 11);
x.FontWeight = 'bold'; x.Color = [0 0.5 0];
assert(strcmp(get(ax.XLabel, 'FontWeight'), 'bold'));
svg = matlibre_svg();
assert(~isempty(strfind(svg, 'font-size="20')) && ~isempty(strfind(svg, '#0000FF')));
y = ylabel('cachee'); y.Visible = 'off';
assert(isempty(strfind(matlibre_svg(), 'cachee')));
y.Visible = 'on';
assert(~isempty(strfind(matlibre_svg(), 'cachee')));

% --- Une droite constante et son étiquette --------------------------------------------
d = xline(3, '--', 'seuil');
assert(d.Value == 3 && strcmp(d.InterceptAxis, 'x') && strcmp(d.Layer, 'bottom'));
assert(d.LineWidth == 0.5 && d.Alpha == 0.7 && strcmp(d.Label, 'seuil'));
assert(strcmp(d.LabelHorizontalAlignment, 'right') && strcmp(d.LabelVerticalAlignment, 'top'));
assert(strcmp(d.LabelOrientation, 'aligned'));
d.Color = 'r';
assert(isequal(d.LabelColor, [1 0 0]) && strcmp(d.LabelColorMode, 'auto'));
d.LabelColor = 'b';
assert(strcmp(d.LabelColorMode, 'manual') && isequal(d.Color, [1 0 0]));
svg = matlibre_svg();
assert(~isempty(strfind(svg, 'rotate(-90')));       % « from bottom to top »
combien = numel(strfind(svg, 'rotate(-90'));
d.LabelOrientation = 'horizontal';
assert(numel(strfind(matlibre_svg(), 'rotate(-90')) == combien - 1);
d.Value = 4;
assert(d.Value == 4);
d = yline(2, 'r', 'bas', 'LabelHorizontalAlignment', 'center', ...
    'LabelVerticalAlignment', 'middle', 'Layer', 'top');
assert(strcmp(d.Layer, 'top'));
refus = false;
try, yline(2, 'Layer', 'milieu'); catch, refus = true; end
assert(refus);

% --- Dans un panneau caché, un texte se mesure comme une fois montré ---------------------
f = figure; p = uipanel(f); a = axes(p); xlim(a, [0 10]);
essais = cell(1, 2);
for vu = [true false]
    p.Visible = vu;
    t = text(a, 5, 0.5, 'x');
    e = t.Extent;
    t.Units = 'normalized';
    u = text(a, .5, .5, 'x', 'FontUnits', 'normalized', 'FontSize', 0.1);
    u.FontUnits = 'points';
    essais{2 - vu} = [e, t.Position, u.FontSize];
end
assert(max(abs(essais{1} - essais{2})) < 1e-9 && essais{1}(3) > 0);
assert(abs(essais{1}(5) - 0.5) < 1e-9 && essais{1}(end) > 5);
close(f);

% --- La couleur posée l'emporte sur SeriesIndex (page Text Properties) --------------------
figure; axes;
t = text(1, 1, 'a', 'Color', 'r'); t.SeriesIndex = 2;
assert(isequal(t.Color, [1 0 0]) && t.SeriesIndex == 2);
u = text(1, 1, 'b'); u.SeriesIndex = 2;
assert(max(abs(u.Color - [0.8510 0.3255 0.0980])) < 1e-3);
close

% --- Une copie garde l'aspect -------------------------------------------------------------
t = text(5, 5, 'copie', 'FontAngle', 'italic', 'Rotation', 45, 'Margin', 7);
figure; autre = axes; u = copyobj(t, autre);
assert(strcmp(u.FontAngle, 'italic') && u.Rotation == 45 && u.Margin == 7);
u.Rotation = 10;
assert(t.Rotation == 45);
b = copyobj(ax, figure);
assert(isequal(get(b.Title, 'Color'), [0 0 1]));
close all
disp('textes : ok');
