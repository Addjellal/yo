% Chaque tracé rend l'objet que nomme sa page, avec les propriétés que la
% page « ... Properties » lui donne, lisibles et inscriptibles. Les valeurs
% comparées viennent des exemples imprimés de la documentation de MathWorks.
warning('off', 'all');
figure;
rng(1);

%% ------------------------------------------------------------ les classes
primitif = 'matlab.graphics.primitive.';
trace = 'matlab.graphics.chart.primitive.';
fonction = 'matlab.graphics.function.';
[X, Y] = meshgrid(1:4);
f2 = @(x, y) x + y;
cas = {
    'plot', {1:3}, [trace 'Line'], 'line'
    'scatter', {1:3, 1:3}, [trace 'Scatter'], 'scatter'
    'bar', {1:3}, [trace 'Bar'], 'bar'
    'barh', {1:3}, [trace 'Bar'], 'bar'
    'area', {1:3}, [trace 'Area'], 'area'
    'stem', {1:3}, [trace 'Stem'], 'stem'
    'stem3', {magic(3)}, [trace 'Stem'], 'stem'
    'stairs', {1:3}, [trace 'Stair'], 'stair'
    'errorbar', {1:3, 1:3}, [trace 'ErrorBar'], 'errorbar'
    'histogram', {1:9}, [trace 'Histogram'], 'histogram'
    'histogram2', {1:9, 1:9}, [trace 'Histogram2'], 'histogram2'
    'quiver', {X, Y, X, Y}, [trace 'Quiver'], 'quiver'
    'quiver3', {X, Y, X, X, Y, X}, [trace 'Quiver'], 'quiver'
    'surf', {magic(4)}, [trace 'Surface'], 'surface'
    'mesh', {magic(4)}, [trace 'Surface'], 'surface'
    'fill', {[0 1 1], [0 0 1], 'r'}, [primitif 'Patch'], 'patch'
    'patch', {[0 1 1], [0 0 1], 'r'}, [primitif 'Patch'], 'patch'
    'rectangle', {}, [primitif 'Rectangle'], 'rectangle'
    'line', {1:3, 1:3}, [primitif 'Line'], 'line'
    'text', {1, 1, 'a'}, [primitif 'Text'], 'text'
    'image', {magic(4)}, [primitif 'Image'], 'image'
    'xline', {2}, 'matlab.graphics.chart.decoration.ConstantLine', 'constantline'
    'fplot', {@sin}, [fonction 'FunctionLine'], 'functionline'
    'fplot3', {@sin, @cos, @(t) t}, [fonction 'ParameterizedFunctionLine'], ''
    'fsurf', {f2}, [fonction 'FunctionSurface'], 'functionsurface'
    'fcontour', {f2}, [fonction 'FunctionContour'], 'functioncontour'
    'fimplicit', {f2}, [fonction 'ImplicitFunctionLine'], 'implicitfunctionline'};
for k = 1:size(cas, 1)
    clf;
    h = feval(cas{k, 1}, cas{k, 2}{:});
    assert(strcmp(class(h), cas{k, 3}), '%s rend un %s', cas{k, 1}, class(h));
    assert(isempty(cas{k, 4}) || strcmp(h.Type, cas{k, 4}), '%s : Type %s', cas{k, 1}, h.Type);
    assert(isequal(h, findobj(gca, 'Type', h.Type)), '%s : un seul objet', cas{k, 1});
    % Ce que tout objet a.
    h.Tag = 'marque';
    h.UserData = {k};
    if ~any(strcmp(h.Type, {'text', 'rectangle', 'image', 'light'}))
        h.DisplayName = 'nom';        % leurs pages ne l'ont pas
    end
    h.Visible = 'off';
    assert(isequal(findobj(gca, 'Tag', 'marque'), h) && h.UserData{1} == k && ...
           strcmp(h.Visible, 'off'), cas{k, 1});
    assert(refuse(@() setfield(h, 'PasUnePropriete', 1)), cas{k, 1}); %#ok<SFLD>
    delete(h);
    assert(~isvalid(h) && isempty(get(gca, 'Children')), '%s : delete', cas{k, 1});
