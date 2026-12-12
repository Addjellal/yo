% test_controles.m — uicontrol, uipanel et uibuttongroup dans une figure,
% sans fenêtre : création, propriétés, rappels (le geste de l'utilisateur
% est simulé par matlibre_declencher_controle), gcbo, gcbf, guidata,
% guihandles, findobj sur tout l'arbre.
% Pages lues : uicontrol, UIControl Properties, uibuttongroup, uipanel,
% gcbo, gcbf, guidata, guihandles, findobj (mathworks.com, R2026b).
disp('--- controles ---');
close('all');

%% ------------------------------------------------------ création, défauts
f = figure('Visible', 'off');
b = uicontrol(f, 'Style', 'pushbutton', 'String', 'OK', ...
              'Callback', @(s, e) assignin('base', 'vu', 1));
assert(strcmp(class(b), 'matlab.ui.control.UIControl'));
assert(strcmp(get(b, 'Type'), 'uicontrol'));
assert(strcmp(b.Style, 'pushbutton'));
assert(isequal(b.Position, [20 20 60 20]));     % défaut de la doc
assert(strcmp(b.Units, 'pixels'));
assert(b.Value == 0 && b.Min == 0 && b.Max == 1);
assert(strcmp(b.Enable, 'on') && strcmp(b.Visible, 'on'));
assert(isempty(b.Tag) && isempty(b.UserData));
assert(isequal(b.Parent, f));
% Une figure n'a pas d'axe avant le premier tracé (E67) : sous les
% contrôles, rien d'autre.
assert(isempty(findobj(f, 'Type', 'axes')));
% uicontrol sans argument : un bouton poussoir dans la figure courante.
d = uicontrol();
assert(strcmp(d.Style, 'pushbutton') && isequal(d.Parent, f));
delete(d);
assert(~ishghandle(d));

%% ------------------------------------------- écriture, poignées partagées
b2 = b;
b2.String = 'Calculer';
assert(strcmp(b.String, 'Calculer'));          % deux copies, un objet
assert(b == b2);
assert(isequal(b, b2));
set(b, 'Enable', 'off', 'Tag', 'calcul');
assert(strcmp(get(b, 'Enable'), 'off'));
assert(strcmp(get(b, 'Tag'), 'calcul'));
set(b, 'Enable', 'inactive');
assert(strcmp(b.Enable, 'inactive'));
b.Enable = 'on';
b.UserData = struct('n', 2);
assert(b.UserData.n == 2);
b.Position(3) = 100;
assert(isequal(b.Position, [20 20 100 20]));
b.BackgroundColor = 'r';
assert(isequal(b.BackgroundColor, [1 0 0]));
erreur = '';
try
    b.Couleur = 3;
catch e
    erreur = e.identifier;
end
assert(strcmp(erreur, 'MATLAB:hg:InvalidProperty'));
erreur = '';
try
    uicontrol(f, 'Style', 'bouton');
catch e
    erreur = e.identifier;
end
assert(strcmp(erreur, 'MATLAB:hg:InvalidProperty'));

% Units : la position garde sa place à l'écran.
u = uicontrol(f, 'Position', [56 42 112 21]);
set(f, 'Position', [0 0 560 420]);
u.Units = 'normalized';
assert(max(abs(u.Position - [0.1 0.1 0.2 0.05])) < 1e-12);
u.Units = 'pixels';
assert(max(abs(u.Position - [56 42 112 21])) < 1e-9);
delete(u);

%% ------------------------------------------------------------------ styles
s = uicontrol(f, 'Style', 'slider', 'Min', 0, 'Max', 10, 'Value', 3);
assert(s.Value == 3);
assert(isequal(s.SliderStep, [0.01 0.1]));
s.SliderStep = [0.05 0.2];
assert(isequal(get(s, 'SliderStep'), [0.05 0.2]));
l = uicontrol(f, 'Style', 'listbox', 'String', 'un|deux|trois', 'Value', 2);
assert(strcmp(l.String, 'un|deux|trois'));     % rendu sous la forme donnée
l.String = {'a', 'b'};
assert(iscell(l.String) && numel(l.String) == 2);
m = uicontrol(f, 'Style', 'popupmenu', 'String', {'x'; 'y'});
assert(m.Value == 1 && l.Value == 2);   % un menu choisit son premier élément
t = uicontrol(f, 'Style', 'text', 'String', 'Etiquette', 'HorizontalAlignment', 'left');
assert(strcmp(t.HorizontalAlignment, 'left'));
ext = t.Extent;
assert(ext(1) == 0 && ext(2) == 0 && ext(3) > 0 && ext(4) > 0);

