% Les dispositions en tuiles (TILEDLAYOUT, NEXTTILE), le titre commun d'une
% figure (SGTITLE) et le sous-titre d'un axe (SUBTITLE), comme les décrivent
% les pages de MathWorks.

%% ------------------------------------------- la grille fixe et ses axes
f = figure;
t = tiledlayout(2, 3);
assert(isa(t, 'matlab.graphics.layout.TiledChartLayout') && strcmp(t.Type, 'tiledlayout'));
assert(isequal(t.GridSize, [2 3]) && strcmp(t.TileArrangement, 'fixed'));
assert(strcmp(t.TileSpacing, 'loose') && strcmp(t.Padding, 'loose'));
assert(strcmp(t.TileIndexing, 'rowmajor') && strcmp(t.PositionConstraint, 'outerposition'));
assert(isequal(t.OuterPosition, [0 0 1 1]) && isequal(t.Parent, f) && isequal(f.Children, t));
assert(max(abs(t.Position - [.13 .11 .775 .815])) < 1e-3);
assert(isempty(t.Children) && isempty(t.Layout));
a = nexttile; b = nexttile; c = nexttile([1 2]);
assert(isequal(gca, c) && isequal(a.Parent, t));
assert(isequal([a.Layout.Tile b.Layout.Tile c.Layout.Tile], [1 2 4]), 'le premier pave vide');
assert(isequal(c.Layout.TileSpan, [1 2]) && isequal(a.Layout.TileSpan, [1 1]));
assert(isequal(size(t.Children), [3 1]) && isequal(t.Children(1), c), 'le dernier cree en tete');
% Les tuiles se comptent de gauche à droite, puis de haut en bas.
assert(a.Position(1) < b.Position(1) && abs(a.Position(2) - b.Position(2)) < 1e-9);
assert(c.Position(2) < a.Position(2) && abs(c.Position(1) - a.Position(1)) < 1e-9);
assert(abs(c.Position(1) + c.Position(3) - b.Position(1) - b.Position(3)) < 1e-9);
% Un axe à une tuile donnée ; la grille pleine et la tuile hors grille.
d = nexttile(6); e = nexttile;
assert(d.Layout.Tile == 6 && e.Layout.Tile == 3);
refuse(@() nexttile, 'The layout does not have sufficient space.');
refuse(@() nexttile(7), 'The tile does not fit in the layout.');
refuse(@() nexttile(3, [1 2]), 'The tile does not fit in the layout.');
refuse(@() set(t, 'GridSize', [3 3]), 'Unable to set GridSize when TiledChartLayout is not empty');
refuse(@() set(t, 'TileArrangement', 'flow'), ...
       "Unable to set the 'TileArrangement' property of class 'TiledChartLayout' " + ...
       "because it is read-only.");
close(f);

%% ------------------------------------- revenir sur une tuile occupée
figure;
tiledlayout(3, 3);
grand = nexttile([2 2]); n1 = nexttile; n2 = nexttile; n3 = nexttile;
assert(isequal([n1.Layout.Tile n2.Layout.Tile n3.Layout.Tile], [3 6 7]));
% Le coin d'un axe : il devient courant. Une autre de ses tuiles : un axe
% neuf le remplace.
assert(isequal(nexttile(1), grand) && isequal(gca, grand));
neuf = nexttile(2);
assert(~isvalid(grand) && isequal(neuf.Layout.TileSpan, [1 1]));
% Avec un pavé : le même est rendu, un autre remplace ce qu'il recouvre.
assert(isequal(nexttile(7, [1 1]), n3) && isvalid(n3));
large = nexttile(7, [1 3]);
assert(~isvalid(n3) && isequal(large.Layout.TileSpan, [1 3]) && isequal(nexttile(7), large));
% Le bord : une tuile autour de la grille, qui serre les autres.
avant = n1.Position;
bord = nexttile('east');
assert(strcmp(bord.Layout.Tile, 'east') && isequal(nexttile('east'), bord));
apres = n1.Position;
assert(apres(1) + apres(3) < bord.Position(1) && apres(3) < avant(3));
refuse(@() nexttile('est'), '');
refuse(@() nexttile(1.5), '');
close;

