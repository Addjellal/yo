% test_axes_lies.m — colororder, animatedline, linkaxes, linkprop, lines.
% Les attendus viennent des pages de MathWorks du meme nom, et de
% « AnimatedLine Properties » et « Axes Properties ».
disp('--- axes lies ---');
close all

%% ---------------------------------------------------------------- lines
assert(isequal(size(lines), [256 3]), 'sans figure, 256 couleurs');
c = lines(9);
assert(isequal(c(8:9, :), c(1:2, :)) && isequal(c(1, :), [0 0.4470 0.7410]));
assert(isempty(lines(0)) && size(lines(0), 2) == 3);
figure; colormap(gray(12));
assert(size(lines, 1) == 12, 'autant que la palette de la figure');
close

%% ----------------------------------------------------------- colororder
C = colororder;
assert(isequal(C, lines(7)) && ~isempty(get(groot, 'CurrentFigure')), 'cree une figure');
h = plot(1:3, magic(3));
assert(max(abs(h(2).Color - C(2, :))) < 1/255);
% « Change Colors After Plotting » : les courbes deja tracees changent.
nouvelles = [0.83 0.14 0.14; 1.00 0.54 0.00; 0.47 0.25 0.80];
colororder(nouvelles);
assert(isequal(colororder, nouvelles) && isequal(get(gca, 'ColorOrder'), nouvelles));
assert(max(abs(h(3).Color - nouvelles(3, :))) < 1/255);
% L'ordre de la figure survit a un trace ; il reprend au debut.
h = plot(1:3, [1 1 1; 2 2 2; 3 3 3; 4 4 4]');
assert(max(abs(h(4).Color - nouvelles(1, :))) < 1/255, 'le cycle recommence');
% Une couleur donnee au trace ne consomme pas de rang.
clf; colororder(["red" "#00FF00" "b"]);
plot(1:3, 'k'); hold on; h = plot(3:-1:1); hold off
assert(isequal(h.Color, [1 0 0]) && h.SeriesIndex == 1);
% Une couleur donnee ne suit plus l'ordre.
h.Color = 'k';
colororder({'yellow', 'm'});
assert(isequal(h.Color, [0 0 0]) && isequal(colororder, [1 1 0; 1 0 1]));
% Sur un axe seul : les autres gardent le leur, et sans « hold on » le
% trace suivant revient a l'ordre de la figure.
clf; a1 = subplot(2, 1, 1); a2 = subplot(2, 1, 2);
colororder(a1, [0 1 0]);
assert(isequal(colororder(a1), [0 1 0]) && isequal(colororder(a2), [1 1 0; 1 0 1]));
h = plot(a1, 1:3);
assert(isequal(h.Color, [1 1 0]));
hold(a1, 'on'); a1.ColorOrder = [0 1 0; 0 0 1]; h = plot(a1, 3:-1:1);
assert(isequal(h.Color, [0 0 1]) && a1.NextSeriesIndex == 3 && a1.ColorOrderIndex == 1);
% Avec yyaxis, la gauche prend la premiere couleur, la droite la seconde.
clf; colororder({'b', 'm'});
yyaxis left; g = plot(1:3); yyaxis right; d = plot(3:-1:1);
assert(isequal(g.Color, [0 0 1]) && isequal(d.Color, [1 0 1]));
svg = matlibre_svg(gcf);
assert(contains(svg, '#FF00FF') || contains(svg, '#ff00ff'), 'l''axe de droite aussi');
close
% ColorOrderIndex : la prochaine couleur ; les traces gardent la leur.
figure; h1 = plot(1:3); hold on; ax = gca; ax.ColorOrderIndex = 1; h2 = plot(3:-1:1);
assert(isequal(h1.Color, h2.Color) && ax.ColorOrderIndex == 2 && ax.NextSeriesIndex == 0);
avant = h1.Color; ax.ColorOrder = [0 0 0]; assert(isequal(h1.Color, avant));
close
assert(isequal(size(orderedcolors("reef")), [6 3]) && isequal(orderedcolors("gem"), lines(7)));
refuse(@() colororder([0 0 2]), 'RGB');
refuse(@() colororder("sail"), 'not available');
refuse(@() colororder("bleu"), 'Invalid color name');
close all
disp('colororder : ok');

%% ---------------------------------------------------------- animatedline
h = animatedline;
assert(strcmp(class(h), 'matlab.graphics.animation.AnimatedLine'));
assert(strcmp(h.Type, 'animatedline') && h.MaximumNumPoints == 1000000);
assert(h.LineWidth == 0.5 && strcmp(h.LineStyle, '-') && strcmp(h.Marker, 'none'));
assert(h.MarkerSize == 6 && strcmp(h.MarkerFaceColor, 'none') && h.SeriesIndex == 1);
[x, y, z] = getpoints(h);
assert(isempty(x) && isempty(y) && isempty(z));
addpoints(h, 1:5, (1:5).^2);
addpoints(h, 6, 36);
[x, y, z] = getpoints(h);
assert(isequal(x, 1:6) && isequal(y, (1:6).^2) && isequal(z, zeros(1, 6)));
assert(isequal(xlim, [1 6]), 'l''axe suit les points');
clearpoints(h);
assert(isempty(getpoints(h)) && isgraphics(h));
close
h = animatedline(1:10, 1:10, 'Color', 'r', 'LineWidth', 3, MaximumNumPoints = 4);
assert(isequal(getpoints(h), 7:10) && isequal(h.Color, [1 0 0]) && h.LineWidth == 3);
addpoints(h, 11, 0);
[x, y] = getpoints(h);
assert(isequal(x, 8:11) && isequal(y, [8 9 10 0]), 'les plus vieux points tombent');
% Un trace n'est pas efface par une ligne animee, et l'axe la compte.
plot(1:3); h = animatedline(gca, [0 1], [0 1], [2 3]); addpoints(h, 2, 2);
[~, ~, z] = getpoints(h);
assert(isequal(z, [2 3 0]) && numel(get(gca, 'Children')) == 2);
enfants = get(gca, 'Children');
assert(strcmp(class(enfants(1)), 'matlab.graphics.animation.AnimatedLine'));
assert(isequal(findobj(gca, 'Type', 'animatedline'), h));
refuse(@() addpoints(h, 1:2, 1), 'same length');
refuse(@() set(h, 'XData', 1), 'XData');
refuse(@() animatedline(1), 'Invalid');
delete(h);
refuse(@() addpoints(h, 1, 1), 'deleted');
texte = evalc('h = animatedline');
assert(contains(texte, 'AnimatedLine with properties') && contains(texte, 'MaximumNumPoints'));
close all
disp('animatedline : ok');

%% -------------------------------------------------------------- linkaxes
ax1 = subplot(3, 1, 1); plot(0:4, rand(1, 5));
ax2 = subplot(3, 1, 2); plot(2:9, 2 * rand(1, 8));
ax3 = subplot(3, 1, 3); plot(-3:0, -rand(1, 4));
bornes = [min([ax1.YLim(1) ax2.YLim(1) ax3.YLim(1)]), max([ax1.YLim(2) ax2.YLim(2) ax3.YLim(2)])];
linkaxes([ax1 ax2 ax3]);
assert(ax1.XLim(1) <= -3 && ax1.XLim(2) >= 9 && isequal(ax1.XLim, ax2.XLim, ax3.XLim));
assert(isequal(ax1.YLim, ax2.YLim, ax3.YLim, bornes), 'les bornes contiennent celles de tous');
ax1.XLim = [0 4.5];
assert(isequal(ax2.XLim, [0 4.5]) && isequal(ax3.XLim, [0 4.5]), 'ecriture au point');
set(ax2, 'XLim', [1 2]);
assert(isequal(ax1.XLim, [1 2]), 'set');
axes(ax3); xlim([3 5]); assert(isequal(ax1.XLim, [3 5]), 'xlim');
axis([0 1 0 2]); assert(isequal(ax1.YLim, [0 2]) && isequal(ax2.XLim, [0 1]), 'axis');
linkaxes([ax1 ax2], 'off');
ax1.XLim = [7 8];
assert(isequal(ax2.XLim, [0 1]) && isequal(ax3.XLim, [0 1]));
% Une seule dimension, et des liens qui se suivent (R2026a).
linkaxes([ax1 ax2], 'x'); linkaxes([ax2 ax3], 'x');
ax1.XLim = [0 15]; ax1.YLim = [5 6];
assert(isequal(ax3.XLim, [0 15]) && isequal(ax2.YLim, [0 2]));
% « xy » puis « x » sur les memes axes : y reste lie (R2026a).
linkaxes([ax2 ax3], 'xy'); linkaxes([ax3 ax2], 'x');
ax3.YLim = [-4 4]; assert(isequal(ax2.YLim, [-4 4]));
ax3.XLim = [0 15];
delete(ax2); ax1.XLim = [2 3]; assert(isequal(ax3.XLim, [0 15]), 'un axe efface rompt le lien');
refuse(@() linkaxes([ax1 ax3], 'w'), 'Dimension');
refuse(@() linkaxes(3), 'graphics');
close all
disp('linkaxes : ok');

%% -------------------------------------------------------------- linkprop
h = plot(1:3, magic(3));
h(1).LineWidth = 2;
lien = linkprop(h(1:2), 'LineWidth');
assert(h(2).LineWidth == 2, 'le premier objet donne sa valeur');
h(2).LineWidth = 4;
assert(h(1).LineWidth == 4 && h(3).LineWidth == 1.5);
addtarget(lien, h(3)); assert(h(3).LineWidth == 4);
addprop(lien, 'Marker'); set(h(3), 'Marker', 'o'); assert(strcmp(h(1).Marker, 'o'));
removetarget(lien, h(1)); h(1).LineWidth = 1; assert(h(2).LineWidth == 4);
removeprop(lien, 'Marker'); h(2).Marker = 'x'; assert(strcmp(h(3).Marker, 'o'));
% Le lien dure autant que l'objet.
clear lien
h(2).LineWidth = 7; assert(h(3).LineWidth == 4, 'le lien est rompu avec son objet');
% La vue de deux axes, comme dans l'exemple de la page.
clf; a1 = subplot(1, 2, 1); surf(peaks(5)); a2 = subplot(1, 2, 2); surf(peaks(6));
lien = linkprop([a1, a2], {'View', 'CLim'});
view(a1, 10, 20); assert(isequal(a2.View, [10 20]));
clim(a2, [-1 1]); assert(isequal(a1.CLim, [-1 1]));
refuse(@() linkprop([a1 a2], 'LineWidth'), 'LineWidth');
close all
disp('linkprop : ok');
disp('axes lies : toutes les verifications passent');

function refuse(f, morceau)
    try
        f();
    catch e
        assert(contains(e.message, morceau), e.message);
        return
    end
    error('une erreur etait attendue : %s', func2str(f));
end