%% ------------------------------------------------------------------ rappels
clear vu;
matlibre_declencher_controle(b);
assert(vu == 1);
% Une cellule : f(source, evenement, arguments).
b.Callback = {@rappelCompteur, 5};
matlibre_declencher_controle(b);
assert(compteurRappel == 5);
% Un texte : évalué dans l'espace de base.
compte = 0;
c = uicontrol(f, 'Style', 'checkbox', 'Callback', 'compte = compte + 1;');
matlibre_declencher_controle(c);
assert(c.Value == 1 && compte == 1);           % le clic coche la case
matlibre_declencher_controle(c);
assert(c.Value == 0 && compte == 2);
% gcbo et gcbf dans le rappel, vides hors de lui.
c.Callback = @(src, evt) assignin('base', 'vus', {gcbo, gcbf, evt.EventName});
matlibre_declencher_controle(c);
assert(isequal(vus{1}, c) && isequal(vus{2}, f));
assert(strcmp(vus{3}, 'Action'));
assert(isempty(gcbo) && isempty(gcbf));
% Un geste sur un contrôle inopérant se perd.
compte = 0;
c.Callback = 'compte = 1;';
c.Enable = 'off';
matlibre_declencher_controle(c);
assert(compte == 0);
c.Enable = 'on';
% Le texte d'un champ de saisie.
e = uicontrol(f, 'Style', 'edit', 'Callback', 'saisi = get(gcbo, ''String'');');
matlibre_declencher_controle(e, 'bonjour');
assert(strcmp(saisi, 'bonjour') && strcmp(e.String, 'bonjour'));
% Une erreur dans un rappel est rapportée comme MATLAB, sans arrêter.
r = uicontrol(f, 'Callback', 'error(''boom'')');
texte = evalc('matlibre_declencher_controle(r)');
assert(contains(texte, 'boom'));
assert(contains(texte, 'Error while evaluating UIControl Callback'));

%% ---------------------------------------------------- panneaux et groupes
p = uipanel(f, 'Title', 'Options', 'Position', [0 0 0.5 0.5]);
assert(strcmp(class(p), 'matlab.ui.container.Panel'));
assert(strcmp(p.Units, 'normalized') && strcmp(p.Title, 'Options'));
cp = uicontrol(p, 'Style', 'checkbox');
assert(isequal(cp.Parent, p));
assert(isequal(p.Children, cp));
delete(p);
assert(~ishghandle(cp));
erreur = '';
try
    get(cp, 'Value');
catch err
    erreur = err.identifier;
end
assert(strcmp(erreur, 'MATLAB:class:InvalidHandle'));

g = uibuttongroup(f, 'SelectionChangedFcn', @(s, ev) assignin('base', 'ev', ev));
assert(strcmp(class(g), 'matlab.ui.container.ButtonGroup'));
r1 = uicontrol(g, 'Style', 'radiobutton', 'String', 'un');
r2 = uicontrol(g, 'Style', 'radiobutton', 'String', 'deux');
assert(isequal(g.SelectedObject, r1));          % le premier est choisi
assert(r1.Value == 1 && r2.Value == 0);
matlibre_declencher_controle(r2);
assert(r1.Value == 0 && r2.Value == 1);
assert(isequal(ev.OldValue, r1) && isequal(ev.NewValue, r2));
assert(strcmp(ev.EventName, 'SelectionChanged') && isequal(ev.Source, g));
% Le programme qui choisit ne lance pas SelectionChangedFcn.
clear ev;
g.SelectedObject = r1;
assert(r1.Value == 1 && r2.Value == 0);
assert(~exist('ev', 'var'));
r2.Value = 1;
assert(isequal(g.SelectedObject, r2) && r1.Value == 0);
% Une radio hors d'un groupe se coche et se décoche seule.
libre = uicontrol(f, 'Style', 'radiobutton');
matlibre_declencher_controle(libre);
matlibre_declencher_controle(libre);
assert(libre.Value == 0);

