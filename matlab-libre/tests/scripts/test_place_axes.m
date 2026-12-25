% La place d'un axe : Position, OuterPosition, TightInset, PositionConstraint,
% subplot, et les axes d'un panneau (pages Axes Properties, « Control Axes
% Layout », subplot, axes et Panel Properties).

pres = @(a, b) max(abs(a(:) - b(:))) < 1e-9;

% ------------------------------------------------- les valeurs d'office
close all;
f = figure('Position', [0 0 800 600]);
ax = axes;
assert(pres(ax.Position, [0.13 0.11 0.775 0.815]));
assert(pres(ax.InnerPosition, ax.Position));
assert(isequal(ax.OuterPosition, [0 0 1 1]));
assert(strcmp(ax.PositionConstraint, 'outerposition'));
assert(numel(ax.TightInset) == 4 && all(ax.TightInset > 0));

% Un titre et des étiquettes élargissent ce que prennent les textes.
avant = ax.TightInset;
title(ax, 'Titre'); xlabel(ax, 'x'); ylabel(ax, 'y');
apres = ax.TightInset;
assert(apres(1) > avant(1) && apres(2) > avant(2) && apres(4) > avant(4));
assert(pres(ax.Position, [0.13 0.11 0.775 0.815]));   % il y a la place

% TightInset ne s'écrit pas.
refus = false;
try
    ax.TightInset = [0 0 0 0];
catch err
    refus = ~isempty(err.identifier);
end
assert(refus);

% ------------------------------------------------- écrire l'une ou l'autre
ax.Position = [0.2 0.3 0.5 0.4];
assert(pres(ax.Position, [0.2 0.3 0.5 0.4]));
assert(strcmp(ax.PositionConstraint, 'innerposition'));
dehors = ax.OuterPosition;
assert(dehors(1) < 0.2 && dehors(2) < 0.3);
assert(dehors(1) + dehors(3) > 0.7 && dehors(2) + dehors(4) > 0.7);

ax.OuterPosition = [0 0.5 0.5 0.5];
assert(pres(ax.OuterPosition, [0 0.5 0.5 0.5]));
assert(strcmp(ax.PositionConstraint, 'outerposition'));
dedans = ax.Position;
assert(dedans(1) > 0 && dedans(2) > 0.5);
assert(dedans(1) + dedans(3) < 0.5 && dedans(2) + dedans(4) < 1);

% « 'outerposition' : Preserve the OuterPosition value » : une barre de
% couleurs prend sur la boîte. « 'innerposition' » : la boîte ne bouge pas.
clf;
ax = axes('OuterPosition', [0 0 1 1]);
imagesc(ax, magic(4));
large = ax.Position;
colorbar(ax);
serree = ax.Position;
assert(isequal(ax.OuterPosition, [0 0 1 1]));
assert(serree(3) < large(3) - 0.02);
clf;
ax = axes('Position', [0.1 0.1 0.8 0.8]);
imagesc(ax, magic(4));
colorbar(ax);
assert(pres(ax.Position, [0.1 0.1 0.8 0.8]));
% Changer la seule contrainte ne déplace rien ; c'est ensuite la boîte qui
% prend la place que la barre laisse.
dehors = ax.OuterPosition;
ax.PositionConstraint = 'outerposition';
assert(pres(ax.Position, [0.1 0.1 0.8 0.8]) && pres(ax.OuterPosition, dehors));
colorbar(ax, 'off');
assert(ax.Position(3) > 0.82 && pres(ax.OuterPosition, dehors));

% Dans une petite figure, les textes ne sortent pas : la boîte se serre.
petite = figure('Position', [0 0 200 150]);
ax = axes;
plot(ax, 1:10); title(ax, 'T'); xlabel(ax, 'x'); ylabel(ax, 'y');
p = ax.Position; t = ax.TightInset;
assert(p(1) - t(1) > -0.02 && p(2) - t(2) > -0.02);
assert(p(2) + p(4) + t(4) < 1.02);
close(petite);

% Une autre unité : la même place, comptée autrement.
figure(f); clf;
ax = axes('Position', [0.25 0.25 0.5 0.5]);
ax.Units = 'pixels';
assert(max(abs(ax.Position - [200 150 400 300])) < 1e-6);
f.Position(3:4) = [1000 600];     % en pixels, l'axe reste où il est
assert(max(abs(ax.Position - [200 150 400 300])) < 1e-6);
ax.Units = 'normalized';
assert(pres(ax.Position, [0.2 0.25 0.4 0.5]));
f.Position(3:4) = [800 600];

