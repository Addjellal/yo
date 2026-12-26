% test_uifigure_styles.m — « uistyle », « addStyle », « removeStyle » et
% StyleConfigurations, d'après leurs pages chez MathWorks.
f = uifigure('Visible', 'off');

% --- le style lui-même ------------------------------------------------------
s = uistyle;
assert(isa(s, 'matlab.ui.style.Style'));
assert(isequal(properties(s), {'BackgroundColor'; 'FontColor'; 'FontName'; 'FontWeight'; ...
    'FontAngle'; 'HorizontalAlignment'; 'HorizontalClipping'; 'Interpreter'; 'Icon'; ...
    'IconAlignment'}));
assert(isempty(s.BackgroundColor) && isempty(s.FontWeight) && isempty(s.Icon));
s.BackgroundColor = 'red';
assert(isequal(s.BackgroundColor, [1 0 0]));
s = uistyle(FontColor="#F80", fontweight="bold", Interpreter="TeX");
assert(max(abs(s.FontColor - [1 136/255 0])) < 1e-3);
assert(strcmp(s.FontWeight, 'bold') && strcmp(s.Interpreter, 'tex'));
s.FontColor = [];
assert(isempty(s.FontColor));
assert(refuse(@() uistyle('FontWeight', 'gras')));
assert(refuse(@() uistyle('BackgroundColor', 'zut')));
assert(refuse(@() uistyle('Nimporte', 1)));
assert(refuse(@() uistyle('FontWeight')));

% --- un tableau : les exemples des pages addStyle et removeStyle -------------
t = uitable(f, 'Data', reshape(-24:24, 7, 7));
C = t.StyleConfigurations;
assert(istable(C) && isequal(size(C), [0 3]));
assert(isequal(C.Properties.VariableNames, {'Target', 'TargetIndex', 'Style'}));
[lig, col] = find(t.Data < 0);
s1 = uistyle('BackgroundColor', 'cyan');
addStyle(t, s1, 'column', [1 3 5])
s2 = uistyle('FontColor', 'red', 'FontWeight', 'bold');
addStyle(t, s2, 'cell', [lig, col])
addStyle(t, uistyle('BackgroundColor', 'green'), "row", [3 4])
addStyle(t, s1, 'column', 7)
C = t.StyleConfigurations;
assert(isequal(cellstr(C.Target), {'column'; 'cell'; 'row'; 'column'}));
assert(isequal(C.TargetIndex{1}, [1 3 5]) && C.TargetIndex{4} == 7);
assert(isequal(size(C.TargetIndex{2}), [24 2]));
assert(isequal(C.Style(3).BackgroundColor, [0 1 0]));
s1.BackgroundColor = 'black';                      % le style posé ne suit pas
assert(isequal(t.StyleConfigurations.Style(1).BackgroundColor, [0 1 1]));
texte = evalc('disp(t.StyleConfigurations)');
assert(contains(texte, 'matlab.ui.style.Style') && contains(texte, '{'));
removeStyle(t, [1 3 4])
C = t.StyleConfigurations;
assert(height(C) == 1 && strcmp(char(C.Target), 'cell'));
addStyle(t, s2)
assert(strcmp(char(t.StyleConfigurations.Target(2)), 'table'));
assert(isempty(t.StyleConfigurations.TargetIndex{2}));
assert(refuse(@() removeStyle(t, 3)));
removeStyle(t)
assert(height(t.StyleConfigurations) == 0);
assert(refuse(@() set(t, 'StyleConfigurations', [])));
assert(refuse(@() addStyle(t, s2, 'node', 1)));
assert(refuse(@() addStyle(t, s2, 'row')));
assert(refuse(@() addStyle(t, s2, 'row', 0)));
assert(refuse(@() addStyle(t, s2, 'cell', [1 2 3])));
assert(refuse(@() addStyle(t, s2, 'column', 'Var1')));
assert(refuse(@() addStyle(t, 'red')));

% Par le nom d'une variable.
t.Data = table([1; 2], [3; 4], 'VariableNames', {'Annee', 'Total'});
addStyle(t, s2, "column", "Total")
addStyle(t, s2, 'column', {'Annee', 'Total'})
assert(isequal(t.StyleConfigurations.TargetIndex{1}, 'Total'));
assert(refuse(@() addStyle(t, s2, 'column', 'Absente')));

% --- un arbre -----------------------------------------------------------------
a = uitree(f);
n1 = uitreenode(a, 'Text', 'Fruits');
n11 = uitreenode(n1, 'Text', 'Banane');
n2 = uitreenode(a, 'Text', 'Legumes');
addStyle(a, s2, 'level', 2)
addStyle(a, s2, 'node', [n2 n11])
addStyle(a, s2, 'subtree', n1)
addStyle(a, s2)
C = a.StyleConfigurations;
assert(isequal(cellstr(C.Target), {'level'; 'node'; 'subtree'; 'tree'}));
assert(numel(C.TargetIndex{2}) == 2 && isequal(C.TargetIndex{2}(2), n11));
assert(refuse(@() addStyle(a, s2, 'node', 1)));

% --- des listes -----------------------------------------------------------------
l = uilistbox(f, 'Items', {'a', 'b', 'c'});
addStyle(l, s2, 'item', [1 3])
addStyle(l, s2)
assert(isequal(cellstr(l.StyleConfigurations.Target), {'item'; 'listbox'}));
d = uidropdown(f, 'Items', {'a', 'b'});
addStyle(d, s2, 'item', 2)
addStyle(d, s2, 'dropdown', '')
assert(isequal(cellstr(d.StyleConfigurations.Target), {'item'; 'dropdown'}));

% Ailleurs, un style se refuse.
assert(refuse(@() addStyle(uibutton(f), s2)));
g = figure('Visible', 'off');
assert(refuse(@() addStyle(uitable(g), s2)));
close(g);
close(f);
disp('uistyle : toutes les verifications passent');

function r = refuse(action)
    r = false;
    try
        action();
    catch
        r = true;
    end
end