end

%% --------------------------------------------------------------- barres
b = bar([3 5 2; 1 4 6]);
assert(numel(b) == 3 && isequal(b(2).YData, [5 4]) && b(1).BarWidth == 0.8);
b(1).BarLayout = 'stacked';
assert(isequal(b(2).YEndPoints, [8 5]) && isequal(b(2).YData, [5 4]));
b = bar(1:3, 'FaceColor', 'flat');
b.CData(2, :) = [1 0 0];
assert(isequal(b.CData(2, :), [1 0 0]) && b.BaseValue == 0);
b.BaseValue = 1;
assert(strcmp(get(barh([3 5 2 7]), 'Horizontal'), 'on') && isequal(xlim, [0 7]));

%% ---------------------------------------------------------------- aires
% « Each object corresponds to a different column of Y », empilées ; la ligne
% de base est le dernier argument (page area).
Y = [1 5 3; 3 2 7; 1 5 3; 2 6 1];
a = area(Y, -4);
assert(numel(a) == 3 && isequal([a.BaseValue], [-4 -4 -4]) && isequal(ylim, [-4 12]));
assert(isequal(a(2).YData, [5 2 5 6]) && ~isequal(a(1).FaceColor, a(2).FaceColor));
a(1).YData = [0 0 0 0];
assert(isequal(ylim, [-4 10]), 'les aires du dessus descendent');
a = area([3 1 2], [30 10 20]);
assert(isequal(a.XData, 1:3) && isequal(a.YData, [10 20 30]), 'X est trie');
assert(refuse(@() area(1:3, 1:2)) && refuse(@() area(1:3, 'Color', 'r')));

%% ------------------------------------------------------------- polygones
% « each column corresponds to a polygon » (page fill).
x = [2 0; 2 0; 4 4];
y = [0 2; 1 4; 0 2];
for couleur = {[1; 0], [0.5 1; 0 1; 1 0], 'red', [0.8 0.7 0.8]}
    p = fill(x, y, couleur{1});
    assert(numel(p) == 2);
end
p = fill([0 1 1], [0 0 1], 'r', [2 3 3], [0 0 1], 'b', 'FaceAlpha', 0.5);
assert(numel(p) == 2 && isequal([p.FaceAlpha], [0.5 0.5]));
assert(refuse(@() fill(x, y, [1 2 3 4])) && refuse(@() fill(1:3)));

%% -------------------------------------------------------- histogrammes
h = histogram([2 3 5 7 11 13 17 19 23 29], 6);
assert(isequal(h.Values, [2 2 2 2 1 1]) && max(abs(h.BinEdges - (0:4.9:29.4))) < 1e-12);
h.BinWidth = 10;
assert(isequal(h.BinEdges, 0:10:30) && strcmp(h.BinMethod, 'manual'));
h.Normalization = 'cdf';
assert(abs(h.Values(end) - 1) < 1e-12 && refuse(@() set(h, 'Values', 1)));
h = histogram(randn(1, 100), 23);
assert(morebins(h) == 26 && morebins(h) == 29);
h.NumBins = 23;
assert(fewerbins(h) == 20 && fewerbins(h) == 18);
% Le remplissage 'none' survit à la copie que le bureau dessine.
h = histogram(1:10, 'FaceColor', 'none');
assert(contains(matlibre_svg(), 'fill="none"'));