% ------------------------------------------------- subplot
clf;
bas = subplot(2, 1, 2);
assert(max(abs(bas.Position - [0.13 0.11 0.775 0.3412])) < 1e-4);
haut = subplot(2, 1, 1);
assert(pres(haut.Position([1 3 4]), bas.Position([1 3 4])));
assert(numel(f.Children) == 2);
% « If axes exist in the specified position, then this command makes the
% axes the current axes. »
assert(isequal(subplot(2, 1, 2), bas) && isequal(gca, bas));
% « The subplot function deletes existing axes that overlap new axes. »
coin = subplot(2, 2, 1);
assert(~isvalid(haut) && isvalid(bas) && isequal(gca, coin));
% Le tour d'une grille : les colonnes et les lignes s'alignent.
clf;
places = zeros(6, 4);
for k = 1:6
    s = subplot(2, 3, k);
    places(k, :) = s.Position;
end
assert(pres(places(1:3, 2), places(1, 2) * ones(3, 1)));
assert(pres(places([1 4], 1), places(1, 1) * ones(2, 1)));
assert(pres(places(1, 1), 0.13) && pres(places(4, 2), 0.11));
assert(pres(places(3, 1) + places(3, 3), 0.905));
assert(pres(places(3, 2) + places(3, 4), 0.925));
% Plusieurs cases : de la première à la dernière.
clf;
s = subplot(2, 3, [2 6]);
assert(pres(s.Position(2), 0.11) && pres(s.Position(1) + s.Position(3), 0.905));
assert(pres(s.Position(1), places(2, 1)));

% 'replace' « deletes existing axes in position p and creates new axes. »
clf;
s = subplot(2, 1, 1); plot(s, 1:3);
neuf = subplot(2, 1, 1, 'replace');
assert(~isvalid(s) && isvalid(neuf) && isempty(neuf.Children));
assert(isequal(subplot(2, 1, 1, 'align'), neuf));
% Un axe existant devient une case.
clf;
ax = axes('Position', [0.4 0.4 0.2 0.2]); plot(ax, 1:3);
s = subplot(2, 1, 2, ax);
assert(isequal(s, ax) && numel(ax.Children) == 1 && isequal(gca, ax));
assert(pres(ax.Position(1:2), [0.13 0.11]));
% subplot('Position',...) ; ce qui le recouvre s'en va.
s = subplot('Position', [0.1 0.1 0.3 0.3]);
assert(~isvalid(ax) && pres(s.Position, [0.1 0.1 0.3 0.3]));
autre = subplot('Position', [0.6 0.6 0.3 0.3]);
assert(isvalid(s) && isvalid(autre));
assert(isequal(subplot('Position', [0.1 0.1 0.3 0.3]), s));
% Des propriétés par paires.
clf;
s = subplot(1, 2, 1, 'XGrid', 'on', 'Tag', 'gauche');
assert(strcmp(s.Tag, 'gauche') && isequal(findobj(f, 'Tag', 'gauche'), s));
% subplot(ax) rend l'axe courant.
d = subplot(1, 2, 2);
subplot(s);
assert(isequal(gca, s) && isvalid(d));

% Les erreurs.
refus = @(varargin) echoue(@() subplot(varargin{:}));
assert(refus(2, 2, 5) && refus(2, 2, 0) && refus(0, 2, 1));
assert(refus('Position', [0 0 1]));

% ------------------------------------------------- un axe dans un panneau
clf;
p = uipanel(f, 'Position', [0.5 0 0.5 1]);
ax = axes(p);
assert(isequal(ax.Parent, p) && isequal(p.Children, ax));
assert(isequal(f.Children, p));
assert(pres(ax.Position, [0.13 0.11 0.775 0.815]));   % celles du panneau
assert(isequal(ancestor(ax, 'figure'), f) && isequal(ancestor(ax, 'uipanel'), p));
plot(ax, 1:10);
assert(isequal(findobj(p, 'Type', 'line'), ax.Children));
assert(isequal(findobj(f, 'Type', 'axes'), ax));
% Une case d'un panneau n'enlève pas celle de la figure.
g = subplot(1, 2, 1);
s = subplot(2, 1, 1, 'Parent', p);
assert(isvalid(g) && ~isvalid(ax) && isequal(s.Parent, p));
assert(isequal(axes('Parent', p, 'Position', [0 0 1 0.4]).Parent, p));
assert(numel(p.Children) == 2 && numel(f.Children) == 2);
% L'axe change de parent.
g.Parent = p;
assert(isequal(g.Parent, p) && numel(p.Children) == 3 && isequal(f.Children, p));
g.Parent = f;
assert(isequal(g.Parent, f) && numel(p.Children) == 2);
% En pixels, l'axe garde sa place quand le panneau change de taille.
s.Units = 'pixels';
place = s.Position;
p.Position = [0.25 0 0.75 1];
assert(max(abs(s.Position - place)) < 1e-6);
% Le dessin : l'axe est dans la moitié droite.
clf;
p = uipanel(f, 'Position', [0.5 0 0.5 1]);
ax = axes(p);
plot(ax, [0 1], [0 1]);
fichier = [tempname() '.svg'];
print(f, fichier, '-dsvg');
texte = fileread(fichier);
delete(fichier);
debut = strfind(texte, '<path d="M ');
x = sscanf(texte(debut(1) + 11:end), '%f', 1);
assert(x > 400);
% Le panneau supprimé emporte ses axes.
delete(p);
assert(~isvalid(ax) && isempty(f.Children));

