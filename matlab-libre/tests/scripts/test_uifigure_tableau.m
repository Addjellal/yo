% test_uifigure_tableau.m — « uitable » : données et formats, correction
% d'une case, sélection, et leurs rappels, d'après les pages Table
% Properties et « Format Tabular Data in Apps » de MathWorks.
global vu
f = uifigure('Visible', 'off');
geste = @(h, varargin) matlibre_declencher_controle(h, varargin{:});

% --- les valeurs par défaut -------------------------------------------------
t = uitable(f);
assert(isempty(t.Data) && isempty(t.Selection) && isempty(t.DisplaySelection));
assert(strcmp(t.SelectionType, 'cell') && t.Multiselect && t.RowStriping);
assert(isempty(t.ColumnEditable) && iscell(t.ColumnFormat) && isempty(t.ColumnFormat));
assert(isequal(t.BackgroundColor, [1 1 1; 0.94 0.94 0.94]));
assert(strcmp(t.ColumnName, 'numbered') && strcmp(t.RowName, 'numbered'));
assert(strcmp(t.ColumnWidth, 'auto'));

% --- une matrice qu'on corrige ----------------------------------------------
t.Data = [1 2.5; 3 4];
t.CellEditCallback = @retenir;
geste(t, 'edit', [1 1], '9');
assert(isempty(vu) && t.Data(1, 1) == 1);          % ColumnEditable est vide
t.ColumnEditable = [false true];
geste(t, 'edit', [1 1], '9');
assert(isempty(vu) && t.Data(1, 1) == 1);
geste(t, 'edit', [2 2], '7.25');
assert(isequal(t.Data, [1 2.5; 3 7.25]));
e = vu;
assert(strcmp(class(e), 'matlab.ui.eventdata.CellEditData'));
assert(isequal(e.Indices, [2 2]) && isequal(e.DisplayIndices, [2 2]));
assert(e.PreviousData == 4 && strcmp(e.EditData, '7.25') && e.NewData == 7.25);
assert(isempty(e.Error) && strcmp(e.EventName, 'CellEdit') && isequal(e.Source, t));
assert(isequal(t.DisplayData, t.Data));
vu = [];
geste(t, 'edit', [2 2], '7.25');                   % rien n'a changé
assert(isempty(vu));
geste(t, 'edit', [2 2], 'abc');                    % « NaN values that display »
assert(isnan(t.Data(2, 2)) && isnan(vu.NewData) && strcmp(vu.EditData, 'abc'));
t.ColumnEditable = true;
geste(t, 'edit', [1 1], '9');
assert(t.Data(1, 1) == 9);
geste(t, 'edit', [3 1], '9');                      % hors du tableau
assert(isequal(size(t.Data), [2 2]));

% Le rappel de la page : « pi » se convertit dans CellEditCallback.
t.Data = [1 2];
t.CellEditCallback = @convertir;
geste(t, 'edit', [1 2], 'pi');
assert(t.Data(2) == pi);

% Un entier ne garde pas NaN : la case revient, et Error le dit.
t.Data = int8([1 2]);
t.CellEditCallback = @retenir;
geste(t, 'edit', [1 1], 'x');
assert(isequal(t.Data, int8([1 2])) && isempty(vu.NewData) && ~isempty(vu.Error));
geste(t, 'edit', [1 1], '5');
assert(isequal(t.Data, int8([5 2])) && isa(vu.NewData, 'int8'));
t.CellEditCallback = '';
geste(t, 'edit', [1 1], 'x');
assert(isequal(t.Data, int8([5 2])));

% --- des logiques : des cases à cocher --------------------------------------
t.CellEditCallback = @retenir;
t.Data = [true false];
vu = [];
geste(t, 'edit', [1 2], 'true');                   % on ne tape pas dans une case
assert(isempty(vu) && ~t.Data(2));
geste(t, 'edit', [1 2], true);
assert(isequal(t.Data, [true true]) && islogical(t.Data) && isequal(vu.EditData, true));

% --- une cellule, et ses formats --------------------------------------------
t.Data = {'Andrew' 31 'Male' 'Choose'; 'Bob' 41 'Male' 'Choose'};
t.ColumnFormat = {[] [] [] {'group 1' 'group 2'}};
assert(isequal(t.ColumnFormat{4}, {'group 1' 'group 2'}));
geste(t, 'edit', [1 4], 'group 2');
geste(t, 'edit', [2 4], 'group 3');                % « enters text to create a new item »
geste(t, 'edit', [1 2], '32');
geste(t, 'edit', [2 1], 'Anne');
assert(isequal(t.Data, {'Andrew' 32 'Male' 'group 2'; 'Anne' 41 'Male' 'group 3'}));
t.Data = {1, 2, true, 4};
t.ColumnFormat = {'char', 'numeric', 'logical', 'bank'};
geste(t, 'edit', [1 1], 'un');
geste(t, 'edit', [1 2], '3');
geste(t, 'edit', [1 3], false);
geste(t, 'edit', [1 4], '2.345');
assert(isequal(t.Data, {'un', 3, false, 2.345}));
t.ColumnFormat = {};
t.Data = ["a" "b"];
geste(t, 'edit', [1 2], 'c');
assert(isequal(t.Data, ["a" "c"]));