% histcounts2 : l'exemple imprimé, N de la taille des classes en X par Y.
x = [1 1 2 3 2 2 1 1 2 3];
y = [5 6 3 8 9 1 2 7 5 1];
[n, bx, by, rx, ry] = histcounts2(x, y, [3 4]);
assert(isequal(n, [1 0 2 1; 1 1 1 1; 1 0 0 1]));
assert(max(abs(bx - [0.6 1.4 2.2 3])) < 1e-12 && max(abs(by - (0:2.3:9.2))) < 1e-12);
assert(isequal(rx, [1 1 2 3 2 2 1 1 2 3]) && isequal(size(ry), size(y)));
[~, bx] = histcounts2([-10 10], [0 1], 'BinMethod', 'integers');
assert(bx(1) == -10.5 && bx(end) == 10.5);
[n, ~, ~, rx] = histcounts2([1 NaN 9], [1 1 1], 0:2, 0:2);
assert(sum(n(:)) == 1 && isequal(rx, [2 0 0]));
c = histcounts2(x, y, [3 4], 'Normalization', 'cumcount');
assert(c(end, end) == 10 && c(2, 2) == 3, 'cumul en x et en y');
p = histcounts2(x, y, [3 4], 'Normalization', 'pdf');
assert(abs(sum(p(:)) * 0.8 * 2.3 - 1) < 1e-12);
[n, bx] = histcounts2(x, y, 'XBinLimits', [1 2], 'YBinLimits', [0 9], 'NumBins', [2 3]);
assert(sum(n(:)) == 8 && isequal(bx, [1 1.5 2]));
assert(refuse(@() histcounts2(1:3, 1:4)) && refuse(@() histcounts2(x, y, 0)) && ...
       refuse(@() histcounts2(x, y, 'Truc', 1)) && ...
       refuse(@() histcounts2(x, y, 'Normalization', 'truc')));

h = histogram2(x, y, [3 4]);
assert(isequal(h.Values, [1 0 2 1; 1 1 1 1; 1 0 0 1]) && isequal(h.NumBins, [3 4]));
assert(strcmp(h.DisplayStyle, 'bar3') && strcmp(h.FaceColor, 'auto') && ...
       strcmp(h.ShowEmptyBins, 'off') && ~isequal(view, [0 90]));
assert(isequal(zlim, [0 2]), 'les barres montent jusqu''au plus grand effectif');
h.DisplayStyle = 'tile';
assert(strcmp(h.FaceColor, 'flat'), 'des tuiles prennent la palette');
h.BinWidth = [1 5];
assert(isequal(h.XBinEdges, 1:3) && isequal(h.YBinEdges, 0:5:10));
h.Normalization = 'probability';
assert(abs(sum(h.Values(:)) - 1) < 1e-12);
h.NumBins = [15 15];
morebins(h, 'x');
morebins(h, 'x');
fewerbins(h, 'y');
fewerbins(h, 'y');
assert(isequal(h.NumBins, [19 11]), 'les nombres de la page morebins');
bords = [-Inf -2:0.4:2 Inf];
h = histogram2(randn(1, 50), randn(1, 50), bords, bords);
assert(isequal(h.NumBins, [12 12]) && strcmp(h.BinWidth, 'nonuniform'));
h = histogram2('XBinEdges', 0:2, 'YBinEdges', 0:3, 'BinCounts', [1 2 3; 4 5 6]);
assert(isequal(h.Values, [1 2 3; 4 5 6]) && strcmp(h.BinCountsMode, 'manual'));
assert(refuse(@() set(h, 'NumBins', 3)) && refuse(@() histogram2(1:3, 1:4)));

%% ------------------------------------------- barres d'erreur, fleches, tiges
e = errorbar(1:3, 1:3, [1 1 1], 'both', 'o', 'CapSize', 10);
assert(e.CapSize == 10 && isequal(e.XNegativeDelta, [1 1 1]) && strcmp(e.LineStyle, 'none'));
assert(numel(errorbar([1 2; 3 4], ones(2))) == 2);
[X, Y] = meshgrid(1:3);
q = quiver(X, Y, X, Y);
assert(strcmp(q.AutoScale, 'on') && q.AutoScaleFactor == 0.9 && q.MaxHeadSize == 0.2);
assert(strcmp(q.ShowArrowHead, 'on') && strcmp(q.Alignment, 'tail') && isempty(q.WData));
q = quiver(X, Y, X, Y, 'or');
assert(strcmp(q.ShowArrowHead, 'off') && strcmp(q.Marker, 'o'), 'un marqueur ote les pointes');
r = rectangle('Position', [1 2 3 4], 'Curvature', 0.5);
r.Position(3) = 6;
assert(isequal(r.Position, [1 2 6 4]) && refuse(@() set(r, 'Curvature', 2)));