%% ----------------------------------------------- findobj, guidata, guihandles
tous = findobj(f);
assert(strcmp(class(tous), 'matlab.graphics.Graphics'));
assert(isequal(tous(1), f));
assert(numel(findobj(f, 'Style', 'pushbutton')) == 2);
assert(isequal(findobj(f, 'Tag', 'calcul'), b));
assert(isequal(findobj('Tag', 'calcul'), b));
assert(numel(findobj(f, 'Type', 'uicontrol', '-and', 'Style', 'radiobutton')) == 3);
assert(numel(findobj(f, '-not', 'Type', 'uicontrol')) == 2);   % la figure, le groupe
assert(numel(findobj(f, '-regexp', 'String', '^de')) == 1);
assert(numel(findobj(f, 'flat')) == 1);
assert(numel(findobj(g, '-depth', 1)) == 3);
assert(numel(findobj(g, '-property', 'SelectedObject')) == 1);
guidata(b, struct('compte', 3));
donnees = guidata(f);
assert(donnees.compte == 3);
assert(isempty(guidata(figure('Visible', 'off'))));
close(gcf);
poignees = guihandles(f);
assert(isequal(poignees.calcul, b));
% Un tracé dans la figure : l'axe revient, findobj le trouve.
figure(f);
plot(1:3);
assert(numel(findobj(f, 'Type', 'axes')) == 1);
assert(numel(findobj(f, 'Type', 'line')) == 1);

%% ------------------------------------------------ figure : ce que l'interface y ajoute
f.UserData = 42;
assert(get(f, 'UserData') == 42);
assert(strcmp(get(f, 'CloseRequestFcn'), 'closereq'));
assert(strcmp(get(f, 'SelectionType'), 'normal'));
h = figure('Visible', 'off', 'CloseRequestFcn', 'refus = 1;', 'UserData', 'u');
assert(strcmp(h.UserData, 'u'));
refus = 0;
statut = close(h);                       % CloseRequestFcn, et la figure reste
assert(refus == 1 && statut == 0 && ishghandle(h));
close(h, 'force');
assert(~ishghandle(h));
% clf efface aussi les contrôles.
figure(f);
clf;
assert(isempty(findobj(f, 'Type', 'uicontrol')));
close(f);
assert(~ishghandle(b));

%% ------------------------------------- ce que la relecture a fait trouver
% Deux poignées différentes ne sont pas égales ; les deux axes d'un
% plotyy non plus (ils ne diffèrent que par leur côté).
fr = figure('Visible', 'off');
b1 = uicontrol(fr);
b2 = uicontrol(fr);
assert(b1 ~= b2 && ~isequal(b1, b2));
% Une figure et un bouton réunis : la classe commune, et chaque élément
% garde la sienne — delete(x(2)) supprime le bouton, non la figure.
x = [fr; b1];
assert(strcmp(class(x), 'matlab.graphics.Graphics'));
assert(strcmp(class(x(2)), 'matlab.ui.control.UIControl'));
delete(x(2));
assert(ishghandle(fr) && ~ishghandle(b1));
% Un conteneur ne devient pas l'enfant de lui-même ni de son enfant.
p1 = uipanel(fr);
p2 = uipanel(p1);
for essai = {p1, p2}
    erreur = '';
    try
        p1.Parent = essai{1};
    catch err
        erreur = err.identifier;
    end
    assert(strcmp(erreur, 'MATLAB:hg:InvalidParent'));
end
% clf dont un DeleteFcn ferme la figure.
uicontrol(fr, 'DeleteFcn', 'close(gcbf)');
figure(fr);
clf;
assert(~ishghandle(fr));
% L'axe que le programme a demandé (gca) reste sous un uicontrol.
fa = figure('Visible', 'off');
ax = gca;
uicontrol(fa);
assert(ishghandle(ax));
plot(ax, 1:3);
assert(numel(findobj(fa, 'Type', 'line')) == 1);
close(fa);
[axy, ~, ~] = plotyy(1:3, 1:3, 1:3, [3 2 1]);
assert(axy(1) ~= axy(2) && ~isequal(axy(1), axy(2)));
close(gcf);

