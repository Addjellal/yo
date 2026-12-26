% test_uifigure_barres.m — « uitoolbar », « uipushtool » et « uitoggletool »,
% sans fenêtre à l'écran. Les valeurs attendues viennent des pages uitoolbar,
% Toolbar, uipushtool, PushTool, uitoggletool et ToggleTool de MathWorks.
disp('--- uitoolbar, uipushtool, uitoggletool ---');
close all force
global traceApp                     %#ok<GVMIS>

%% ------------------------------------------------- dans une figure ordinaire
p = uipushtool;                     % ni figure ni barre : l'une et l'autre
b = p.Parent;
f = b.Parent;
assert(isa(p, 'matlab.ui.container.toolbar.PushTool') && strcmp(p.Type, 'uipushtool'));
assert(isa(b, 'matlab.ui.container.Toolbar') && strcmp(b.Type, 'uitoolbar'));
assert(isequal(f, gcf));
t = uitoggletool;                   % la barre de la figure courante
assert(isa(t, 'matlab.ui.container.toolbar.ToggleTool') && strcmp(t.Type, 'uitoggletool'));
assert(isequal(t.Parent, b) && isequal(uitoolbar().Parent, f), 'une barre de plus');
assert(numel(findall(f, 'Type', 'uitoolbar')) == 2);
for h = {p, t}
    h = h{1};                       %#ok<FXSET>
    assert(isempty(h.Icon) && isempty(h.CData) && isempty(h.Tooltip));
    assert(strcmp(h.Separator, 'off') && strcmp(h.Enable, 'on') && strcmp(h.Visible, 'on'));
    assert(isequal(h.ClickedCallback, '') && strcmp(h.HitTest, 'on'));
end
assert(strcmp(t.State, 'off') && isequal(t.OnCallback, '') && isequal(t.OffCallback, ''));
refuse(@() p.State);
refuse(@() p.Position);
refuse(@() b.Tooltip);
close(f);
assert(~isvalid(p) && ~isvalid(b));

%% -------------------------------------------------------- l'ordre des outils
f = uifigure;
b = uitoolbar(f);
p = uipushtool(b);
t = uitoggletool(b);
assert(isequal(b.Children, [t; p]), 'le plus a droite en tete');
assert(contains(evalc('disp(b.Children)'), 'ToggleTool'));
b.Children = flipud(b.Children);
assert(isequal(b.Children, [p; t]));
refuse(@() set(b, 'Children', p));
c = uitoolbar(f, 'BackgroundColor', 'red', 'Tag', 'autre');
assert(isequal(c.BackgroundColor, [1 0 0]) && isempty(c.Children));
p.Parent = c;                       % « move an existing tool to a different tool bar »
assert(isequal(c.Children, p) && isequal(b.Children, t));
refuse(@() uipushtool(f));
refuse(@() uipushtool(uipanel(f)));
refuse(@() uibutton(b));
refuse(@() uitoolbar(uipanel(f)));
refuse(@() uicontrol(b));

%% ----------------------------------------------------------------- l'image
bleu = cat(3, zeros(16), zeros(16), ones(16));
t.Icon = bleu;
assert(isequal(t.Icon, bleu) && isempty(t.CData));
t.CData = uint8(255 * bleu);
assert(isa(t.CData, 'uint8') && isequal(t.Icon, bleu));
refuse(@() set(t, 'Icon', ones(16)));
refuse(@() set(t, 'CData', ones(16, 16, 2)));
refuse(@() set(t, 'CData', {}));
assert(isequal(t.Icon, bleu));
t.Icon = "peppers.png";
assert(ischar(t.Icon) && strcmp(t.Icon, 'peppers.png'));
t.TooltipString = 'Bulle';          % le nom d'avant
assert(strcmp(t.Tooltip, 'Bulle') && ~any(strcmp(fieldnames(get(t)), 'TooltipString')));
t.Separator = true;
assert(strcmp(t.Separator, 'on'));

%% ------------------------------------------------------------- les rappels
t.OnCallback = {@noter, 'on'};
t.OffCallback = {@noter, 'off'};
t.ClickedCallback = {@noter, 'clic'};
traceApp = {};
geste(t);
assert(strcmp(t.State, 'on') && isequal(traceApp, {'on', 'clic'}));
geste(t);
assert(strcmp(t.State, 'off') && isequal(traceApp, {'on', 'clic', 'off', 'clic'}));
traceApp = {};
t.State = 'on';                     % « Changing the state causes [...] OnCallback »
t.State = 'on';
t.State = false;
assert(isequal(traceApp, {'on', 'off'}), 'le programme aussi, quand l''etat change');
t.Enable = 'off';
geste(t);
assert(strcmp(t.State, 'off') && numel(traceApp) == 2, 'grise, il ne repond pas');
global sourceApp                    %#ok<GVMIS,TLEV>
p.ClickedCallback = @garder;
geste(p);
assert(isequal(sourceApp, p));
traceApp = {};
u = uitoggletool(c, 'OnCallback', {@noter, 'on'}, 'State', 'on');
assert(strcmp(u.State, 'on') && isempty(traceApp), 'naitre enfonce ne lance rien');
u.OnCallback = @(h, ~) delete(h);
u.State = 'off';
u.ClickedCallback = {@noter, 'clic'};
geste(u);
assert(~isvalid(u) && isempty(traceApp), 'l''outil supprime par son rappel se tait');
u = uitoggletool(b, 'OnCallback', @(h, ~) delete(h));
u.State = 'on';
assert(~isvalid(u) && isvalid(t), 'ou quand le programme change State');
assert(contains(evalc('t'), 'ToggleTool') && contains(evalc('t'), 'OnCallback'));
delete(c);
assert(~isvalid(p) && isvalid(t));
close(f);

%% ------------------------------------------ les icones en pixels d'un bouton
f = uifigure;
h = uibutton(f, 'Icon', bleu);
assert(isequal(h.Icon, bleu));
refuse(@() set(h, 'Icon', ones(4, 4)));
close(f);
disp('uitoolbar, uipushtool, uitoggletool : toutes les verifications passent');

function geste(h, varargin)
%GESTE Ce que l'utilisateur ferait dans la fenêtre.
    matlibre_declencher_controle(h, varargin{:});
end

function noter(~, ~, mot)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = mot;
end

function garder(h, ~)
    global sourceApp                %#ok<GVMIS>
    sourceApp = h;
end

function refuse(f)
%REFUSE Vérifie que F lève une erreur.
    leve = false;
    try
        f();
    catch
        leve = true;
    end
    assert(leve, 'erreur attendue : %s', func2str(f));
end