% --- une table ----------------------------------------------------------------
T = table([1; 2], {'a'; 'b'}, categorical({'x'; 'y'}), [true; false], ...
          [1 2; 3 4], seconds([1; 2]), 'VariableNames', {'N', 'Nom', 'C', 'L', 'M', 'D'});
T.Date = datetime([2016 1 17; 2017 1 20], 'Format', 'MM/dd/uuuu');
t.Data = T;
assert(isequal(t.ColumnName(:), {'N'; 'Nom'; 'C'; 'L'; 'M'; 'D'; 'Date'}));
geste(t, 'edit', [1 1], '8');
geste(t, 'edit', [2 2], 'bb');
geste(t, 'edit', [1 3], 'y');
geste(t, 'edit', [2 3], 'z');                      % une catégorie de plus
geste(t, 'edit', [2 4], true);
geste(t, 'edit', [1 7], '02/03/2018');
assert(isequal(t.Data.N, [8; 2]) && isequal(t.Data.Nom, {'a'; 'bb'}));
assert(isequal(cellstr(t.Data.C), {'y'; 'z'}) && isequal(t.Data.L, [true; true]));
assert(t.Data.Date(1) == datetime(2018, 2, 3));
geste(t, 'edit', [2 7], '31/12/2018');             % « the value displayed is NaT »
assert(isnat(t.Data.Date(2)) && ~isnat(t.Data.Date(1)));
vu = [];
geste(t, 'edit', [1 5], '9');                      % plusieurs colonnes : figée
geste(t, 'edit', [1 6], '9');                      % une durée aussi
assert(isempty(vu) && isequal(t.Data.M, [1 2; 3 4]));
lastwarn('');
s = warning('off', 'all');
t.ColumnFormat = {'char'};
warning(s);
assert(contains(lastwarn, 'ColumnFormat'));
t.ColumnName = {'Un', 'Deux'};
assert(isequal(t.ColumnName, {'Un'; 'Deux'}) && strcmp(t.Data.Properties.VariableNames{1}, 'N'));

% --- DisplayDataChangedFcn ------------------------------------------------------
u = uitable(f, 'Data', table([1; 2], 'VariableNames', {'V'}), 'ColumnEditable', true, ...
            'DisplayDataChangedFcn', @retenir);
geste(u, 'edit', [2 1], '5');
assert(strcmp(vu.EventName, 'DisplayDataChanged') && strcmp(vu.Interaction, 'edit'));
assert(vu.InteractionColumn == 1 && strcmp(vu.InteractionVariable, 'V'));

% --- la sélection -----------------------------------------------------------------
v = uitable(f, 'Selection', [2 1; 1 3], 'Data', magic(4), 'SelectionChangedFcn', @retenir);
assert(isequal(v.Selection, [2 1; 1 3]));
geste(v, 'cells', [3 2; 1 1]);
assert(isequal(v.Selection, [1 1; 3 2]) && isequal(vu.Selection, [1 1; 3 2]));
assert(isequal(vu.PreviousSelection, [2 1; 1 3]) && strcmp(vu.SelectionType, 'cell'));
assert(strcmp(class(vu), 'matlab.ui.eventdata.TableSelectionChangedData'));
vu = [];
geste(v, 'cells', [1 1; 3 2]);
assert(isempty(vu));
v.SelectionChangedFcn = '';
v.CellSelectionCallback = @retenir;
geste(v, 'cells', [2 2]);
assert(isequal(vu.Indices, [2 2]) && strcmp(vu.EventName, 'CellSelection'));
v.SelectionType = 'row';
assert(isempty(v.Selection));
v.Selection = [1; 3];
assert(isequal(v.Selection, [1 3]));               % « stores the value as a row vector »
geste(v, 'cells', 2);
assert(isequal(v.Selection, 2) && isequal(vu.Indices, [2 1; 2 2; 2 3; 2 4]));
v.Multiselect = 'off';
v.SelectionType = 'column';
v.Selection = 4;
assert(refuse(@() set(v, 'Selection', [1 2])));
assert(refuse(@() set(v, 'Selection', 1.5)));
v.SelectionType = 'cell';
v.Selection = [3 2];
assert(refuse(@() set(v, 'Selection', [1 2; 3 4])));