%% ------------------------------------- flow, vertical, horizontal
figure;
t = tiledlayout('flow');
assert(strcmp(t.TileArrangement, 'flow') && isequal(t.GridSize, [1 1]));
grilles = zeros(6, 2);
for k = 1:6
    nexttile; plot(rand(4, 1));
    grilles(k, :) = t.GridSize;
end
assert(all(prod(grilles, 2) >= (1:6)') && isequal(grilles(4, :), [2 2]));
t = tiledlayout('vertical');
assert(numel(findobj(gcf, 'Type', 'axes')) == 0, 'la neuve remplace l''ancienne');
v = [nexttile nexttile nexttile];
assert(isequal(t.GridSize, [3 1]) && v(1).Position(2) > v(2).Position(2));
t = tiledlayout('horizontal');
h = [nexttile nexttile];
assert(isequal(t.GridSize, [1 2]) && h(1).Position(1) < h(2).Position(1));
% Écrire la grille d'une disposition vide la fixe.
t = tiledlayout('flow'); t.GridSize = [2 1];
assert(strcmp(t.TileArrangement, 'fixed') && isequal(t.GridSize, [2 1]));
t = tiledlayout;
assert(strcmp(t.TileArrangement, 'flow'));
% Sans disposition, NEXTTILE en crée une, en 'flow'.
close; figure; x = nexttile;
assert(strcmp(x.Parent.TileArrangement, 'flow'));
close;

% GridSizeChangedFcn : les grilles d'avant et d'après.
figure;
t = tiledlayout('horizontal');
set(gcf, 'UserData', {});
t.GridSizeChangedFcn = @noterGrille;
nexttile; nexttile; nexttile;
assert(isequal(get(gcf, 'UserData'), {[1 1 1 2], [1 2 1 3]}));
close;

%% ------------------------------------- espacement, marge, ordre
figure;
largeur = zeros(1, 4); noms = {'loose', 'compact', 'tight', 'none'};
for k = 1:4
    t = tiledlayout(1, 2, 'TileSpacing', noms{k});
    p = nexttile; q = nexttile;
    largeur(k) = q.Position(1) - p.Position(1) - p.Position(3);
end
assert(all(diff(largeur) < 0) && abs(largeur(4)) < 1e-9, '''none'' colle les boites');
serre = tiledlayout(1, 1, 'Padding', 'compact'); y = nexttile; pc = y.Position;
serre.Padding = 'tight'; pt = y.Position;
serre.Padding = 'loose'; pl = y.Position;
assert(pl(3) < pc(3) && pc(3) <= pt(3));
% Les anciens noms : 'normal' vaut 'loose', et pour la marge 'none' vaut 'tight'.
set(serre, 'TileSpacing', 'normal', 'Padding', 'none');
assert(strcmp(serre.TileSpacing, 'loose') && strcmp(serre.Padding, 'tight'));
refuse(@() set(serre, 'Padding', 'large'), '');
t = tiledlayout(2, 2, 'TileIndexing', 'columnmajor');
p = nexttile; q = nexttile;
assert(q.Layout.Tile == 2 && q.Position(2) < p.Position(2) && ...
       abs(q.Position(1) - p.Position(1)) < 1e-9);
t.TileIndexing = 'rowmajor';
assert(q.Layout.Tile == 2 && abs(q.Position(2) - p.Position(2)) < 1e-9);
% Une propriété refusée n'efface pas ce que la figure montrait.
refuse(@() tiledlayout(2, 2, 'Bidon', 3), 'Unrecognized property');
assert(isvalid(p) && isvalid(t));
refuse(@() tiledlayout(2), '');
refuse(@() tiledlayout(0, 2), '');
refuse(@() tiledlayout('bidon'), '');
close;

%% ------------------------------------- textes communs
figure;
t = tiledlayout(1, 2, 'Padding', 'compact');
g = nexttile; plot(1:3); title('gauche'); nexttile;
sans = g.Position;
[titre, sous] = title(t, 'Ensemble', 'deux vues');
xlabel(t, 'temps'); ylabel(t, 'valeur');
assert(strcmp(t.Title.String, 'Ensemble') && strcmp(t.Subtitle.String, 'deux vues'));
assert(isequal(titre, t.Title) && isequal(sous, t.Subtitle));
assert(strcmp(t.XLabel.String, 'temps') && strcmp(t.YLabel.String, 'valeur'));
assert(strcmp(g.Title.String, 'gauche'), 'le titre de l''axe reste le sien');
assert(isa(titre, 'matlab.graphics.primitive.Text') && numel(t.Children) == 2);
avec = g.Position;
assert(avec(4) < sans(4) && avec(1) > sans(1), 'les textes prennent leur place');
dessin = matlibre_svg();
assert(contains(dessin, 'Ensemble') && contains(dessin, 'deux vues') && contains(dessin, 'temps'));
t.Title.String = 'Autre'; t.Title.FontWeight = 'bold';
assert(strcmp(get(t.Title, 'String'), 'Autre') && strcmp(t.Title.FontWeight, 'bold'));
refuse(@() title(t), 'Not enough input arguments.');
close;

%% ------------------------------------- barre et légende dans une tuile
figure;
t = tiledlayout(1, 2); g = nexttile; imagesc(magic(4)); nexttile; plot(1:4);
libre = g.Position;
cb = colorbar(g);
assert(~strcmp(cb.Location, 'layout') && isequal(cb.Parent, t));
cb.Layout.Tile = 'south';
assert(strcmp(cb.Layout.Tile, 'south') && strcmp(cb.Location, 'layout'));
assert(abs(g.Position(3) - libre(3)) < 1e-9 && g.Position(4) < libre(4));
lg = legend('un'); lg.Layout.Tile = 'north';
assert(strcmp(lg.Location, 'layout') && contains(matlibre_svg(), 'un'));
refuse(@() setTuile(cb, 'coin'), '');
close;

%% ------------------------------------- une disposition dans une autre
f = figure;
mere = tiledlayout(1, 2); g = nexttile; plot(1:3);
fille = tiledlayout(mere, 2, 1); fille.Layout.Tile = 2;
u = nexttile(fille); w = nexttile(fille);
assert(isequal(fille.Parent, mere) && isvalid(g) && numel(mere.Children) == 2);
assert(u.Position(1) > g.Position(1) + g.Position(3) && u.Position(2) > w.Position(2));
assert(numel(findobj(f, 'Type', 'axes')) == 3 && numel(findobj(f, 'Type', 'tiledlayout')) == 2);
assert(numel(findobj(fille, 'Type', 'axes')) == 2 && isequal(ancestor(w, 'figure'), f));
delete(fille);
assert(~isvalid(u) && isvalid(g) && numel(mere.Children) == 1);

% La place d'un axe est celle de sa tuile, pas celle qu'on lui écrit.
place = g.Position; g.Position = [0 0 1 1];
assert(isequal(g.Position, place));
g.Layout.Tile = 2;
assert(g.Position(1) > place(1));
refuse(@() setTuile(g, 9), 'The tile does not fit in the layout.');
% Sortir l'axe de la disposition, et l'y remettre.
g.Parent = f;
assert(isempty(mere.Children) && isempty(g.Layout) && numel(f.Children) == 2);
g.Position = [.2 .2 .5 .5];
assert(isequal(g.Position, [.2 .2 .5 .5]));
g.Parent = mere;
assert(isequal(mere.Children, g) && g.Layout.Tile == 1);
z = axes(mere); z.Layout.Tile = 2;
assert(isequal(gca, z) && isequal(z.Parent, mere));

% La copie emporte les axes ; CLF et CLOSE emportent la disposition.
autre = figure; copie = copyobj(mere, autre);
assert(numel(copie.Children) == 2 && isequal(copie.Parent, autre) && numel(mere.Children) == 2);
clf(autre);
assert(~isvalid(copie) && isempty(autre.Children) && isvalid(mere));
close(autre); close(f);
assert(~isvalid(mere));

% Dans un panneau, qui les emporte avec lui.
f = figure; p = uipanel(f, 'Position', [0 0 .5 1]);
t = tiledlayout(p, 1, 2); a = nexttile(t); nexttile(t);
assert(isequal(t.Parent, p) && isequal(p.Children, t) && isequal(a.Parent, t));
delete(p);
assert(~isvalid(t) && ~isvalid(a) && isempty(f.Children));
close(f);

%% ------------------------------------- SUBPLOT après une disposition
figure;
tiledlayout(1, 2); a = nexttile; b = nexttile;
s = subplot(1, 2, 1);
assert(~isvalid(a) && isvalid(b) && isvalid(s), 'SUBPLOT efface ce qu''il recouvre');
close;

%% ------------------------------------- SGTITLE
f = figure;
g = subplot(2, 2, 1); plot(1:3); title('a'); h = subplot(2, 2, 4); plot(1:3);
haut = g.Position;
s = sgtitle('Deux vues', 'Color', 'red');
assert(isa(s, 'matlab.graphics.illustration.subplot.Text') && strcmp(s.Type, 'subplottext'));
assert(strcmp(s.String, 'Deux vues') && isequal(s.Color, [1 0 0]) && isequal(s.Parent, f));
assert(strcmp(s.FontWeight, 'normal') && strcmp(s.HorizontalAlignment, 'center'));
assert(strcmp(g.Title.String, 'a') && isequal(gca, h), 'les axes gardent leur titre');
assert(contains(matlibre_svg(), 'Deux vues'));
assert(numel(f.Children) == 3 && isequal(findobj(f, 'Type', 'subplottext'), s));
% Un nombre s'écrit comme avec '%g' ; un second titre récrit le premier.
sgtitle(pi);
assert(strcmp(s.String, sprintf('%g', pi)) && numel(findobj(f, 'Type', 'subplottext')) == 1);
sgtitle(f, {'Une ligne', 'puis une autre'});
assert(isequal(s.String, {'Une ligne'; 'puis une autre'}));
delete(s);
assert(~isvalid(s) && ~contains(matlibre_svg(), 'puis une autre'));
close(f);
f = figure; p = uipanel(f); s = sgtitle(p, 'panneau');
assert(isequal(s.Parent, p) && isequal(p.Children, s));
close(f);

%% ------------------------------------- SUBTITLE et l'alignement
figure;
a = subplot(1, 2, 1); plot(1:3);
[titre, sous] = title('Haut', 'Bas', 'Color', 'blue');
assert(strcmp(a.Title.String, 'Haut') && strcmp(a.Subtitle.String, 'Bas'));
assert(isequal(titre.Color, [0 0 1]) && isequal(sous.Color, [0 0 1]));
assert(strcmp(titre.FontWeight, 'bold') && strcmp(sous.FontWeight, 'normal'));
s = subtitle('Dessous');
assert(isequal(s, a.Subtitle) && strcmp(s.String, 'Dessous') && strcmp(a.Title.String, 'Haut'));
assert(strcmp(a.TitleHorizontalAlignment, 'center'));
a.TitleHorizontalAlignment = 'left';
assert(strcmp(a.Title.HorizontalAlignment, 'left'));
assert(contains(matlibre_svg(), 'Dessous') && contains(matlibre_svg(), 'Haut'));
b = subplot(1, 2, 2); subtitle(a, 'vu de loin');
assert(strcmp(a.Subtitle.String, 'vu de loin') && isempty(b.Subtitle.String));
close;

%% ------------------------------------- l'image d'une disposition
figure;
t = tiledlayout(2, 1); nexttile; plot(1:3); a = nexttile; plot(3:-1:1);
fichier = [tempname '.png'];
exportgraphics(t, fichier); toute = size(imread(fichier));
exportgraphics(a, fichier); une = size(imread(fichier));
assert(une(1) < toute(1) && abs(une(2) - toute(2)) < 0.2 * toute(2));
delete(fichier);
close;

% ------------------------------------------------- cas limites
% Une copie hors de la disposition garde la boîte qu'elle avait dans sa tuile.
f = figure; t = tiledlayout(f, 2, 2); nexttile(t); a = nexttile(t); plot(a, 1:3);
c = copyobj(a, f);
assert(isequal(c.Parent, f) && max(abs(c.Position - a.Position)) < 1e-9);
close(f);

% Un DeleteFcn qui efface la disposition que NEXTTILE remplit.
f = figure; t = tiledlayout(f, 1, 2); a = nexttile(t, [1 2]);
a.DeleteFcn = @(~, ~) delete(t);
refus = '';
try, nexttile(t, 2); catch e, refus = e.identifier; end
assert(strcmp(refus, 'MATLAB:class:InvalidHandle') && isvalid(f));
close(f);

% Beaucoup de tuiles en 'flow' : la grille se trouve sans tout essayer.
f = figure; t = tiledlayout(f, 'flow');
debut = tic;
for k = 1:60, nexttile(t); end
assert(prod(t.GridSize) >= 60 && toc(debut) < 20);
close(f);

% Un grand pavé en 'flow' ne coûte pas plus cher qu'un petit.
f = figure; t = tiledlayout(f, 'flow'); debut = tic;
nexttile(t, [10000 10000]); assert(isequal(t.GridSize, [10000 10000]));
nexttile(t); assert(isequal(t.GridSize, [10001 10000]) && toc(debut) < 5);
close(f);

% PLOTMATRIX, STACKEDPLOT et BODE se partagent leur tuile, et la suivent.
f = figure; t = tiledlayout(f, 'flow'); b = nexttile(t);
[~, ax] = plotmatrix(rand(8, 2));
assert(isequal(gca, b) && isa(ax(1).Parent, 'matlab.graphics.layout.TiledChartLayout'));
assert(isequal(ax(1).Parent.Parent, t));
c = nexttile; plot(1:3);          % la grille passe de une à deux tuiles
assert(isequal(c.Parent, t) && prod(t.GridSize) == 2);
dans = @(petit, grand) all(petit(1:2) > grand(1:2) - 1e-9) && ...
    all(petit(1:2) + petit(3:4) < grand(1:2) + grand(3:4) + 1e-9);
for k = 1:4, assert(dans(ax(k).Position, b.Position)); end
f2 = figure; copyobj(t, f2);
assert(numel(findobj(f2, 'Type', 'axes')) == numel(findobj(f, 'Type', 'axes')));
close(f2); figure(f); axes(b);
plotmatrix(rand(8, 3)); assert(~any(isvalid(ax(:))) && numel(t.Children) == 3);
delete(t); assert(isempty(findobj(f, 'Type', 'axes')));
t = tiledlayout(f, 1, 2); b = nexttile(t);
stackedplot(rand(8, 3)); stackedplot(rand(8, 2));
assert(isequal(gca, b) && numel(findobj(f, 'Type', 'axes')) == 3);
b = nexttile; place = b.Position; bode(tf(1, [1 1]));
petits = findobj(f, 'Type', 'axes', 'XScale', 'log');
assert(numel(petits) == 2 && ~isvalid(b));
assert(dans(petits(1).Position, place) && dans(petits(2).Position, place));
refuse(@() nexttile, 'sufficient space');   % la disposition de l'usager, pleine
close(f);

% MOVIE joue sur un axe rangé dans une tuile.
f = figure; t = tiledlayout(f, 1, 2); a = nexttile(t);
movie(a, struct('cdata', zeros(4, 4, 3, 'uint8'), 'colormap', []));
assert(isvalid(a) && isequal(t.Children, a) && numel(findobj(f, 'Type', 'axes')) == 1);
close(f);

% Une copie dans la disposition d'une autre figure y prend la première tuile.
f1 = figure; tiledlayout(f1, 1, 2); nexttile; b = nexttile; plot(1:3);
f2 = figure; t2 = tiledlayout(f2, 1, 1); c = copyobj(b, t2);
assert(c.Layout.Tile == 1 && c.Position(3) > 0.5);
% Une disposition se copie dans l'une des siennes.
f = figure; t = tiledlayout(f, 1, 2); fille = tiledlayout(t, 1, 1); fille.Layout.Tile = 2;
nexttile(fille);
c = copyobj(t, fille);
assert(isequal(c.Parent, fille) && numel(fille.Children) == 2 && numel(c.Children) == 1);
assert(numel(findobj(f, 'Type', 'axes')) == 2);
c = copyobj(fille, c); assert(c.Layout.Tile == 1);
close(f); close(f1); close(f2);

% 'Parent' : un numéro de figure vaut sa poignée, autre chose se refuse.
f1 = figure; f2 = figure; plot(1:10);
t = tiledlayout(1, 2, 'Parent', f1.Number);
assert(isequal(t.Parent, f1) && numel(findobj(f2, 'Type', 'line')) == 1);
figure(f2);
refuse(@() tiledlayout(1, 2, 'Parent', 'x'), 'Invalid');
refuse(@() tiledlayout(1, 2, 'Parent', []), 'Invalid');
% Un NEXTTILE refusé n'efface rien.
refuse(@() nexttile(0), 'positive integer');
refuse(@() nexttile('bidon'), 'Value must be');
refuse(@() nexttile([1 1.5]), 'positive integers');
refuse(@() nexttile(1, [1 1], 2), 'Too many');
assert(numel(findobj(f2, 'Type', 'line')) == 1 && ...
       isempty(findobj(f2, 'Type', 'tiledlayout')));
close(f1); close(f2);

% FontUnits 'normalized' : une part de la hauteur, relue dans les deux unités.
f = figure('Position', [50 50 800 600]);
h = sgtitle('Titre', 'FontUnits', 'normalized', 'FontSize', 0.05);
assert(abs(h.FontSize - 0.05) < 1e-12); h.FontUnits = 'points';
assert(abs(h.FontSize - 0.05 * 600 * 0.75) < 1e-9);
clf(f); t = tiledlayout(f, 1, 1); nexttile(t);
title(t, 'Titre', 'FontUnits', 'normalized', 'FontSize', 0.05);
t.Title.FontUnits = 'points';
assert(t.Title.FontSize > 10 && t.Title.FontSize < 0.05 * 600 * 0.75);
close(f);

% 'columnmajor' : l'axe qui couvre la tuile demandée s'en va.
f = figure; t = tiledlayout(f, 'flow', 'TileIndexing', 'columnmajor');
a = nexttile([1 2]); nexttile;
assert(isequal(t.GridSize, [2 2])); nexttile(3);
assert(~isvalid(a) && isequal(t.GridSize, [2 2]));
close(f);

% En pixels, la disposition garde sa Position chez un autre parent.
f = figure; t = tiledlayout(f, 1, 2); t.Units = 'pixels'; t.Position = [40 40 400 300];
t.Parent = uipanel(f, 'Position', [0 0 .5 1]);
assert(max(abs(t.Position - [40 40 400 300])) < 1e-6);
close(f);

% Un axe qui quitte sa disposition reprend sa barre de couleurs et sa légende.
f = figure; t = tiledlayout(f, 1, 2); a = nexttile(t); imagesc(magic(4));
cb = colorbar; cb.Layout.Tile = 'east';
subplot(1, 2, 1, a); d = subplot(1, 2, 2);
assert(strcmp(cb.Location, 'eastoutside') && a.Position(3) < d.Position(3));
close(f);

disp('test_mosaiques : ok');

function refuse(f, message)
    try
        f();
    catch e
        assert(contains(e.message, message), 'message : %s', e.message);
        return
    end
    error('MatLibre:test', 'aucune erreur pour %s', func2str(f));
end

function setTuile(objet, tuile)
    objet.Layout.Tile = tuile;
end

function noterGrille(source, info)
    f = ancestor(source, 'figure');
    f.UserData{end + 1} = [info.OldGridSize info.NewGridSize];
end