%% ---------------------------------------- ce que code-review a fait trouver
fc = figure('Visible', 'off');
bc = uicontrol(fc, 'Style', 'edit', 'String', 'abc');
x = [fc; bc];
texte = evalc('x(1)');                    % une figure d'un tableau mêlé s'affiche
assert(contains(texte, 'Figure'));
assert(isa(x(1), 'matlab.ui.Figure') && isa(x(2), 'matlab.ui.control.UIControl'));
assert(isequal(get(bc, {'String', 'Style'}), {'abc', 'edit'}));
assert(isequal(size(get([bc; bc], {'String', 'Style'})), [2 2]));
% clf(f) vise f, non la figure courante.
fd = figure('Visible', 'off');
uicontrol(fd, 'Tag', 'deux');
figure(fc);
clf(fd);
assert(isempty(findall(fd, 'Tag', 'deux')) && ishghandle(bc));
% Un bouton d'un groupe n'a pas de rappel à lui.
compte = 0;
g = uibuttongroup(fc);
r1 = uicontrol(g, 'Style', 'radiobutton', 'Callback', 'compte = compte + 1;');
r2 = uicontrol(g, 'Style', 'radiobutton', 'Callback', 'compte = compte + 1;');
matlibre_declencher_controle(r2);
matlibre_declencher_controle(r2);
assert(compte == 0 && r2.Value == 1);
% Le bouton choisi qui quitte son groupe n'y est plus choisi.
r2.Parent = fc;
assert(isempty(g.SelectedObject));
% Fermer la figure lance les DeleteFcn de ses contrôles.
fini = 0;
uicontrol(fd, 'DeleteFcn', 'fini = fini + 1;');
close(fd);
uicontrol(fc, 'DeleteFcn', 'fini = fini + 1;');
delete(fc);
assert(fini == 2);

%% ------------------------------------- findobj, UserData et couleurs (PR 12)
% Le UserData d'une figure est celui que range la figure (PR 12) ; celui
% d'un contrôle, le sien. findobj les trouve l'un et l'autre, et une
% couleur s'y cherche sous toutes ses formes.
fu = figure('Visible', 'off');
fu.UserData = 7;
bu = uicontrol(fu, 'UserData', 'mot', 'BackgroundColor', 'r');
assert(get(fu, 'UserData') == 7 && strcmp(bu.UserData, 'mot'));
assert(isequal(findobj(fu, 'UserData', 7), fu));
assert(isequal(findobj(fu, 'UserData', 'mot'), bu));
assert(isequal(findobj(fu, 'BackgroundColor', 'red'), bu));
assert(isequal(findobj(fu, 'BackgroundColor', [1 0 0]), bu));
plot(axes('Parent', fu), 1:3, 'r');
assert(numel(findobj(fu, 'Color', '#FF0000')) == 1);
close(fu);

%% ------------------------------------------------- attentes, sans bureau
% Sans fenêtre où cliquer, uiwait sans délai avertit et rend la main ;
% avec un délai, il attend ce délai. waitfor d'un objet absent, ou d'une
% propriété qui a déjà la valeur, rend la main aussitôt (doc de MATLAB).
f = figure('Visible', 'off');
lastwarn('');
uiwait(f);
[~, id] = lastwarn();
assert(strcmp(id, 'MatLibre:uiwait:NoDisplay'));
tic;
uiwait(f, 0.2);
assert(toc >= 0.15);
uiresume(f);                             % sans attente : sans effet
bascule = uicontrol(f, 'Style', 'togglebutton');
lastwarn('');
waitfor(bascule, 'Value', 0);
assert(isempty(lastwarn()));
waitfor(bascule, 'Value', 1);
[~, id] = lastwarn();
assert(strcmp(id, 'MatLibre:waitfor:NoDisplay'));
close(f);
lastwarn('');
waitfor(f);
uiwait(f);
assert(isempty(lastwarn()));