% Un onglet porte des axes aussi ; un bouton, non.
groupe = uitabgroup(f);
onglet = uitab(groupe);
ax = axes(onglet);
assert(isequal(ax.Parent, onglet));
b = uicontrol(f, 'Style', 'pushbutton');
assert(echoue(@() axes(b)));

% copyobj d'un axe vers un panneau.
clf;
ax = axes; plot(ax, 1:3);
p = uipanel(f);
c = copyobj(ax, p);
assert(isequal(c.Parent, p) && numel(c.Children) == 1 && isvalid(ax));
% Mesurée en pixels, la copie garde sa place, comme un axe qui change de parent.
clf;
ax = axes('Units', 'pixels', 'Position', [100 100 200 150]);
p = uipanel(f, 'Position', [0 0 .5 .5]);
c = copyobj(ax, p);
assert(max(abs(c.Position - [100 100 200 150])) < 1e-6);
assert(max(abs(ax.Position - [100 100 200 150])) < 1e-6);

% Un panneau réduit à rien puis rouvert rend à l'axe sa place en pixels, même
% écrite entre-temps.
clf;
p = uipanel(f, 'Title', 'T', 'Units', 'pixels', 'Position', [10 10 200 200]);
a = axes(p, 'Units', 'pixels', 'Position', [30 30 100 100]);
p.Position(4) = 10;
assert(max(abs(a.Position - [30 30 100 100])) < 1e-6);
p.Position(4) = 200;
assert(max(abs(a.Position - [30 30 100 100])) < 1e-6);
p.Position(4) = 10;
a.Position = [20 25 50 60];
p.Position(4) = 200;
assert(max(abs(a.Position - [20 25 50 60])) < 1e-6);

% Changer la contrainte seule ne déplace rien, ni la boîte ni le contour.
for dehors = [false true]
    clf;
    s = subplot(1, 2, 1); plot(1:3);
    if dehors, legend('a', 'Location', 'eastoutside'); end
    boite = s.Position; contour_ = s.OuterPosition;
    s.PositionConstraint = 'innerposition';
    assert(max(abs(s.OuterPosition - contour_)) < 1e-9 && max(abs(s.Position - boite)) < 1e-9);
    s.PositionConstraint = 'outerposition';
    assert(max(abs(s.OuterPosition - contour_)) < 1e-9 && max(abs(s.Position - boite)) < 1e-9);
end

% ------------------------------------------------- uiaxes
% Position et OuterPosition sont le contour, [10 10 400 300] d'office ; la
% page UIAxes Properties donne [31.75 29.73 369.24 272.27] pour la boîte ; la
% police d'ici, un peu plus large, en prend trois pixels.
u = uifigure;
a = uiaxes(u);
assert(isequal(a.Position, [10 10 400 300]) && isequal(a.OuterPosition, a.Position));
assert(max(abs(a.InnerPosition - [31.75 29.73 369.24 272.27])) < 4);
assert(numel(a.TightInset) == 4 && all(a.TightInset > 1));   % en pixels
avant = a.InnerPosition;
plot(a, 1:10); title(a, 'T'); xlabel(a, 'x'); ylabel(a, 'y');
apres = a.InnerPosition;
assert(apres(2) > avant(2) && apres(4) < avant(4) && isequal(a.Position, [10 10 400 300]));
a.InnerPosition = [60 60 300 200];
assert(max(abs(a.InnerPosition - [60 60 300 200])) < 1e-6);
assert(a.Position(1) < 60 && a.Position(3) > 300);
assert(echoue(@() set(a, 'TightInset', [0 0 0 0])));
% Un axe ordinaire dans un panneau d'application.
p = uipanel(u, 'Position', [20 20 200 150]);
b = axes(p);
assert(isequal(b.Parent, p) && isequal(p.Children, b));
close(u);

close all;
disp('test_place_axes : ok');

function r = echoue(essai)
    r = false;
    try
        essai();
    catch
        r = true;
    end
end
