% test_uifigure_defilement.m — « Scrollable », « scroll » et
% « isInScrollView », d'apres leurs pages chez MathWorks.

% --- la fenetre : l'exemple d'isInScrollView --------------------------------
f = uifigure('Position', [680 558 300 300], 'Visible', 'off');
assert(strcmp(f.Scrollable, 'off'));
f.Scrollable = true;
assert(strcmp(f.Scrollable, 'on'));
assert(refuse(@() set(f, 'Scrollable', 'peut-etre')));
b = uibutton(f, 'Position', [100 150 100 22]);
s = uispinner(f, 'Position', [400 150 100 22]);
assert(~isInScrollView(f, s) && isInScrollView(f, b));
scroll(f, "right")
assert(isInScrollView(f, s) && ~isInScrollView(f, b));
assert(isequal(isInScrollView(f, [b; s]), [false; true]));
assert(isequal(s.Position, [400 150 100 22]));        % sa place ne change pas
scroll(f, 'left')
assert(isInScrollView(f, b));
scroll(f, s)                                          % un composant
assert(isInScrollView(f, s));
scroll(f, 90, 0)
v = matlibre_vue_defilement(f);
assert(v(1) == 90 && v(2) == 0 && v(3) == 300 && v(4) == 288);   % une barre en bas
scroll(f, [5000 5000])                                % aussi loin que possible
v = matlibre_vue_defilement(f);
assert(v(1) == 200 && v(2) == 0);
assert(refuse(@() scroll(f, -1, 0)));
assert(refuse(@() scroll(f, 1.5, 0)));
assert(refuse(@() scroll(f, 'centre')));
assert(refuse(@() scroll(f, 'left', 'right')));
f.Scrollable = 'off';                                 % sans Scrollable, rien ne bouge
scroll(f, 'right')
v = matlibre_vue_defilement(f);
assert(isequal(v, [0 0 300 300]));
close(f);

% --- l'exemple « Scroll Within a Figure » : on commence en haut ----------------
f = uifigure('Name', 'Customer', 'Scrollable', 'on', 'Visible', 'off');
f.Position = [100 100 493 283];
titre = uilabel(f, 'Text', 'Customer Record', 'Position', [173 315 157 22]);
bas = uibutton(f, 'push', 'Text', 'Submit', 'Position', [169 14 173 22]);
assert(isInScrollView(f, titre) && ~isInScrollView(f, bas));
scroll(f, 1, 1)
assert(isInScrollView(f, bas) && ~isInScrollView(f, titre));
scroll(f, 'top')
titre.Position(2) = 500;                              % en haut, on y reste
assert(isInScrollView(f, titre));
% Le geste de l'utilisateur : la barre du bureau.
matlibre_declencher_controle(f, 'scroll', [0 0]);
assert(isInScrollView(f, bas) && ~isInScrollView(f, titre));
close(f);

% --- une grille : l'exemple « Find All Visible UI Components » -------------------
f = uifigure('Position', [680 558 300 300], 'Visible', 'off');
gl = uigridlayout(f, 'Scrollable', 'on');
gl.RowHeight = 30;
gl.ColumnWidth = {100, 100, 100, 100, 100};
for k = 1:5
    uibutton(gl);
end
assert(isequal(isInScrollView(gl, gl.Children), logical([1; 1; 1; 0; 0])));
scroll(gl, 'right')
assert(isequal(isInScrollView(gl, gl.Children), logical([0; 0; 1; 1; 1])));
% Plus haute que la fenetre : y devient negatif.
gl.RowHeight = {200, 200, 200};
gl.ColumnWidth = {'1x'};
c = gl.Children;
for k = 1:5
    c(k).Layout.Row = k;
    c(k).Layout.Column = 1;
end
gl.ColumnWidth = {'1x'};
assert(c(1).Position(3) == 300 - 12 - 20);            % la barre prend sa place
scroll(gl, 0, -100)
v = matlibre_vue_defilement(gl);
assert(v(2) == -100);
hauteur = 5 * 200 + 4 * 10 + 20;
gl.RowHeight = {200, 200, 200, 200, 200};
scroll(gl, 'bottom')
v = matlibre_vue_defilement(gl);
assert(v(2) == 300 - hauteur);
scroll(gl, c(1))
assert(isInScrollView(gl, c(1)));
% Dans la fenetre, la grille seule defile.
f.Scrollable = 'on';
scroll(f, 'bottom')
v = matlibre_vue_defilement(f);
assert(isequal(v, [0 0 300 300]));
close(f);

% --- un panneau, un groupe, un onglet ----------------------------------------------
f = uifigure('Visible', 'off');
p = uipanel(f, 'Position', [20 20 196 135]);
haut = uieditfield(p, 'text', 'Position', [11 165 140 22]);
bas = uicheckbox(p, 'Position', [11 10 140 22]);
assert(isInScrollView(p, bas) && ~isInScrollView(p, haut));
p.Scrollable = 'on';
assert(isInScrollView(p, haut) && ~isInScrollView(p, bas));
scroll(p, bas)
assert(isInScrollView(p, bas));
bg = uibuttongroup(f, 'Position', [20 200 196 135], 'Scrollable', 'on');
t1 = uitogglebutton(bg, 'Position', [11 165 140 22]);
t2 = uitogglebutton(bg, 'Position', [11 10 140 22]);
scroll(bg, 'bottom')
assert(isequal(isInScrollView(bg, [t1 t2]), [false true]));
tg = uitabgroup(f, 'Position', [250 20 196 145]);
t = uitab(tg, 'Scrollable', 'on');
haut = uieditfield(t, 'text', 'Position', [11 165 140 22]);
bas = uicheckbox(t, 'Position', [11 10 140 22]);
assert(isInScrollView(t, haut) && ~isInScrollView(t, bas));
% Un composant porte par un panneau, vu de la fenetre.
assert(isInScrollView(f, haut));
assert(refuse(@() scroll(p, haut)));
assert(refuse(@() scroll(tg, 'top')));
assert(refuse(@() scroll(uibutton(f), 'top')));
close(f);
g = figure('Visible', 'off');
assert(refuse(@() scroll(g, 'top')));
close(g);

% --- texte, arbre, liste, tableau ---------------------------------------------------
f = uifigure('Visible', 'off');
z = uitextarea(f);
scroll(z, "bottom")
assert(refuse(@() scroll(z, 'left')));
a = uitree(f);
n = uitreenode(uitreenode(a));
scroll(a, 'top')
scroll(a, n)
autre = uitreenode(uitree(f));
assert(refuse(@() scroll(a, autre)));
l = uilistbox(f, 'Items', {'Diane', 'Naomi', 'Nick'}, 'ItemsData', [10 20 20]);
scroll(l, 'Naomi')
scroll(l, 20)
scroll(l, 'bottom')
assert(refuse(@() scroll(l, 'Personne')));
assert(refuse(@() scroll(l, 30)));
u = uitable(f, 'Data', magic(6));
scroll(u, 'bottom')
scroll(u, 'right')
scroll(u, "Row", 5)
scroll(u, 'column', 3)
scroll(u, 'cell', [5 6])
assert(refuse(@() scroll(u, 'row', 7)));
assert(refuse(@() scroll(u, 'cell', 3)));
assert(refuse(@() scroll(u, 'row')));
close(f);
disp('defilement : toutes les verifications passent');

function r = refuse(action)
    r = false;
    try
        action();
    catch
        r = true;
    end
end