% --- les colonnes triées ------------------------------------------------------------
% Les exemples de la page Table : DisplayData change, Data non, et la ligne
% triée qu'on choisit se dit [3 1; 3 2] dans Selection.
r = uitable(f, 'Data', [4 9; 7 1; 2 3], 'ColumnSortable', true, ...
            'DisplayDataChangedFcn', @retenir);
geste(r, 'sort', 1);
assert(isequal(r.DisplayData, [2 3; 4 9; 7 1]) && isequal(r.Data, [4 9; 7 1; 2 3]));
assert(strcmp(vu.Interaction, 'sort') && vu.InteractionColumn == 1);
assert(vu.InteractionDisplayColumn == 1 && isequal(vu.InteractionVariable, ''));
r.SelectionChangedFcn = @retenir;
geste(r, 'cells', [3 1; 3 2]);
assert(isequal(r.Selection, [3 1; 3 2]) && isequal(r.DisplaySelection, [1 1; 1 2]));
assert(isequal(vu.Selection, [3 1; 3 2]) && isequal(vu.DisplaySelection, [1 1; 1 2]));
assert(isempty(vu.PreviousDisplaySelection));
geste(r, 'sort', 1);                               % décroissant
assert(isequal(r.DisplayData, [7 1; 4 9; 2 3]));
assert(isequal(vu.DisplaySelection, [3 1; 3 2]));
assert(isequal(vu.PreviousDisplaySelection, [1 1; 1 2]));
geste(r, 'sort', 1);                               % comme dans Data
assert(isequal(r.DisplayData, r.Data));
geste(r, 'sort', 2);
geste(r, 'sort', 1);                               % une autre colonne repart en croissant
assert(isequal(r.DisplayData, [2 3; 4 9; 7 1]));
r.SelectionType = 'row';
r.Selection = [1 2];
assert(isequal(r.Selection, [1 2]) && isequal(r.DisplaySelection, [2 3]));

% Une correction : Indices compte dans Data, DisplayIndices à l'écran, et la
% ligne reste où elle est.
r.ColumnEditable = true;
r.CellEditCallback = @retenir;
r.DisplayDataChangedFcn = '';
geste(r, 'edit', [3 2], '50');
assert(isequal(vu.Indices, [3 2]) && isequal(vu.DisplayIndices, [1 2]));
assert(isequal(r.Data, [4 9; 7 1; 2 50]) && isequal(r.DisplayData, [2 50; 4 9; 7 1]));
geste(r, 'edit', [3 1], '100');
assert(isequal(r.DisplayData, [100 50; 4 9; 7 1]));
r.Data = [3; 1];                                   % ce que le programme écrit
assert(isequal(r.DisplayData, [3; 1]));

% ColumnSortable colonne par colonne.
r.Data = [2 2 2; 1 1 1];
r.ColumnSortable = [false true];
geste(r, 'sort', 1);
geste(r, 'sort', 3);
geste(r, 'sort', 9);
assert(isequal(r.DisplayData, r.Data));
geste(r, 'sort', 2);
assert(isequal(r.DisplayData, [1 1 1; 2 2 2]));
r.ColumnSortable = [];
geste(r, 'sort', 2);
assert(isequal(r.DisplayData, [1 1 1; 2 2 2]));

% « only columns with uniform data types are sortable ».
r.ColumnSortable = true;
r.Data = {3, 'b', 1; [], 'a', 'x'; 1, 'c', 2};
geste(r, 'sort', 3);
assert(isequal(r.DisplayData, r.Data));
geste(r, 'sort', 2);
assert(isequal(r.DisplayData(:, 2), {'a'; 'b'; 'c'}));
geste(r, 'sort', 1);
assert(isequal(r.DisplayData(:, 1), {1; 3; []}));

% Triée puis corrigée en deux sortes, une colonne rend encore l'ordre de Data.
r.ColumnEditable = true;
r.Data = {3; []; 1};
geste(r, 'sort', 1);
geste(r, 'edit', [2 1], 'cinq');
assert(ischar(r.Data{2}) && isequal(r.DisplayData, r.Data([3 1 2])));
geste(r, 'sort', 1);
assert(isequal(r.DisplayData, r.Data));
geste(r, 'sort', 1);                               % et ne se trie plus
assert(isequal(r.DisplayData, r.Data));

% Une table : ses lignes nommées, ses dates, ses catégories, ses logiques.
T = table([2; 1; 3], datetime(2024, [3; 1; 2], 1), categorical({'b'; 'c'; 'a'}), ...
          [true; false; true], [1 2; 3 4; 5 6], ["x"; "w"; "v"], ...
          'VariableNames', {'N', 'D', 'C', 'L', 'M', 'S'}, 'RowNames', {'r1', 'r2', 'r3'});