%% ------------------------------------------------------- boîtes standard
% Des figures faites de contrôles, comme dans MATLAB ; sans bureau, le
% message s'écrit sur la sortie. Titres et messages par défaut : pages
% errordlg, warndlg, helpdlg.
texte = evalc('e = errordlg(''Fichier introuvable'');');
assert(contains(texte, 'Error Dialog') && contains(texte, 'Fichier introuvable'));
assert(strcmp(class(e), 'matlab.ui.Figure') && strcmp(e.Name, 'Error Dialog'));
assert(numel(findall(e, 'Style', 'pushbutton')) == 1);
evalc('w = warndlg();');
assert(strcmp(w.Name, 'Warning Dialog'));
evalc('h1 = helpdlg(''un'', ''Aide''); h2 = helpdlg(''deux'', ''Aide'');');
assert(isequal(h1, h2));                 % la boîte de même titre est reprise
evalc('m1 = msgbox(''a'', ''T''); m2 = msgbox(''b'', ''T'', ''modal'');');
% 'modal' modifie la plus récente boîte de même titre (page errordlg).
assert(isequal(m1, m2) && ishghandle(m2));
texteBoite = findall(m2, 'Tag', 'MessageBox');
assert(strcmp(get(texteBoite, 'String'), 'b'));
lastwarn('');
uiwait(m2);                              % une boîte : pas d'avertissement
assert(isempty(lastwarn()));
b = findall(m2, 'Style', 'pushbutton');
matlibre_declencher_controle(b);         % OK ferme la boîte
assert(~ishghandle(m2));
close(e, w, h1);
j = waitbar(0, 'Calcul...');
for k = 1:4
    waitbar(k / 4, j, sprintf('Etape %d', k));
end
waitbar(0.5);
assert(get(findall(j, 'Tag', 'WaitbarAxes'), 'Value') == 0.5);
% Les boîtes cachent leur poignée : « close all » les laisse.
figure('Visible', 'off');
close all
assert(ishghandle(j) && strcmp(get(j, 'Tag'), 'TMWWaitbar'));
waitbar(0.6, j, '');
assert(strcmp(get(findall(j, 'Tag', 'WaitbarMessage'), 'String'), ''));
close(j);
annule = 0;
j = waitbar(0, 'x', 'CreateCancelBtn', 'annule = annule + 1;');
close(j);                                % CloseRequestFcn : le rappel, pas la fermeture
assert(annule == 1 && ishghandle(j));
delete(j);
% Les boîtes modales : sans bureau ni terminal, une erreur claire plutôt
% qu'une réponse que personne n'a donnée.
if ~matlibre_terminal()
    for appel = {@() questdlg('Continuer ?'), @() inputdlg('Nom'), ...
                 @() listdlg('ListString', {'a', 'b'}), @() uigetfile('*.m'), ...
                 @() uiputfile('*.m'), @() uigetdir()}
        erreur = '';
        try
            appel{1}();
        catch err
            erreur = err.identifier;
        end
        assert(strcmp(erreur, 'MatLibre:dialog:NoDisplay'));
    end
end
[filtres, dossier, nom] = matlibre_filtres_fichiers({'*.m', 'Code'; '*.txt', 'Texte'}, ...
                                                    fullfile('a', 'b.txt'));
assert(isequal(filtres(:, 1)', {'*.m', '*.txt', '*.*'}));
assert(strcmp(dossier, 'a') && strcmp(nom, 'b.txt'));
[filtres, dossier] = matlibre_filtres_fichiers(fullfile('..', '*.m'), '');
assert(strcmp(filtres{1, 1}, '*.m') && strcmp(dossier, '..'));
[filtres, ~, nom] = matlibre_filtres_fichiers('icone.png', '');
assert(strcmp(filtres{1, 1}, '*.png') && strcmp(nom, 'icone.png'));

disp('controles : toutes les verifications passent');

function rappelCompteur(source, evenement, valeur)
%RAPPELCOMPTEUR Un rappel en cellule : la source, l'événement, puis l'argument.
    assert(strcmp(get(source, 'Type'), 'uicontrol'));
    assert(strcmp(evenement.EventName, 'Action'));
    assignin('base', 'compteurRappel', valeur);
end
