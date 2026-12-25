% Un tracé sans « hold on » remet l'axe à neuf, comme le disent les pages :
% hold, « new plots added to the axes clear existing plots and reset all axes
% properties » ; newplot, 'replace' fait ce que fait « cla reset », qui garde
% Position et Units ; cla, qui n'efface que les tracés.
warning('off', 'all');
rng(1);
x = 1:5; y = [2 3 1 4 2];
[X, Y] = meshgrid(1:5);
Z = X.^2 + Y;
V = repmat(Z, 1, 1, 5);
f2 = @(x, y) x + y;
cas = {
    'plot', {x, y}; 'plot3', {x, y, x}; 'scatter', {x, y}
    'scatter3', {x, y, x}; 'bar', {y}; 'barh', {y}; 'bar3', {y}; 'bar3h', {y}
    'area', {y}; 'pie', {y}; 'pie3', {y}; 'stem', {x, y}; 'stem3', {x, y, x}
    'stairs', {x, y}; 'errorbar', {x, y, y / 10}; 'histogram', {y}
    'histogram2', {x, y}; 'polarplot', {x, y}; 'compass', {x, y}
    'feather', {x, y}; 'rose', {x}; 'quiver', {x, y, x, y}
    'quiver3', {x, y, x, y, x, y}
    'fill', {[0 1 1], [0 0 1], 'r'}; 'fill3', {[0 1 1], [0 0 1], [0 0 1], 'r'}
    'surf', {Z}; 'surfc', {Z}; 'surfl', {Z}; 'mesh', {Z}; 'meshc', {Z}
    'meshz', {Z}; 'waterfall', {Z}; 'ribbon', {Z}; 'contour', {Z}
    'contourf', {Z}; 'contour3', {Z}; 'pcolor', {Z}; 'image', {Z}
    'imagesc', {Z}; 'semilogx', {x, y}; 'semilogy', {x, y}; 'loglog', {x, y}
    'fplot', {@sin}; 'fplot', {@sin, @cos}; 'fsurf', {f2}; 'fmesh', {f2}
    'fcontour', {f2}; 'fimplicit', {f2}; 'fplot3', {@sin, @cos, @(t) t}
    'ezplot', {'x^2'}; 'ezsurf', {f2}; 'ezmesh', {f2}; 'ezcontour', {f2}
    'comet', {x, y}
    'comet3', {x, y, x}; 'plotyy', {x, y, x, y}; 'boxchart', {y'}
    'swarmchart', {x, y}; 'bubblechart', {x, y, x}; 'slice', {V, 2, 2, 2}
    'pareto', {y}; 'geoplot', {x, y};'plotmatrix', {[x' y']}};
bas = {'line', {x, y}; 'text', {1, 1, 'a'}; 'patch', {[0 1 1], [0 0 1], 'r'}
       'rectangle', {}; 'xline', {2}; 'yline', {2}; 'animatedline', {}; 'light', {}};
for k = 1:size(cas, 1)
    [nom, arguments_] = cas{k, :};
    % geoplot nomme ses axes, plotmatrix prend l'axe entier pour ses cases.
    for tenu = [false, ~any(strcmp(nom, {'geoplot', 'plotmatrix'}))]
        figure; a = gca; plot(a, 1:7); h = xlabel('garde'); a.FontSize = 17;
        if tenu, hold on; end
        evalc('feval(nom, arguments_{:})');
        assert(strcmp(a.XLabel.String, 'garde') == tenu, '%s, hold %d : l''etiquette', nom, tenu);
        assert((a.FontSize == 17) == tenu, '%s, hold %d : la police', nom, tenu);
        courbes = findall(a, 'type', 'line');
        reste = false;
        for h = reshape(courbes, 1, [])
            reste = reste || isequal(h.YData, 1:7);
        end
        assert(reste == tenu, '%s, hold %d : la courbe d''avant', nom, tenu);
        close;
    end
end
% Les fonctions de bas niveau ajoutent à l'axe et ne touchent à rien d'autre.
for k = 1:size(bas, 1)
    [nom, arguments_] = bas{k, :};
    figure; a = gca; plot(1:7); xlabel('garde'); a.FontSize = 17;
    evalc('feval(nom, arguments_{:})');
    assert(strcmp(a.XLabel.String, 'garde') && a.FontSize == 17, nom);
    assert(isequal(findall(a, 'YData', 1:7).YData, 1:7), nom);
    close;
end

% Tous les réglages reviennent au défaut ; Position et Units restent.
figure; ax = axes('Units', 'pixels', 'Position', [50 60 200 100]);
place = ax.Position;
neuf = struct('XLim', ax.XLim, 'XGrid', ax.XGrid, 'YDir', ax.YDir, 'Visible', ax.Visible);
premiere = plot(1:3);
title('t'); ylabel('y'); xlim([0 9]); xticks([1 2]); xticklabels({'a', 'b'}); grid on;
axis off; axis ij; colormap(ax, gray); colorbar; legend('a'); ax.YScale = 'log'; ax.UserData = 4;
h = plot(4:6);
assert(isempty(ax.Title.String) && isempty(ax.YLabel.String) && isempty(ax.UserData));
assert(isequal(ax.XLim, [1 3]) && strcmp(xlim('mode'), 'auto') && strcmp(ax.YScale, 'linear'));
assert(strcmp(ax.XGrid, neuf.XGrid) && strcmp(ax.YDir, neuf.YDir) && strcmp(ax.Visible, 'on'));
assert(isempty(strfind(matlibre_svg(), '>a<')));
assert(isequal(ax.Position, place) && strcmp(ax.Units, 'pixels'));
assert(isequal(h.YData, 4:6) && ~isvalid(premiere) && numel(ax.Children) == 1);

% NextPlot de l'axe : 'add' et 'replace' suivent hold ; 'replacechildren'
% garde les réglages, et une fonction de toolbox le laisse comme elle le trouve.
assert(strcmp(ax.NextPlot, 'replace'));
hold on;  assert(strcmp(ax.NextPlot, 'add') && ishold);
hold off; assert(strcmp(ax.NextPlot, 'replace') && ~ishold);
ax.NextPlot = 'ReplaceChildren';
assert(strcmp(ax.NextPlot, 'replacechildren') && ~ishold);
title('garde'); xlim([0 7]); set(ax, 'YScale', 'log');
plot(1:3);
quiver(1, 1, 1, 1);
assert(strcmp(ax.Title.String, 'garde') && isequal(ax.XLim, [0 7]) && strcmp(ax.YScale, 'log'));
assert(strcmp(ax.NextPlot, 'replacechildren') && isempty(findall(ax, 'YData', 1:3)));
h = plot(1:3);
assert(max(abs(h.Color - [0 0.447 0.741])) < 0.002);       % la première couleur
ax.NextPlot = 'add';
assert(ishold);
refusee = false;
try, ax.NextPlot = 'truc'; catch, refusee = true; end
assert(refusee && strcmp(ax.NextPlot, 'add'));

% cla garde les réglages, le titre et hold ; « cla reset » les rend.
cla;
assert(isempty(ax.Children) && strcmp(ax.Title.String, 'garde') && ishold);
assert(isequal(ax.XLim, [0 7]));
cla(ax, 'reset');
assert(isempty(ax.Title.String) && strcmp(xlim('mode'), 'auto') && ~ishold);
assert(isequal(ax.Position, place));
refusee = false;
try, cla('truc'); catch, refusee = true; end
assert(refusee);

% Deux ordonnées : cla et un tracé ne touchent que le côté actif ; « cla
% reset » vide les deux et retire l'axe de droite (page yyaxis).
figure; ax = axes;
yyaxis left;  plot(1:3); ylim([0 9]); ylabel('gauche');
yyaxis right; plot(4:6); ylim([0 20]); ylabel('droite');
plot(7:9);
assert(isempty(ax.YLabel.String) && isequal(ylim, [7 9]));
yyaxis left;
assert(isequal(ylim, [0 9]) && strcmp(ax.YLabel.String, 'gauche'));
assert(~isempty(findall(ax, 'YData', 1:3)));
cla;
assert(isempty(findall(ax, 'YData', 1:3)) && ~isempty(findall(ax, 'YData', 7:9)));
cla reset;
assert(isempty(findall(ax, 'YData', 7:9)));

% NextPlot de la figure se lit d'abord (page newplot).
f = figure; assert(strcmp(f.NextPlot, 'add'));
subplot(1, 2, 1); plot(1:3); subplot(1, 2, 2); plot(1:3);
f.NextPlot = 'replacechildren'; f.Name = 'garde';
plot(4:6);
assert(numel(findall(f, 'type', 'axes')) == 1 && strcmp(f.NextPlot, 'add'));
f.NextPlot = 'replace';
plot(4:6);
assert(numel(findall(f, 'type', 'axes')) == 1 && isempty(f.Name) && strcmp(f.NextPlot, 'add'));
f.NextPlot = 'new';
plot(1:3);
assert(~isequal(gcf, f) && strcmp(f.NextPlot, 'new'));
plot(findall(f, 'type', 'axes'), 1:4);           % un axe nommé, lui, est repris
assert(~isempty(findall(f, 'YData', 1:4)));

% newplot, pour une fonction de tracé écrite avec line.
figure; ax = axes; plot(1:3); title('t');
assert(isequal(newplot, ax) && isempty(ax.Children) && isempty(ax.Title.String));
line(1:2, 1:2); hold on;
newplot;
assert(numel(ax.Children) == 1);
figure; autre = axes;
hold(ax, 'off');
assert(isequal(newplot(ax), ax) && isempty(ax.Children) && isequal(gca, autre));

% Un uiaxes naît en 'replacechildren' (page uiaxes) ; « cla reset » le passe
% en 'replace'.
f = uifigure('Visible', 'off'); u = uiaxes(f);
assert(strcmp(u.NextPlot, 'replacechildren'));
title(u, 'garde'); plot(u, 1:3); plot(u, 4:6);
assert(strcmp(u.Title.String, 'garde') && numel(u.Children) == 1);
cla(u, 'reset');
assert(strcmp(u.NextPlot, 'replace') && isempty(u.Title.String));
delete(f);
close all;
warning('on', 'all');