r.Data = T;
r.DisplayDataChangedFcn = @retenir;
geste(r, 'sort', 2);
assert(istable(r.DisplayData) && isequal(r.DisplayData, T([2 3 1], :)));
assert(isequal(vu.DisplayRowName, {'r2'; 'r3'; 'r1'}));
assert(strcmp(vu.InteractionVariable, 'D'));
geste(r, 'sort', 3);
assert(isequal(r.DisplayData, T([3 1 2], :)));
geste(r, 'sort', 4);
assert(isequal(r.DisplayData, T([2 1 3], :)));
geste(r, 'sort', 6);
assert(isequal(r.DisplayData, T([3 2 1], :)));
geste(r, 'sort', 5);                               % plusieurs colonnes : ne se trie pas
assert(isequal(r.DisplayData, T([3 2 1], :)));

% --- les colonnes déplacées ------------------------------------------------------------
d = uitable(f, 'Data', magic(3), 'ColumnName', {'A', 'B', 'C'}, ...
            'DisplayDataChangedFcn', @retenir);
geste(d, 'rearrange', [1 2]);                      % 'off'
assert(isequal(d.DisplayData, magic(3)));
d.ColumnRearrangeable = true;
geste(d, 'rearrange', [1 2]);
assert(isequal(d.DisplayData, [1 8 6; 5 3 7; 9 4 2]) && isequal(d.Data, magic(3)));
assert(strcmp(vu.Interaction, 'rearrange') && vu.InteractionColumn == 1);
assert(vu.InteractionDisplayColumn == 2);
assert(isequal(vu.DisplayColumnName, {'B'; 'A'; 'C'}));
assert(isequal(d.ColumnName, {'A'; 'B'; 'C'}));
d.ColumnSortable = true;
geste(d, 'sort', 1);                               % la colonne 1 de Data
assert(isequal(d.DisplayData, [5 3 7; 9 4 2; 1 8 6]));
assert(vu.InteractionColumn == 1 && vu.InteractionDisplayColumn == 2);
d.SelectionType = 'column';
d.Selection = 1;
assert(d.DisplaySelection == 2);
d.CellSelectionCallback = @retenir;
d.SelectionType = 'cell';
geste(d, 'cells', [2 1]);
assert(isequal(vu.Indices, [2 1]) && isequal(vu.DisplayIndices, [1 2]));
geste(d, 'rearrange', [9 1]);
assert(vu.DisplayIndices(1) == 1);                 % rien ne part
geste(d, 'rearrange', [2 1]);
assert(isequal(d.DisplayData(1, :), [3 5 7]));
% Une colonne ou une ligne sans nom garde sa place parmi les noms.
d = uitable(f, 'Data', magic(3), 'ColumnName', {'A', 'B'}, 'RowName', {'u'; 'v'}, ...
            'ColumnRearrangeable', 'on', 'ColumnSortable', true, ...
            'DisplayDataChangedFcn', @retenir);
geste(d, 'rearrange', [3 1]);
assert(isequal(vu.DisplayColumnName, {''; 'A'; 'B'}));
geste(d, 'sort', 3);                               % [6; 7; 2]
assert(isequal(vu.DisplayRowName, {''; 'u'; 'v'}));
d.RowName = {'u', 'v', 'w', 'x'};
geste(d, 'sort', 3);
assert(isequal(vu.DisplayRowName, {'v'; 'u'; 'w'; 'x'}));

% --- ce qui se refuse ---------------------------------------------------------------
assert(refuse(@() set(v, 'ColumnFormat', {'nimporte'})));
assert(refuse(@() set(v, 'ColumnWidth', 'large')));
assert(refuse(@() set(v, 'SelectionType', 'case')));
assert(refuse(@() set(v, 'DisplayData', 1)));
assert(refuse(@() set(v, 'Data', struct('a', 1))));
v.ColumnWidth = {64, 'auto', '2x', 'fit'};
v.BackgroundColor = ["#FF0000"; "#0000FF"];
assert(isequal(v.BackgroundColor, [1 0 0; 0 0 1]));
v.BackgroundColor = 'r';
assert(isequal(v.BackgroundColor, [1 0 0]));

% Un composant grisé ne se corrige pas.
v.ColumnEditable = true;
v.Enable = 'off';
geste(v, 'edit', [1 1], '0');
assert(v.Data(1, 1) == 16);

% Dans une figure ordinaire aussi, sauf une table.
g = figure('Visible', 'off');
w = uitable(g, 'Data', [1 2], 'ColumnEditable', true);
geste(w, 'edit', [1 2], '6');
assert(isequal(w.Data, [1 6]));
assert(refuse(@() set(w, 'Data', table(1))));
close(g);
close(f);
disp('uitable : toutes les verifications passent');

function retenir(~, e)
    global vu
    vu = e;
end

function convertir(s, e)
    if isnan(e.NewData)
        s.Data(e.Indices(1), e.Indices(2)) = eval(e.EditData);
    end
end

function r = refuse(action)
    r = false;
    try
        action();
    catch
        r = true;
    end
end