%% ------------------------------------------------------- lignes de niveau
x = -5:0.5:5;
[X, Y] = meshgrid(x, x);
Z = X.^2 + Y.^2;
M = contourc(x, x, Z);
assert(isequal(M(:, 1)', [5 29]), 'la page contourc');
M = contourc(x, x, Z, 10);
assert(abs(M(1, 1) - 50 / 11) < 1e-12 && M(2, 1) == 37);
[~, c] = contour(peaks);
assert(isequal(c.LevelList, -6:2:8) && strcmp(c.ShowText, 'off'));
c.ShowText = 'on';
assert(contains(matlibre_svg(), '>8<') && isscalar(get(gca, 'Children')));
c.LevelList = [0 1];
assert(isequal(c.LevelList, [0 1]) && c.ContourMatrix(1, 1) == 0);
[~, c] = contourf(peaks);
assert(strcmp(c.FaceColor, 'flat'));

%% ----------------------------------------------------- traces de fonctions
g = fplot(@sin);
assert(isequal(g.XRange, [-5 5]) && strcmp(g.XRangeMode, 'auto') && g.MeshDensity == 23);
g.Function = @cos;
g.XRange = [0 1];
assert(isequal(g.XData([1 end]), [0 1]) && abs(g.YData(end) - cos(1)) < 1e-12);
assert(strcmp(g.XRangeMode, 'manual') && refuse(@() set(g, 'XData', 1)));
plot(1:3);
hold on;
xlim([-1 1]);
g = fplot(@(x) x, 'r--', 'LineWidth', 2);
assert(isequal(g.XRange, [-1 1]) && g.LineWidth == 2, 'la fonction suit les limites fixees');
hold off;
s = fsurf(@(x, y) x .* y, [0 1 0 2]);
assert(isequal(size(s.ZData), [35 35]) && isequal(s.YRange, [0 2]));
s.MeshDensity = 10;
assert(isequal(size(s.ZData), [10 10]) && refuse(@() get(s, 'CData')));
c = fcontour(@(x, y) x.^2 + y.^2, 'MeshDensity', 3);
assert(isequal(size(c.XData), [3 3]) && strcmp(c.Fill, 'off') && refuse(@() set(c, 'XData', 3)));
i = fimplicit(@(x, y) x.^2 + y.^2 - 1);
assert(max(abs(hypot(i.XData, i.YData) - 1)) < 1e-2 && i.MeshDensity == 151);
[xs, ys] = fplot(@(x) x.^2, [0 2]);
assert(ys(end) == 4 && isequal(i, findobj(gca, 'Type', 'implicitfunctionline')), ...
       '[x,y] = fplot ne trace rien');

%% ------------------------------------------------------------- surfaces
s = surf(peaks(10));
s.ZData = magic(4);
assert(isequal(s.XData(1, :), 1:4) && isequal(s.CData, magic(4)), 'une autre taille');
s.XData = [0 1 2 3];
assert(isequal(s.XData(2, :), 0:3));

%% --------------------------------------------------------- graduations
plot(0:10, 0:10);
a = gca;
assert(strcmp(a.XTickMode, 'auto') && strcmp(a.XTickLabelMode, 'auto'));
assert(isequal(a.XTickLabel(:)', {'0', '2', '4', '6', '8', '10'}));
a.XTickLabel = {};
assert(isempty(a.XTickLabel) && strcmp(a.XTickLabelMode, 'manual') && ...
       strcmp(a.XTickMode, 'auto'));
xticklabels('auto');
assert(numel(xticklabels) == 6 && strcmp(xticklabels('mode'), 'auto'));
xticks([]);
assert(isempty(xticks) && strcmp(xticks('mode'), 'manual'));
xticks([2 4 6]);
xticklabels({'a', 'b'});
assert(isequal(a.XTickLabel(:)', {'a', 'b', ''}) && strcmp(a.XTickMode, 'manual'));
% « If you do not specify enough labels for all the tick values, then the
% labels repeat » : la propriété, non la fonction.
a.YTick = [0 5 10];
a.YTickLabel = {'u', 'v'};
dessin = matlibre_svg();
assert(numel(strfind(dessin, '>u<')) == 2 && numel(strfind(dessin, '>v<')) == 1);
assert(refuse(@() xticks([3 2 1])) && refuse(@() set(a, 'XTickMode', 'x')));
% L'étiquette suit sa graduation quand des graduations sortent des limites.
xticks(0:10);
xticklabels(string(('a':'k')'));
xlim([4 6]);
dessin = matlibre_svg();
assert(contains(dessin, '>e<') && ~contains(dessin, '>a<'));
xlim('auto');
assert(strcmp(a.XLimMode, 'auto'));
montrees = a.XLim;
a.XLimMode = 'manual';
assert(strcmp(a.XLimMode, 'manual') && isequal(a.XLim, montrees));
surf(peaks(5));
zticks([0 1]);
zticklabels({'bas', 'haut'});
assert(isequal(zticks, [0 1]) && contains(matlibre_svg(), '>haut<'));

%% ------------------------------------------------------ plusieurs objets
p = plot(magic(3));
[p.LineWidth] = deal(2);
assert(isequal([p.LineWidth], [2 2 2]) && isequal(size({p.Color}), [1 3]));
[p(2:3).LineWidth] = deal(4, 5);
assert(isequal([p.LineWidth], [2 4 5]));
% Une écriture à travers une poignée lue : la propriété qui la contient n'a
% pas changé, et Children n'a pas à être réécrit.
a = gca;
plot(1:3);
a.Children.LineWidth = 9;
assert(a.Children.LineWidth == 9);

%% ----------------------------------------------- stem : marqueur et tiges
h = stem(1:3, [1 2 3], 'r');
assert(strcmp(h.LineStyle, '-') && strcmp(h.Marker, 'o') && isequal(h.Color, [1 0 0]));
h = stem(1:3, '*');
assert(strcmp(h.LineStyle, '-') && strcmp(h.Marker, '*'));
h = stem(1:3, 'filled', 'g');
assert(strcmp(h.LineStyle, '-') && isequal(h.Color, [0 1 0]));
h = stem(1:3, ':d');
assert(strcmp(h.LineStyle, ':') && strcmp(h.Marker, 'd'));

%% --------------------------------------------------------------- copyobj
source = figure('Visible', 'off');
cible = figure('Visible', 'off');
la = axes(cible);
copies = {@() scatter(1:3, 1:3), @() bar(1:3), @() histogram(1:9), @() area(1:3), ...
          @() errorbar(1:3, 1:3), @() surf(magic(3)), @() patch([0 1 1], [0 0 1], 'r'), ...
          @() text(1, 1, 'a'), @() imagesc(magic(3)), @() fplot(@sin), @() contourSeul()};
for k = 1:numel(copies)
    figure(source);
    clf;
    h = copies{k}();
    c = copyobj(h, la);
    assert(strcmp(class(c), class(h)) && isequal(c.Parent, la) && isvalid(h));
    assert(numel(la.Children) == 1 && gcf().Number == source.Number);
    delete(c);
    assert(isempty(la.Children) && isvalid(h));
end
figure(source);
clf;
h = plot(magic(3), 'DeleteFcn', 'x = 1;');
c = copyobj(h, la);
assert(isequal(size(c), [3 1]) && isequal(c(2).YData, h(2).YData) && isempty(c(1).DeleteFcn));
c(2).LineWidth = 7;
assert(h(2).LineWidth ~= 7);
assert(strcmp(copyobj(h(1), la, "legacy").DeleteFcn, 'x = 1;'));
% Un objet et plusieurs parents : une copie dans chacun.
deux = [subplot(2, 1, 1), subplot(2, 1, 2)];
t = text(0, 0, 'm');
c = copyobj(t, deux);
assert(isequal(size(c), [2 1]) && isequal(c(1).Parent, deux(1)) && isequal(c(2).Parent, deux(2)));
% Une barre copiée deux fois donne deux barres, chacune seule dans son groupe.
clf;
a = axes;
b = bar(a, 1:3);
c = copyobj(b, [a a]);
c(1).BarWidth = 0.5;
assert(isequal(c(1).XEndPoints, 1:3) && c(2).BarWidth == b.BarWidth);
% « Children » met le dernier tracé en tête : les copies s'empilent comme les
% originaux, et les barres d'un groupe gardent leur rang.
clf;
a = subplot(2, 1, 1);
bar(a, magic(3));
hold(a, 'on');
plot(a, 1:3);
o = a.Children;
la = subplot(2, 1, 2);
c = copyobj(o, la);
assert(isequal(get(la, 'Children'), c));
c(3).BarWidth = 0.5;
o(3).BarWidth = 0.5;
for k = 2:4
    assert(isequal(c(k).YData, o(k).YData) && isequal(c(k).XEndPoints, o(k).XEndPoints));
end
% Un axe emporte ses tracés ; sa légende vient avec lui si on la donne.
clf;
plot(1:3, 'DisplayName', 'un');
a = gca;
title('t');
l = legend;
c = copyobj([a l], cible);
assert(isequal(c(1).Parent, cible) && strcmp(c(1).Title.String, 't'));
assert(strcmp(c(2).Type, 'legend') && isequal(c(1).Children.YData, 1:3));
c(1).Children.LineWidth = 4;
assert(a.Children.LineWidth ~= 4);
refus = {@() copyobj(a.Children, cible), @() copyobj(l, cible), @() copyobj([t t], la), ...
         @() copyobj(h, deux), @() copyobj(a, cible, 'x')};
for k = 1:numel(refus)
    assert(refuse(refus{k}), sprintf('copyobj accepte le cas %d', k));
end

%% -------------------------------- un refus ne change ni l'objet ni le dessin
objets = {@() contourSeul(), @() bar(1:3), @() histogram(1:9), @() surf(magic(3)), ...
          @() imagesc(magic(3)), @() errorbar(1:3, 1:3), @() scatter(1:3, 1:3)};
proprietes = {'XData', 'YData', 'ZData', 'CData', 'LevelList', 'BinEdges', 'BinWidth', ...
              'NumBins', 'LineWidth', 'LineStyle', 'FaceColor', 'FaceAlpha', 'SizeData', ...
              'YNegativeDelta', 'BarWidth', 'Visible'};
mauvais = {5, 'x', [], {1}, NaN, -1, struct('a', 1), 1i, [3 2 1]};
for k = 1:numel(objets)
    clf;
    h = objets{k}();
    for n = 1:numel(proprietes)
        for m = 1:numel(mauvais)
            avant = etat(h, proprietes);
            dessin = matlibre_svg();
            if refuse(@() set(h, proprietes{n}, mauvais{m}))
                assert(isequaln(etat(h, proprietes), avant) && strcmp(matlibre_svg(), dessin), ...
                       sprintf('%s.%s : refus %d', class(h), proprietes{n}, m));
            else
                clf;
                h = objets{k}();
            end
        end
    end
end
[~, c] = contour(peaks);
assert(refuse(@() set(c, 'ZData', 5)) && isequal(size(c.ZData), [49 49]));
c.LevelList = 1:3;
assert(isequal(c.LevelList, 1:3) && refuse(@() get(imagesc(magic(3)), 'ZData')));
% Des hauteurs que les doubles ne séparent pas : aucun niveau, mais une fin.
[~, c] = contour([1e16 1e16 + 2; 1e16 + 4 1e16]);
assert(isempty(c.LevelList));
close all;
% Le parent d'un texte est son axe ; ancestor, findobj et allchild s'en servent.
figure; t = title('x'); l = xlabel('y');
assert(isequal(t.Parent, gca) && isequal(l.Parent, gca) && isempty(t.Children));
assert(isequal(ancestor(t, 'figure'), gcf) && isequal(findobj(t), t));
hold on; plot(1:3); lgd = legend('a'); barre = colorbar;
assert(isempty(allchild(lgd)) && isempty(allchild(barre)));
assert(isequal(ancestor(barre.Label, 'figure'), gcf));
% Un objet sans XData ne gene pas les droites ajustees.
figure; histogram([1 2 2 3]); hold on; plot(1:10, 1:10, 'o'); droite = refline;
assert(max(abs(droite.YData - droite.XData)) < 1e-10);
% copyobj : une liste vide ; un refus ne laisse aucune copie ; un groupe copie
% avec autre chose reste un groupe.
assert(isempty(copyobj([], gca)) && isempty(copyobj(findobj(gca, 'Type', 'text'), gca)));
figure; a1 = axes; plot(a1, 1:3);
figure; a2 = axes; plot(a2, 1:3); lgd = legend(a2, 'q');
cible = figure;
for liste = {{a1, lgd}, {a1, a1}, {a1, a1.Children}}
    objets = [liste{1}{:}];
    assert(refuse(@() copyobj(objets, cible)) && isempty(cible.Children));
end
figure; a1 = axes; bar(a1, magic(3)); hold(a1, 'on'); plot(a1, 1:3);
figure; a2 = axes; c = copyobj(a1.Children, a2);
assert(numel(c) == 4 && numel(a2.Children) == 4);
source = findobj(a1, 'Type', 'bar'); copie = findobj(a2, 'Type', 'bar');
source(1).BarWidth = 0.5; copie(1).BarWidth = 0.5;
assert(isequal([source.XEndPoints], [copie.XEndPoints]) && all([copie.BarWidth] == 0.5));
close all

% Le fond d'un contour rempli suit ses traits quand Children change d'ordre, et
% les hauteurs que ShowText écrit se coupent à la boîte comme eux.
figure; axes; p = plot(1:4); hold on; [~, c] = contourf(magic(4));
avant = matlibre_svg();
set(gca, 'Children', [p; c]);
droit = matlibre_svg();
set(gca, 'Children', [c; p]);
assert(~isequal(droit, avant) && isequal(matlibre_svg(), avant));
% Dans les deux ordres, les cases du fond viennent avant les traits du contour ;
% seule la droite passe devant ou derrière.
for essai = {droit, 1; avant, 2}'
    traits = strfind(essai{1}, '<path');
    assert(sum(strfind(essai{1}, '<rect') < traits(essai{2})) >= 16);
end
figure; [~, c] = contour(peaks, 'ShowText', 'on'); xlim([10 20]);
dessin = matlibre_svg();
groupes = regexp(dessin, '<g clip-path.*?</g>', 'match');
assert(isscalar(groupes) && contains(groupes{1}, '<text'));
close all

function h = contourSeul()
    [~, h] = contour(magic(4));
end

function s = etat(h, noms)
    s = cell(size(noms));
    for k = 1:numel(noms)
        try
            s{k} = get(h, noms{k});
        catch
            s{k} = 'absente';
        end
    end
end

function r = refuse(f)
    r = false;
    try
        f();
    catch
        r = true;
    end
end
