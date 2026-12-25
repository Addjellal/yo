% Un tracé qui nomme son axe, en tête ou par 'Parent', y trace, et laisse
% intacts l'axe courant et la figure courante.
%
% Les pages de MathWorks de chaque fonction disent « plots into the axes
% specified by ax instead of into the current axes (gca) », et la page Line
% Properties que Parent est un Axes.
warning('off', 'all');
rng(1);
x = 1:5; y = [2 3 1 4 2];
[X, Y] = meshgrid(1:5);
Z = X.^2 + Y;
V = repmat(Z, 1, 1, 5);
f2 = @(x, y) x + y;
cas = {
    'plot', {x, y}; 'plot3', {x, y, x}; 'line', {x, y}; 'scatter', {x, y}
    'scatter3', {x, y, x}; 'bar', {y}; 'barh', {y}; 'bar3', {y}; 'bar3h', {y}
    'area', {y}; 'pie', {y}; 'pie3', {y}; 'stem', {x, y}; 'stem3', {x, y, x}
    'stairs', {x, y}; 'errorbar', {x, y, y / 10}; 'histogram', {y}
    'histogram2', {x, y}; 'polarplot', {x, y}; 'compass', {x, y}
    'feather', {x, y}; 'rose', {x}; 'quiver', {x, y, x, y}
    'quiver3', {x, y, x, y, x, y}; 'patch', {[0 1 1], [0 0 1], 'r'}
    'fill', {[0 1 1], [0 0 1], 'r'}; 'fill3', {[0 1 1], [0 0 1], [0 0 1], 'r'}
    'surf', {Z}; 'surfc', {Z}; 'surfl', {Z}; 'mesh', {Z}; 'meshc', {Z}
    'meshz', {Z}; 'waterfall', {Z}; 'ribbon', {Z}; 'contour', {Z}
    'contourf', {Z}; 'contour3', {Z}; 'pcolor', {Z}; 'image', {Z}
    'imagesc', {Z}; 'text', {1, 1, 'a'}; 'title', {'a'}; 'subtitle', {'a'}
    'semilogx', {x, y}; 'semilogy', {x, y}; 'loglog', {x, y}
    'fplot', {@sin}; 'fplot', {@sin, @cos}; 'fsurf', {f2}; 'fmesh', {f2}
    'fcontour', {f2}; 'fimplicit', {f2}; 'fplot3', {@sin, @cos, @(t) t}
    'ezplot', {'x^2'}; 'ezsurf', {f2}; 'ezmesh', {f2}; 'ezcontour', {f2}
    'xline', {2}; 'yline', {2}; 'rectangle', {}; 'comet', {x, y}
    'comet3', {x, y, x}; 'plotyy', {x, y, x, y}; 'boxchart', {y'}
    'swarmchart', {x, y}; 'bubblechart', {x, y, x}; 'slice', {V, 2, 2, 2}
    'pareto', {y}; 'geoplot', {x, y}; 'animatedline', {}; 'light', {}
    'plotmatrix', {[x' y']}};
% Ce que chacune laisse dans une figure à elle, comparé à ce qu'elle laisse
% dans un axe nommé quand un autre est courant.
for k = 1:size(cas, 1)
    [nom, arguments_] = cas{k, :};
    seule = figure;
    evalc('feval(nom, arguments_{:})');
    attendu = [numel(findall(gca, '-depth', 1)), numel(findall(seule, 'type', 'axes'))];
    for forme = 1:2
        cible = figure; a = axes; autre = figure; b = axes; plot(b, 1:2);
        if forme == 1
            evalc('feval(nom, a, arguments_{:})');
        elseif any(strcmp(nom, {'title', 'subtitle', 'plotyy', 'comet', 'comet3', ...
                                'plotmatrix', 'fplot3'}))
            close([cible autre]);
            continue;                % sans paire nom-valeur sur leur page
        else
            evalc('feval(nom, arguments_{:}, ''Parent'', a)');
        end
        assert(isequal(gcf, autre) && isequal(gca, b), '%s : l''axe courant a change', nom);
        assert(numel(b.Children) == 1, '%s : trace dans le mauvais axe', nom);
        obtenu = [numel(findall(a, '-depth', 1)), numel(findall(cible, 'type', 'axes'))];
        assert(isequal(obtenu, attendu), '%s : %s au lieu de %s', nom, mat2str(obtenu), ...
               mat2str(attendu));
        close([cible autre]);
    end
    close(seule);
end

% La paire peut se trouver n'importe où, sans regard à la casse ; un texte
% qui se trouve dire « parent » n'en est pas une.
figure; a = axes; figure; b = axes;
h = line('parent', a, 'XData', [1 2], 'YData', [3 4]);
assert(isequal(h.Parent, a) && isequal(h.YData, [3 4]) && isempty(b.Children));
h = plot(1:3, 'PARENT', a, 'LineWidth', 3);
assert(isequal(h.Parent, a) && h.LineWidth == 3 && isempty(b.Children));
h = text(1, 1, 'Parent');
assert(isequal(h.Parent, b) && strcmp(h.String, 'Parent'));
h = trisurf([1 2 3], [0 1 1], [0 0 1], [0 0 1], 'Parent', a);
assert(isequal(h.Parent, a) && isequal(gca, b));
imshow(Z / 30, 'Parent', a);
assert(numel(a.Children) == 1 && numel(b.Children) == 1 && isequal(gca, b));
% TRISURF n'a pas de forme trisurf(ax, ...) : sa page n'en donne pas.
refusee = false;
try, trisurf(a, [1 2 3], [0 1 1], [0 0 1], [0 0 1]); catch, refusee = true; end
assert(refusee);
% Un axe effacé se dit ; l'axe courant ne bouge pas.
delete(a);
try, barh(a, y); refusee = false; catch e, refusee = contains(e.message, 'deleted'); end
assert(refusee && isequal(gca, b) && numel(b.Children) == 1);
% Une erreur dans le tracé rend aussi l'axe courant.
figure; a = axes; f = figure; b = axes;
try, errorbar(a); refusee = false; catch, refusee = true; end
assert(refusee && isequal(gcf, f) && isequal(gca, b));
close all;

% Le conteneur de heatmap, wordcloud et stackedplot : une figure.
f = figure; autre = figure; b = axes;
heatmap(f, Z);
assert(~isempty(f.CurrentAxes) && isempty(b.Children) && isequal(gcf, autre));
f = figure; figure(autre);
wordcloud(f, {'un', 'deux'}, [1 2]);
assert(~isempty(f.CurrentAxes) && isempty(b.Children) && isequal(gcf, autre));
f = figure; figure(autre);
stackedplot(f, [x' y']);
assert(numel(findall(f, 'type', 'axes')) == 2 && isempty(b.Children) && isequal(gca, b));
close all;

% plotmatrix : les cinq sorties, le cadre invisible, courant après coup.
D = [x' y' (y + x)'];
f = figure;
[S, AX, grand, H, HAx] = plotmatrix(D, 'r+');
assert(isequal(size(S), [3 3]) && isequal(size(AX), [3 3]));
assert(numel(H) == 3 && numel(HAx) == 3 && strcmp(HAx(2).Visible, 'off'));
assert(isequal(gca, grand) && strcmp(grand.Visible, 'off'));
assert(isequal(S(3, 1).XData(:), D(:, 1)) && isequal(S(3, 1).YData(:), D(:, 3)));
assert(strcmp(S(1, 2).Marker, '+') && isequal(AX(3, 1).XLim, AX(2, 1).XLim));
% Un second tableau dans le même cadre remplace le premier.
[S, AX, encore, H, HAx] = plotmatrix(D(:, 1:2), D);
assert(isequal(encore, grand) && isequal(size(AX), [3 2]) && isempty(H) && isempty(HAx));
assert(numel(findall(f, 'type', 'axes')) == 7);
assert(isequal(S(3, 2).XData(:), D(:, 2)) && isequal(S(3, 2).YData(:), D(:, 3)));
close all;

% alpha règle l'opacité (page alpha : « clear » vaut 0, « opaque » 1).
figure; a = axes; s = surf(a, Z); hold on; p = patch([0 1 1], [0 0 1], 'r');
figure; b = axes; t = surf(b, Z);
alpha(a, 0.5);
assert(s.FaceAlpha == 0.5 && p.FaceAlpha == 0.5 && t.FaceAlpha == 1);
alpha([s; p], 'clear');
assert(s.FaceAlpha == 0 && p.FaceAlpha == 0);
alpha(s, 'opaque');
assert(s.FaceAlpha == 1 && p.FaceAlpha == 0);
alpha 0.25
assert(t.FaceAlpha == 0.25 && s.FaceAlpha == 1);
close all;

% Visible d'un axe, axis(0) et axis(false) (page axis, R2024a).
figure; a = axes; plot(a, 1:3);
assert(strcmp(a.Visible, 'on'));
axis off
assert(strcmp(a.Visible, 'off') && numel(a.Children) == 1);
a.Visible = 'on';
axis(0); assert(strcmp(a.Visible, 'off'));
axis(true); assert(strcmp(a.Visible, 'on'));
axis(false); assert(strcmp(a.Visible, 'off'));
b = axes('Position', [0.5 0.5 0.3 0.3], 'Visible', 'off');
assert(strcmp(b.Visible, 'off'));
% CurrentAxes d'une figure s'écrit.
set(gcf, 'CurrentAxes', a);
assert(isequal(gca, a));
refusee = false;
f = figure; g = axes;
try, f.CurrentAxes = a; catch, refusee = true; end
assert(refusee && isequal(gca, g));
close all;

% Une poignée tirée d'un tableau qui en mêle de sortes différentes redevient
% ce qu'elle était : « plot(ax(1), ...) » prenait l'axe pour une donnée.
figure; A = gobjects(1, 3);
A(1) = axes; A(2) = axes('Position', [0.5 0.5 0.4 0.4]);
h = plot(A(1), 1:3, 1:3);
assert(isscalar(h) && isequal(h.Parent, A(1)));
A(3) = h;
assert(strcmp(class(A), 'matlab.graphics.Graphics'));
assert(strcmp(class(A(1:2)), 'matlab.graphics.axis.Axes'));
classes = {};
for h = A
    classes{end + 1} = class(h);                 %#ok<SAGROW>
    if isa(h, 'matlab.graphics.axis.Axes'), assert(isscalar(plot(h, 1:3, 1:3))); end
end
assert(isequal(classes, {'matlab.graphics.axis.Axes', 'matlab.graphics.axis.Axes', ...
                         'matlab.graphics.chart.primitive.Line'}));
% isprop interroge un objet graphique, élément par élément.
s = surf(Z);
assert(isprop(s, 'FaceAlpha') && ~isprop(s, 'Truc') && isprop(gcf, 'Name'));
assert(isequal(isprop([gca; s], 'XLim'), [true; false]));
close all;

% line, d'après sa page : ses données peuvent venir par nom (« XData » se
% traçait lettre à lettre), une matrice donne une courbe par colonne, et
% seul il va de (0,0) à (1,1). Il n'efface ni ne remet rien à zéro.
figure; plot(1:3); title('garde');
h = line;
assert(isequal(h.XData, [0 1]) && isequal(h.YData, [0 1]));
h = line('XData', [1 2 3], 'YData', [4 5 6], 'Color', 'r', 'Marker', 'o');
assert(isequal(h.XData, [1 2 3]) && isequal(h.YData, [4 5 6]) && strcmp(h.Marker, 'o'));
h = line('YData', [4 5 6]);
assert(isequal(h.XData, [1 2 3]));
h = line([1 2 3], [1 2; 3 4; 5 6], 'LineWidth', 2);
assert(numel(h) == 2 && isequal(h(2).YData, [2 4 6]) && h(1).LineWidth == 2);
h = line([1 2], [3 4], [5 6]);
assert(isequal(h.ZData, [5 6]));
ax = gca;
assert(numel(ax.Children) == 7 && strcmp(ax.Title.String, 'garde'));
for mauvais = {{1}, {1:3, 1:2}, {1:2, 1:2, 1:3}, {1:2, 1:2, 'Color'}, {1:2, 1:2, 'Truc', 3}}
    refusee = false;
    try, line(mauvais{1}{:}); catch, refusee = true; end
    assert(refusee && numel(ax.Children) == 7);
end
close all;
warning('on', 'all');
disp('axe vise : ok');
