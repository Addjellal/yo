% test_uifigure_molette.m — « uiknob » et le curseur à deux pouces, sans
% fenêtre à l'écran. Les valeurs attendues viennent des pages uiknob, Knob,
% DiscreteKnob et RangeSlider de MathWorks.
disp('--- uiknob, uislider range ---');
close all force
global traceApp                     %#ok<GVMIS>

%% ------------------------------------------------------- le bouton gradué
k = uiknob;                         % sans parent : une fenetre neuve
f = k.Parent;
assert(isa(k, 'matlab.ui.control.Knob') && strcmp(k.Type, 'uiknob'));
assert(isequal(k.Position, [100 100 60 60]) && isequal(k.Limits, [0 100]) && k.Value == 0);
assert(isequal(k.MajorTicks, 0:10:100) && max(abs(k.MinorTicks - (0:2.5:100))) < 1e-9);
assert(isequal(k.MajorTickLabels(1:3), {'0', '10', '20'}));
assert(strcmp(k.MajorTicksMode, 'auto') && strcmp(k.MinorTicksMode, 'auto'));
assert(~isprop(k, 'Step') && ~isprop(k, 'Orientation') && ~isprop(k, 'BackgroundColor'));
k.Limits = [-10 10];
k.Value = 5;
assert(k.Value == 5);
k.Limits = [6 10];
assert(k.Value == 6, 'Limits ramene Value');
k.Limits = [0 5];
assert(k.Value == 5);
refuse(@() set(k, 'Value', 7));
refuse(@() set(k, 'Value', [1 2]));
refuse(@() set(k, 'Limits', [5 5]));
k.MajorTicks = [0 5];
assert(strcmp(k.MajorTicksMode, 'manual') && isequal(k.MajorTickLabels, {'0', '5'}));
k.MajorTickLabels = {'min', 'max'};
assert(strcmp(k.MajorTickLabelsMode, 'manual'));

traceApp = {};
k.ValueChangedFcn = @noter;
k.ValueChangingFcn = @noter;
geste(k, 2, 'changing');
assert(k.Value == 5 && traceApp{1}.Value == 2 && strcmp(traceApp{1}.EventName, 'ValueChanging'));
geste(k, 3.25);
e = traceApp{2};
assert(k.Value == 3.25 && e.Value == 3.25 && e.PreviousValue == 5 && isequal(e.Source, k));
geste(k, 3.25);
assert(numel(traceApp) == 2);
geste(k, 1, 'changing');
geste(k, 3.25, 'changing');
assert(numel(traceApp) == 4 && traceApp{4}.Value == 3.25, 'revenir au depart se dit aussi');
geste(k, 9);
assert(k.Value == 5, 'le bouton bute a sa limite');

%% ---------------------------------------------------- le bouton à positions
d = uiknob(f, "discrete");
assert(isa(d, 'matlab.ui.control.DiscreteKnob') && strcmp(d.Type, 'uidiscreteknob'));
assert(isequal(d.Position, [100 100 60 60]) && strcmp(d.Value, 'Off') && d.ValueIndex == 1);
assert(isequal(d.Items, {'Off', 'Low', 'Medium', 'High'}) && isempty(d.ItemsData));
assert(~isprop(d, 'Limits') && ~isprop(d, 'ValueChangingFcn'));
d.Items = ["Cold" "Warm" "Hot"];
d.ItemsData = [32 80 212];
assert(d.Value == 32);
d.Value = 212;
assert(d.ValueIndex == 3);
refuse(@() set(d, 'Value', 'Hot'));
refuse(@() set(d, 'Items', {'seul'}));
refuse(@() set(d, 'ValueIndex', 4));
traceApp = {};
d.ValueChangedFcn = @noter;
geste(d, 2);                        % la deuxieme position
e = traceApp{1};
assert(d.Value == 80 && e.Value == 80 && e.PreviousValue == 212);
assert(e.ValueIndex == 2 && e.PreviousValueIndex == 3);
geste(d, 2);
assert(numel(traceApp) == 1);
d.ItemsData = [32 80];              % la troisieme n'est plus presentee
geste(d, 3);
assert(d.Value == 80);
s = uiswitch(f, 'ValueChangedFcn', @noter);
geste(s, 2);
assert(traceApp{2}.ValueIndex == 2 && traceApp{2}.PreviousValueIndex == 1);

%% --------------------------------------------------- le curseur à deux pouces
r = uislider(f, 'range');
assert(isa(r, 'matlab.ui.control.RangeSlider') && strcmp(r.Type, 'uirangeslider'));
assert(isequal(r.Value, [0 100]) && isequal(r.Limits, [0 100]) && r.Step == 0.1);
assert(isequal(r.Position, [100 100 150 3]) && isequal(r.MajorTicks, 0:20:100));
r.Value = [20 70];
r.Limits = [50 100];
assert(isequal(r.Value, [50 70]), 'l''exemple de la page');
r.Limits = [0 60];
assert(isequal(r.Value, [50 60]));
refuse(@() set(r, 'Value', 30));
refuse(@() set(r, 'Value', [30 70]));
refuse(@() set(r, 'Value', [10 20 30]));
r.Limits = [0 100];
r.Step = 4;
assert(strcmp(r.StepMode, 'manual'));
traceApp = {};
r.ValueChangedFcn = @noter;
r.ValueChangingFcn = @noter;
geste(r, [9 61], 'changing');
assert(isequal(traceApp{1}.Value, [8 60]) && isequal(r.Value, [50 60]));
geste(r, [9 61]);
assert(isequal(r.Value, [8 60]) && isequal(traceApp{2}.PreviousValue, [50 60]));
geste(r, 40);
assert(isequal(r.Value, [8 60]));
r = uislider(f, 'range', 'Orientation', 'vertical', 'Value', [2 3], 'Limits', [0 5]);
assert(isequal(r.Value, [2 3]) && isequal(r.Position, [100 100 3 150]));
s = uispinner(f, 'Value', 4, 'ValueChangingFcn', @noter);
traceApp = {};
geste(s, 5, 'changing');
geste(s, 4, 'changing');
assert(numel(traceApp) == 2 && traceApp{2}.Value == 4 && s.Value == 4);
s = uislider(f, 'Value', 20, 'ValueChangingFcn', @noter);
geste(s, 20, 'changing');
assert(numel(traceApp) == 3 && traceApp{3}.Value == 20);
s = uislider(f, 'slider');
assert(strcmp(s.Type, 'uislider') && isscalar(s.Value));

%% ---------------------------------------------------------- dans une grille
g = uigridlayout(f, [1 2], 'RowHeight', {'fit'}, 'ColumnWidth', {'fit', '1x'});
k = uiknob(g);
assert(k.Position(3) > 60 && k.Position(4) > 60, 'la place des textes est comptee');
assert(contains(evalc('k'), 'Knob with properties'));
close(f);
disp('uiknob, uislider range : toutes les verifications passent');

function geste(h, varargin)
%GESTE Ce que l'utilisateur ferait dans la fenêtre.
    matlibre_declencher_controle(h, varargin{:});
end

function noter(~, e)
    global traceApp                 %#ok<GVMIS>
    traceApp{end + 1} = e;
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
