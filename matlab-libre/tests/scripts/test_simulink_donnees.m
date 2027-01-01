% Les données d'un modèle hors de l'espace de travail de base : les
% dictionnaires de données (.sldd) et les objets de table.
%
% Sources (mathworks.com, R2026b) : Simulink.data.Dictionary,
% Simulink.data.dictionary.Section et Entry et leurs fonctions, « Migrate
% Models to Use Simulink Data Dictionary », Simulink.data.existsInGlobal,
% evalinGlobal, assigninGlobal, Simulink.LookupTable, Simulink.Breakpoint,
% Simulink.lookuptable.*, Simulink.allBlockDiagrams, find_system, et les pages
% des blocs n-D Lookup Table, Prelookup et Interpolation Using Prelookup.

% --- les dictionnaires de données -----------------------------------------------
bdclose('all');
Simulink.data.dictionary.closeAll('-discard');
dossier113 = tempname();
mkdir(dossier113);
haut113 = fullfile(dossier113, 'haut113.sldd');
ref113 = fullfile(dossier113, 'ref113.sldd');
dd113 = Simulink.data.dictionary.create(haut113);
assert(isa(dd113, 'Simulink.data.Dictionary') && strcmp(filepath(dd113), haut113) && ...
       dd113.NumberOfEntries == 0 && ~dd113.HasUnsavedChanges && isempty(dd113.DataSources) && ...
       exist(haut113, 'file') == 2, 'CREATE : un dictionnaire vide, ecrit');
s113 = getSection(dd113, 'Design Data');
e113 = addEntry(s113, 'K', 2);
assert(isa(e113, 'Simulink.data.dictionary.Entry') && strcmp(e113.Name, 'K') && ...
       e113.Value == 2 && strcmp(e113.Status, 'New') && strcmp(e113.DataSource, ...
                                                               'haut113.sldd') && ...
       ~isempty(regexp(e113.LastModified, ...
                       '^\d{4}-[A-Z][a-z]{2}-\d\d \d\d:\d\d:\d\d\.\d{6}$', 'once')) && ...
       ischar(e113.LastModifiedBy) && dd113.HasUnsavedChanges && dd113.NumberOfEntries == 1, ...
       'ADDENTRY : une entree neuve, non ecrite');
saveChanges(dd113);
assert(~dd113.HasUnsavedChanges && strcmp(e113.Status, 'Unchanged'), 'SAVECHANGES ecrit');
setValue(e113, 5);
assert(e113.Value == 5 && strcmp(e113.Status, 'Modified') && dd113.HasUnsavedChanges, ...
       'SETVALUE change la valeur, non ecrite');
discardChanges(e113);
assert(e113.Value == 2 && strcmp(e113.Status, 'Unchanged'), ...
       'DISCARDCHANGES d''une entree lui rend sa valeur ecrite');
e113.Value = 3;
assert(getValue(getEntry(s113, 'K')) == 3, 'E.VALUE se pose comme SETVALUE');
discardChanges(dd113);
assert(getValue(e113) == 2 && ~dd113.HasUnsavedChanges, 'DISCARDCHANGES du dictionnaire');
% EVALIN, ASSIGNIN, EXIST, FIND
assert(evalin(s113, 'K * 10') == 20, 'EVALIN rend la valeur d''une expression');
evalin(s113, 'L = K + 1;');
assignin(s113, 'M', [1 2 3]);
assert(exist(s113, 'L') && getValue(getEntry(s113, 'L')) == 3 && ...
       isequal(getValue(getEntry(s113, 'M')), [1 2 3]) && ~exist(s113, 'absent'), ...
       'EVALIN affecte, ASSIGNIN cree, EXIST le dit');
f113 = find(s113, '-regexp', 'Name', '^[LM]$');
assert(numel(f113) == 2 && isequal(sort({f113.Name}), {'L', 'M'}), 'FIND avec -regexp');
f113 = find(s113, 'Name', 'K');
assert(numel(f113) == 1 && f113(1).Value == 2, 'FIND par la valeur d''une propriete');
f113 = find(s113, 'Status', 'New');
assert(numel(f113) == 2, 'FIND par le statut : les entrees neuves');
e113 = getEntry(s113, 'L');
e113.Name = 'L2';
assert(~exist(s113, 'L') && getValue(getEntry(s113, 'L2')) == 3, 'une entree se renomme');
deleteEntry(s113, 'L2');
deleteEntry(getEntry(s113, 'M'));
assert(dd113.NumberOfEntries == 1, 'DELETEENTRY, par la section ou par l''entree');
% Les configurations et les autres données
cs113 = Simulink.ConfigSet;
cs113.Name = 'Rapide113';
addEntry(getSection(dd113, 'Configurations'), 'Rapide113', cs113);
addEntry(getSection(dd113, 'Other Data'), 'note', 'texte libre');
assert(dd113.NumberOfEntries == 3 && ...
       isa(getValue(getEntry(getSection(dd113, 'Configurations'), 'Rapide113')), ...
           'Simulink.ConfigSet'), 'les trois sections');
saveChanges(dd113);

% La hiérarchie : un dictionnaire en référence un autre, dont il voit les
% entrées ; une entrée de la référence se change dans la référence.
dr113 = Simulink.data.dictionary.create(ref113);
addEntry(getSection(dr113, 'Design Data'), 'R', 7);
saveChanges(dr113);
addDataSource(dd113, 'ref113.sldd');
assert(isequal(dd113.DataSources, {'ref113.sldd'}) && dd113.NumberOfEntries == 4 && ...
       exist(s113, 'R') && getValue(getEntry(s113, 'R')) == 7, ...
       'ADDDATASOURCE : les entrees de la reference se voient');
eR113 = getEntry(s113, 'R');
assert(strcmp(eR113.DataSource, 'ref113.sldd'), 'DATASOURCE nomme le dictionnaire qui la definit');
setValue(eR113, 8);
assert(dr113.HasUnsavedChanges && dd113.HasUnsavedChanges && ...
       getValue(getEntry(getSection(dr113, 'Design Data'), 'R')) == 8, ...
       'une entree de la reference se change dans la reference');
saveChanges(dd113);
assert(~dr113.HasUnsavedChanges, 'SAVECHANGES ecrit aussi les references');

% Le modèle lié : ses blocs lisent le dictionnaire, ses références, et
% l'espace de base quand il leur est ouvert.
new_system('dico113');
add_block('built-in/Constant', 'dico113/c', 'Value', 'K + R');
add_block('built-in/Outport', 'dico113/y');
add_line('dico113', 'c/1', 'y/1');
set_param('dico113', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', 'FixedStep', '1', ...
          'StopTime', '1', ...
          'DataDictionary', haut113);
assert(strcmp(get_param('dico113', 'DataDictionary'), haut113) && ...
       strcmp(get_param('dico113', 'EnableAccessToBaseWorkspace'), 'on'), ...
       'DATADICTIONARY et ENABLEACCESSTOBASEWORKSPACE se lisent');
r113 = sim('dico113');
assert(all(r113.yout == 10), 'le modele lit K et R dans le dictionnaire et sa reference');
setValue(getEntry(s113, 'K'), 12);
r113 = sim('dico113');
assert(all(r113.yout == 20), 'un changement non ecrit vaut aussitot pour le modele');
% un Simulink.Parameter du dictionnaire vaut sa valeur, dans son type
p113 = Simulink.Parameter;
p113.Value = 2.7;
p113.DataType = 'int8';
etat113 = warning('off', 'Simulink:Data:ParameterPrecisionLoss');
assignin(s113, 'P113', p113);
add_block('built-in/Gain', 'dico113/g', 'Gain', 'P113');
add_block('built-in/Constant', 'dico113/un', 'Value', '1');
add_block('built-in/Outport', 'dico113/y2');
add_line('dico113', 'un/1', 'g/1');
add_line('dico113', 'g/1', 'y2/1');
r113 = sim('dico113');
assert(all(r113.yout(:, 2) == 3), 'un Simulink.Parameter du dictionnaire, converti en int8');
assert(Simulink.data.existsInGlobal('dico113', 'R') && ...
       ~Simulink.data.existsInGlobal('dico113', 'absent113') && ...
       Simulink.data.evalinGlobal('dico113', 'K + R') == 20, ...
       'EXISTSINGLOBAL et EVALINGLOBAL voient le dictionnaire et ses references');
Simulink.data.assigninGlobal('dico113', 'R', 1);
assert(getValue(getEntry(getSection(dr113, 'Design Data'), 'R')) == 1, ...
       'ASSIGNINGLOBAL change la variable la ou elle est definie');
Simulink.data.evalinGlobal('dico113', 'K = 4;');
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 5), 'EVALINGLOBAL affecte dans le dictionnaire');
% l'espace du modèle passe avant le dictionnaire
hws113 = get_param('dico113', 'ModelWorkspace');
assignin(hws113, 'K', 100);
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 101), 'l''espace du modele passe avant le dictionnaire');
clear(hws113, 'K');
% le modèle s'enregistre avec son dictionnaire
fichier113 = fullfile(dossier113, 'dico113.slx');
save_system('dico113', fichier113);
bdclose('dico113');
load_system(fichier113);
assert(strcmp(get_param('dico113', 'DataDictionary'), haut113), ...
       'DATADICTIONARY s''enregistre avec le modele');
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 5), 'le modele recharge lit encore son dictionnaire');

% Une variable que le dictionnaire et l'espace de base portent tous deux
% doit y être identique : celle du dictionnaire sert alors, sinon le modèle
% se refuse (« Migrate Models to Use Simulink Data Dictionary »).
assignin('base', 'K', 4);
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 5), 'deux definitions identiques : celle du dictionnaire');
assignin('base', 'K', 1000);
vu113 = '';
try
    sim('dico113');
catch err
    vu113 = err;
end
assert(isa(vu113, 'MException') && strcmp(vu113.identifier, ...
                                          'Simulink:Data:DuplicateDefinition') && ...
       contains(vu113.message, '''K''') && contains(vu113.message, 'dico113/c'), ...
       'deux definitions differentes se refusent, avec la variable et le bloc');
set_param('dico113', 'EnableAccessToBaseWorkspace', 'off');
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 5), 'l''espace de base ferme : le dictionnaire seul');
% le dictionnaire peut rouvrir l'espace de base, lui ou l'un de ceux qu'il
% référence
assignin('base', 'seul113', 30);
set_param('dico113/un', 'Value', 'seul113');
assert(~dd113.EnableAccessToBaseWorkspace && ~dd113.HasAccessToBaseWorkspace && ...
       ~exist(s113, 'seul113'), 'un dictionnaire neuf n''ouvre pas l''espace de base');
dr113.EnableAccessToBaseWorkspace = true;
assignin('base', 'K', 4);
assert(~dd113.EnableAccessToBaseWorkspace && dd113.HasAccessToBaseWorkspace && ...
       exist(s113, 'seul113') && evalin(s113, 'seul113 + K') == 34, ...
       'la reference l''ouvre : EXIST et EVALIN voient l''espace de base');
set_param('dico113/g', 'Gain', '1');
r113 = sim('dico113');
assert(all(r113.yout(:, 2) == 30), 'et le modele le lit');
assignin(s113, 'seul113', 31);
assert(evalin('base', 'seul113') == 31 && isempty(find(s113, 'Name', 'seul113')), ...
       'ASSIGNIN change la variable la ou elle est');
dr113.EnableAccessToBaseWorkspace = false;
set_param('dico113/un', 'Value', '1');
set_param('dico113/g', 'Gain', 'P113');
evalin('base', 'clear seul113');
evalin('base', 'clear K');
set_param('dico113', 'EnableAccessToBaseWorkspace', 'on');
% IMPORTFROMBASEWORKSPACE
assignin('base', 'imp113a', 1);
assignin('base', 'imp113b', 2);
assignin('base', 'K', -1);
assignin('base', 'serie113', timeseries([1; 2], [0; 1]));
liste113 = {'imp113a', 'imp113b', 'K', 'serie113'};
vu113 = '';
try
    importFromBaseWorkspace(dd113, 'varList', liste113, 'existingVarsAction', 'error');
catch err
    vu113 = err.identifier;
end
assert(strcmp(vu113, 'SLDD:sldd:DuplicateEntry') && ~exist(s113, 'imp113a'), ...
       'existingVarsAction error : rien n''est importe');
[ok113, deja113, non113] = importFromBaseWorkspace(dd113, 'varList', liste113);
assert(isequal(ok113, {'imp113a'; 'imp113b'}) && isequal(deja113, {'K'}) && ...
       isequal(non113, {'serie113'}) && getValue(getEntry(s113, 'K')) == 4, ...
       'IMPORTFROMBASEWORKSPACE : K se garde, une timeseries ne se range pas');
importFromBaseWorkspace(dd113, 'varList', {'K'}, 'existingVarsAction', 'overwrite', ...
                        'clearWorkspaceVars', true);
assert(getValue(getEntry(s113, 'K')) == -1 && evalin('base', 'exist(''K'', ''var'')') == 0, ...
       'existingVarsAction overwrite, clearWorkspaceVars');
evalin('base', 'clear imp113a imp113b serie113');
% EXPORTTOFILE et IMPORTFROMFILE
mat113 = fullfile(dossier113, 'export113.mat');
exportToFile(s113, mat113);
contenu113 = load(mat113);
assert(isfield(contenu113, 'K') && isfield(contenu113, 'R') && contenu113.K == -1, ...
       'EXPORTTOFILE ecrit les entrees, celles des references comprises');
deleteEntry(s113, 'imp113a');
[ok113, deja113] = importFromFile(s113, mat113(1:end - 4));
m113 = fullfile(dossier113, 'valeurs113.m');
fid113 = fopen(m113, 'w');
fprintf(fid113, 'dansM113 = 3;\nautreM113 = dansM113 * 2;\n');
fclose(fid113);
assert(isequal(ok113, {'imp113a'}) && any(strcmp(deja113, 'K')) && ...
       isequal(sort(importFromFile(s113, m113)), {'autreM113'; 'dansM113'}) && ...
       getValue(getEntry(s113, 'autreM113')) == 6, 'IMPORTFROMFILE : un fichier MAT, un fichier M');
deleteEntry(s113, 'dansM113');
deleteEntry(s113, 'autreM113');
assert(exist(s113, 'imp113a') && getValue(getEntry(s113, 'K')) == -1, 'IMPORTFROMFILE');
% Le dictionnaire se ferme, se rouvre, garde ce qu'on a écrit.
saveChanges(dd113);
close(dd113);
assert(getValue(getEntry(s113, 'K')) == -1, 'une section survit a la fermeture du dictionnaire');
s113 = [];
Simulink.data.dictionary.closeAll();
assert(~any(strcmp(Simulink.data.dictionary.getOpenDictionaryPaths, haut113)), ...
       'CLOSE le retire des dictionnaires ouverts');
dd113 = Simulink.data.dictionary.open(haut113);
s113 = getSection(dd113, 'Design Data');
assert(getValue(getEntry(s113, 'K')) == -1 && isequal(dd113.DataSources, {'ref113.sldd'}) && ...
       numel(Simulink.data.dictionary.getOpenDictionaryPaths('haut113.sldd')) == 1, ...
       'le dictionnaire rouvert : ses entrees et ses references');
autre113 = Simulink.data.dictionary.open(haut113);
setValue(getEntry(getSection(autre113, 'Design Data'), 'K'), 6);
assert(getValue(getEntry(s113, 'K')) == 6, 'deux ouvertures rendent le meme dictionnaire');
removeDataSource(dd113, 'ref113.sldd');
assert(isempty(dd113.DataSources) && ~exist(s113, 'R'), 'REMOVEDATASOURCE');
discardChanges(dd113);
assert(isequal(dd113.DataSources, {'ref113.sldd'}) && getValue(getEntry(s113, 'K')) == -1, ...
       'DISCARDCHANGES rend aussi les references');
% Une entrée passe d'un dictionnaire à un autre de la hiérarchie
e113 = getEntry(s113, 'K');
e113.DataSource = 'ref113.sldd';
assert(strcmp(e113.DataSource, 'ref113.sldd') && strcmp(e113.Status, 'Modified') && ...
       getValue(getEntry(s113, 'K')) == -1 && numel(find(s113, 'DataSource', ...
                                                         'ref113.sldd')) == 2, ...
       'DATASOURCE fait passer l''entree dans la reference');
e113.DataSource = 'haut113.sldd';
assert(strcmp(e113.DataSource, 'haut113.sldd') && ~dd113.HasUnsavedChanges == false, ...
       'et l''en fait revenir');
discardChanges(dd113);
% Les critères de FIND : dans les valeurs, combinés, sur un tableau d'entrées
assignin(s113, 'mot113', 'texte');
tout113 = find(s113);
assert(numel(tout113) == numel(find(s113, '-value', '-class', 'double')) + ...
                       numel(find(s113, '-value', '-not', '-class', 'double')) && ...
       isequal({find(s113, '-value', '-isa', 'Simulink.Parameter').Name}, {'P113'}) && ...
       isequal({find(s113, '-value', '-property', 'DataType').Name}, {'P113'}) && ...
       numel(find(s113, 'Name', 'K', '-or', 'Name', 'R')) == 2 && ...
       isempty(find(s113, 'Name', 'K', '-and', 'Name', 'R')) && ...
       isequal({find(tout113, 'Name', 'K', '-xor', '-regexp', 'Name', '^(K|mot)').Name}, ...
               {'mot113'}), 'FIND : -value, -class, -isa, -property et les operateurs');
e113 = getEntry(s113, 'mot113');
deleteEntry(s113, 'mot113');
assert(strcmp(e113.Status, 'Deleted'), 'une entree retiree : il reste son statut');
e113 = getEntry(s113, 'R');
deleteEntry(s113, 'R');
discardChanges(e113);
assert(getValue(getEntry(s113, 'R')) == 1, 'DISCARDCHANGES rend une entree retiree');
% LISTENTRY : triées par nom, filtrées, limitées
vu113 = evalc('listEntry(dd113, ''Name'', ''imp*'', ''Ascending'', false)');
assert(contains(vu113, 'imp113a') && contains(vu113, 'imp113b') && ~contains(vu113, 'P113') && ...
       strfind(vu113, 'imp113b') < strfind(vu113, 'imp113a'), 'LISTENTRY');
vu113 = strsplit(strtrim(evalc('listEntry(dd113, ''Limit'', 2, ''SortBy'', ''LastModified'')')), ...
                 newline);
assert(numel(vu113) == 3, 'LISTENTRY : un en-tete et deux entrees');
% le nom seul se cherche sur le chemin
addpath(dossier113);
set_param('dico113', 'DataDictionary', 'haut113.sldd');
r113 = sim('dico113');
assert(all(r113.yout(:, 1) == 0), 'un dictionnaire nomme sans dossier se cherche sur le chemin');
rmpath(dossier113);
set_param('dico113', 'DataDictionary', haut113);

warning(etat113);

% Les refus, comme les ferait Simulink : chacun avec son identifiant.
faux113 = fullfile(dossier113, 'faux113.sldd');
bidon113 = struct('a', 1); %#ok<NASGU>
save(faux113, '-struct', 'bidon113');
new_system('vide113');
refus113 = {
    @() Simulink.data.dictionary.create(haut113), 'SLDD:sldd:DictionaryAlreadyExists'
    @() Simulink.data.dictionary.open(fullfile(dossier113, 'absent.sldd')), ...
        'SLDD:sldd:DictionaryNotFound'
    @() Simulink.data.dictionary.create(fullfile(dossier113, 'x.mat')), 'SLDD:sldd:InvalidFileName'
    @() Simulink.data.dictionary.open(faux113), 'SLDD:sldd:InvalidDictionary'
    @() getSection(dd113, 'Embedded Coder'), 'SLDD:sldd:InvalidSection'
    @() addEntry(s113, 'K', 1), 'SLDD:sldd:DuplicateEntry'
    @() addEntry(s113, '1K', 1), 'SLDD:sldd:InvalidEntryName'
    @() getEntry(s113, 'absent'), 'SLDD:sldd:EntryNotFound'
    @() deleteEntry(s113, 'absent'), 'SLDD:sldd:EntryNotFound'
    @() addEntry(getSection(dd113, 'Configurations'), 'pasUnJeu', 3), ...
        'SLDD:sldd:InvalidConfigurationEntry'
    @() evalin(s113, 'K +* 2'), 'SLDD:sldd:EvalError'
    @() find(s113, 'Couleur', 'rouge'), 'SLDD:sldd:InvalidArguments'
    @() find(s113, 'Name'), 'SLDD:sldd:InvalidArguments'
    @() find(s113, 'Name', 'K', '-or'), 'SLDD:sldd:InvalidArguments'
    @() addEntry(s113, 'R', 1), 'SLDD:sldd:DuplicateEntry'
    @() importFromBaseWorkspace(dd113, 'varList', {'nul113'}), 'SLDD:sldd:VariableNotFound'
    @() listEntry(dd113, 'SortBy', 'Couleur'), 'SLDD:sldd:InvalidArguments'
    @() Simulink.data.dictionary.closeAll(haut113, '-discard'), 'SLDD:sldd:InvalidFileName'
    @() addDataSource(dd113, haut113), 'SLDD:sldd:CircularReference'
    @() addDataSource(dd113, 'absent113.sldd'), 'SLDD:sldd:DictionaryNotFound'
    @() removeDataSource(dd113, 'inconnu113.sldd'), 'SLDD:sldd:DataSourceNotFound'
    @() importFromBaseWorkspace(dd113, 'varList', {'K'}, 'existingVarsAction', 'peut-etre'), ...
        'SLDD:sldd:InvalidArguments'
    @() set_param('vide113', 'DataDictionary', fullfile(dossier113, 'absent.sldd')), ...
        'SLDD:sldd:DictionaryNotFound'
    @() set_param('vide113', 'DataDictionary', 'donnees.mat'), 'Simulink:Config:InvalidValue'
    @() set_param('vide113', 'EnableAccessToBaseWorkspace', 'parfois'), ...
        'Simulink:Config:InvalidValue'
    @() Simulink.data.evalinGlobal('pasCharge113', 'K'), 'Simulink:Commands:InvalidModel'
    @() Simulink.data.assigninGlobal('dico113', '2x', 1), 'Simulink:Data:InvalidVariableName'
    };
for k = 1:size(refus113, 1)
    vu113 = '';
    try
        refus113{k, 1}();
    catch err
        vu113 = err.identifier;
    end
    assert(strcmp(vu113, refus113{k, 2}), sprintf('refus %d : %s attendu, %s rendu', k, ...
                                                  refus113{k, 2}, vu113));
end
% CLOSE délie l'objet sans rien défaire : le changement attend encore, et
% CLOSEALL le refuse sans '-save' ni '-discard'.
setValue(getEntry(s113, 'K'), 9);
close(dd113);
vu113 = '';
try
    getSection(dd113, 'Design Data');
catch err
    vu113 = err.identifier;
end
assert(strcmp(vu113, 'SLDD:sldd:DictionaryNotOpen') && getValue(getEntry(s113, 'K')) == 9, ...
       'un dictionnaire ferme ne rend plus de section ; son changement reste');
vu113 = '';
try
    Simulink.data.dictionary.closeAll();
catch err
    vu113 = err.identifier;
end
assert(strcmp(vu113, 'SLDD:sldd:DictionaryNotSaved'), 'CLOSEALL refuse des changements non ecrits');
Simulink.data.dictionary.closeAll('haut113.sldd', '-discard');
vu113 = '';
try
    getEntry(s113, 'K');
catch err
    vu113 = err.identifier;
end
assert(strcmp(vu113, 'SLDD:sldd:DictionaryNotOpen'), 'CLOSEALL delie aussi les sections');
dd113 = Simulink.data.dictionary.open(haut113);
assert(getValue(getEntry(getSection(dd113, 'Design Data'), 'K')) == -1, ...
       'CLOSEALL -discard n''a rien ecrit');
% le fichier du dictionnaire a disparu : le modèle ne se simule plus
Simulink.data.dictionary.closeAll('-discard');
movefile(haut113, [haut113 '.cache']);
vu113 = '';
try
    sim('dico113');
catch err
    vu113 = err;
end
assert(isa(vu113, 'MException') && strcmp(vu113.identifier, 'SLDD:sldd:DictionaryNotFound') && ...
       ~isempty(strfind(vu113.message, 'dico113')), ...
       'un dictionnaire introuvable : la simulation le dit, avec le modele');
movefile([haut113 '.cache'], haut113);
bdclose('all');

% Batterie : où vit la variable — espace du modèle, dictionnaire,
% dictionnaire référencé, espace de base —, l'espace de base ouvert ou
% fermé, et qui la lit — une constante, un gain, un sous-système masqué :
% la valeur lue, ou l'erreur que Simulink donnerait.
Simulink.data.dictionary.closeAll('-discard');
dd113 = Simulink.data.dictionary.open(haut113);
dr113 = Simulink.data.dictionary.open(ref113);
lecteurs113 = {'constante', 'gain', 'masque'};
nCas113 = 0;
for modeleW = [false, true]
    for ouDico = {'aucun', 'haut', 'ref'}
        for enBase = [false, true]
            for acces113 = {'on', 'off'}
                for kL = 1:numel(lecteurs113)
                    sh113 = getSection(dd113, 'Design Data');
                    sr113 = getSection(dr113, 'Design Data');
                    if exist(sh113, 'V113'), deleteEntry(sh113, 'V113'); end
                    if exist(sr113, 'V113'), deleteEntry(sr113, 'V113'); end
                    evalin('base', 'clear V113');
                    new_system('bat113');
                    set_param('bat113', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', ...
                              'FixedStep', '1', ...
                              'StopTime', '0', 'DataDictionary', haut113, ...
                              'EnableAccessToBaseWorkspace', acces113{1});
                    switch lecteurs113{kL}
                        case 'constante'
                            add_block('built-in/Constant', 'bat113/c', 'Value', 'V113');
                            add_block('built-in/Outport', 'bat113/y');
                            add_line('bat113', 'c/1', 'y/1');
                            fautif113 = 'bat113/c';
                        case 'gain'
                            add_block('built-in/Constant', 'bat113/c', 'Value', '1');
                            add_block('built-in/Gain', 'bat113/g', 'Gain', 'V113');
                            add_block('built-in/Outport', 'bat113/y');
                            add_line('bat113', 'c/1', 'g/1');
                            add_line('bat113', 'g/1', 'y/1');
                            fautif113 = 'bat113/g';
                        case 'masque'
                            add_block('built-in/Constant', 'bat113/c', 'Value', '1');
                            add_block('simulink/Ports & Subsystems/Subsystem', 'bat113/s');
                            delete_line('bat113/s', 'In1/1', 'Out1/1');
                            add_block('built-in/Gain', 'bat113/s/g', 'Gain', 'P');
                            add_line('bat113/s', 'In1/1', 'g/1');
                            add_line('bat113/s', 'g/1', 'Out1/1');
                            mk113 = Simulink.Mask.create('bat113/s');
                            mk113.addParameter('Name', 'P', 'Value', 'V113');
                            add_block('built-in/Outport', 'bat113/y');
                            add_line('bat113', 'c/1', 's/1');
                            add_line('bat113', 's/1', 'y/1');
                            fautif113 = 'bat113/s';
                    end
                    if modeleW
                        assignin(get_param('bat113', 'ModelWorkspace'), 'V113', 1);
                    end
                    switch ouDico{1}
                        case 'haut'
                            assignin(sh113, 'V113', 2);
                        case 'ref'
                            assignin(sr113, 'V113', 3);
                    end
                    if enBase
                        assignin('base', 'V113', 4);
                    end
                    ouvert113 = strcmp(acces113{1}, 'on');
                    if modeleW
                        attendu113 = 1;
                    elseif ~strcmp(ouDico{1}, 'aucun')
                        if enBase && ouvert113
                            attendu113 = 'Simulink:Data:DuplicateDefinition';
                        else
                            attendu113 = 2 + strcmp(ouDico{1}, 'ref');
                        end
                    elseif enBase && ouvert113
                        attendu113 = 4;
                    elseif ouvert113
                        attendu113 = 'Simulink:Commands:ParametreNonEvalue';
                    else
                        attendu113 = 'Simulink:Data:BaseWorkspaceAccessDisabled';
                    end
                    contexte113 = sprintf(['%s, espace du modele %d, dictionnaire %s, ' ...
                                           'base %d, acces %s'], ...
                                          lecteurs113{kL}, modeleW, ouDico{1}, enBase, acces113{1});
                    vu113 = [];
                    try
                        rb113 = sim('bat113');
                        vu113 = rb113.yout(1);
                    catch err
                        vu113 = err;
                    end
                    if ischar(attendu113)
                        assert(isa(vu113, 'MException'), [contexte113 ' : erreur attendue']);
                        assert(strcmp(vu113.identifier, attendu113), ...
                               sprintf('%s : %s attendu, %s rendu (%s)', contexte113, ...
                                       attendu113, ...
                                       vu113.identifier, vu113.message));
                        assert(~isempty(strfind(vu113.message, fautif113)) || ...
                               ~isempty(strfind(vu113.message, 'V113')), ...
                               [contexte113 ' : le message nomme le bloc ou la variable']);
                    else
                        assert(isnumeric(vu113) && isequal(vu113, attendu113), ...
                               sprintf('%s : %g attendu', contexte113, attendu113));
                    end
                    bdclose('bat113');
                    nCas113 = nCas113 + 1;
                end
            end
        end
    end
end
evalin('base', 'clear V113');
Simulink.data.dictionary.closeAll('-discard');
rmdir(dossier113, 's');
fprintf('dictionnaires de donnees : %d cas croises\n', nCas113);

% --- les objets de table --------------------------------------------------------
% Simulink.LookupTable et Simulink.Breakpoint portent la table et les
% points de rupture hors des blocs : n-D Lookup Table (DataSpecification
% 'Lookup table object'), Prelookup (BreakpointsSpecification 'Breakpoint
% object') et Interpolation Using Prelookup les lisent comme une variable.
bdclose('all');
Simulink.data.dictionary.closeAll('-discard');
lut114 = Simulink.LookupTable;
assert(isa(lut114.Table, 'Simulink.lookuptable.Table') && ...
       isa(lut114.Breakpoints, 'Simulink.lookuptable.Breakpoint') && ...
       strcmp(lut114.BreakpointsSpecification, 'Explicit values') && ...
       isempty(lut114.Table.Value), ...
       'SIMULINK.LOOKUPTABLE : une table vide, des points explicites');
lut114.Table.Value = [1 2 3; 4 5 6];
lut114.Breakpoints(1).Value = [0 1];
lut114.Breakpoints(2).Value = [10 20 30];
assert(numel(lut114.Breakpoints) == 2 && isequal(lut114.Breakpoints(2).Value, [10 20 30]), ...
       'les points d''une dimension de plus s''ajoutent par leur indice');
lut114.BreakpointsSpecification = 'Even spacing';
assert(isa(lut114.Breakpoints, 'Simulink.lookuptable.Evenspacing') && ...
       numel(lut114.Breakpoints) == 2, ...
       'changer de specification remplace les points, un par dimension');
lut114.BreakpointsSpecification = 'Reference';
assert(iscell(lut114.Breakpoints) && numel(lut114.Breakpoints) == 2, ...
       'Reference : des noms de Simulink.Breakpoint');
copie114 = copy(lut114);
copie114.Table.Value = 0;
assert(isequal(lut114.Table.Value, [1 2 3; 4 5 6]), 'COPY fait un autre objet');
bp114 = Simulink.Breakpoint;
bp114.Breakpoints.Value = [0 10 20];
assert(isa(bp114.Breakpoints, 'Simulink.lookuptable.Breakpoint'), 'SIMULINK.BREAKPOINT');
% les refus des objets eux-mêmes
objets114 = {
    @() poserPropriete(Simulink.LookupTable, 'BreakpointsSpecification', 'Uneven'), ...
        'Simulink:Data:LookupTableInvalidSpecification'
    @() poserPropriete(Simulink.LookupTable, 'Breakpoints', 3), ...
        'Simulink:Data:LookupTableInvalidBreakpoints'
    @() poserPropriete(Simulink.LookupTable, 'Table', [1 2]), ...
        'Simulink:Data:LookupTableInvalidValue'
    @() poserPropriete(Simulink.lookuptable.Table, 'Value', 'abc'), ...
        'Simulink:Data:LookupTableInvalidValue'
    @() poserPropriete(Simulink.lookuptable.Breakpoint, 'Value', [1 2; 3 4]), ...
        'Simulink:Data:BreakpointInvalidValue'
    @() poserPropriete(Simulink.lookuptable.Evenspacing, 'Spacing', 0), ...
        'Simulink:Data:EvenSpacingInvalidValue'
    @() poserPropriete(Simulink.lookuptable.Evenspacing, 'FirstPoint', Inf), ...
        'Simulink:Data:EvenSpacingInvalidValue'
    @() poserPropriete(Simulink.Breakpoint, 'Breakpoints', [1 2 3]), ...
        'Simulink:Data:BreakpointInvalidValue'
    @() Simulink.allBlockDiagrams('diagramme'), 'Simulink:Commands:InvalidBlockDiagramType'
    };
for k = 1:size(objets114, 1)
    vu114 = '';
    try
        objets114{k, 1}();
    catch err
        vu114 = err.identifier;
    end
    assert(strcmp(vu114, objets114{k, 2}), sprintf('objet %d : %s attendu, %s rendu', k, ...
                                                   objets114{k, 2}, vu114));
end

% La chaîne Prelookup -> Interpolation Using Prelookup, ses points et sa
% table dans des objets que référence un Simulink.LookupTable.
bx114 = Simulink.Breakpoint;
bx114.Breakpoints.Value = [0 1 3];
by114 = Simulink.Breakpoint;
by114.Breakpoints.Value = [0 2];
[X114, Y114] = ndgrid([0 1 3], [0 2]);
lutp114 = Simulink.LookupTable;
lutp114.Table.Value = 2 * X114 + 5 * Y114 + 1;
lutp114.BreakpointsSpecification = 'Reference';
lutp114.Breakpoints = {'bx114', 'by114'};
assignin('base', 'bx114', bx114);
assignin('base', 'by114', by114);
assignin('base', 'lutp114', lutp114);
new_system('pre114');
add_block('built-in/Constant', 'pre114/x', 'Value', '2');
add_block('built-in/Constant', 'pre114/y', 'Value', '0.5');
add_block('simulink/Lookup Tables/Prelookup', 'pre114/px', ...
          'BreakpointsSpecification', 'Breakpoint object', 'BreakpointObject', 'bx114');
add_block('simulink/Lookup Tables/Prelookup', 'pre114/py', ...
          'BreakpointsSpecification', 'Breakpoint object', 'BreakpointObject', 'by114');
add_block('simulink/Lookup Tables/Interpolation Using Prelookup', 'pre114/i', ...
          'TableSpecification', 'Lookup table object', 'LookupTableObject', 'lutp114');
add_block('built-in/Outport', 'pre114/o');
add_line('pre114', 'x/1', 'px/1');
add_line('pre114', 'y/1', 'py/1');
add_line('pre114', 'px/1', 'i/1');
add_line('pre114', 'px/2', 'i/2');
add_line('pre114', 'py/1', 'i/3');
add_line('pre114', 'py/2', 'i/4');
add_line('pre114', 'i/1', 'o/1');
set_param('pre114', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', 'FixedStep', '1', ...
          'StopTime', '0');
r114 = sim('pre114');
assert(abs(r114.yout(1) - 7.5) < 1e-12, 'Prelookup et Interpolation Using Prelookup par objets');
bx114.Breakpoints.Value = [0 2 6];
r114 = sim('pre114');
assert(abs(r114.yout(1) - (2 * 1 + 5 * 0.5 + 1)) < 1e-12, ...
       'un Simulink.Breakpoint change : la simulation suivante le lit');
set_param('pre114/px', 'BreakpointsSpecification', 'Even spacing', 'BreakpointsFirstPoint', '0', ...
          'BreakpointsSpacing', '1', 'BreakpointsNumPoints', '3');
r114 = sim('pre114');
assert(abs(r114.yout(1) - (2 * 3 + 5 * 0.5 + 1)) < 1e-12, ...
       'Prelookup a points regulierement espaces : 0, 1, 2 lus comme 0, 1, 3');
bdclose('pre114');
evalin('base', 'clear bx114 by114 lutp114');

% Une table se lit dans son DataType, ses bornes vérifiées
type114 = Simulink.LookupTable;
type114.Table.Value = [1.4 2.6 3.2];
type114.Table.DataType = 'int8';
type114.Breakpoints(1).Value = [0 1 2];
assert(isequal(type114.Table.Dimensions, [1 3]) && ...
       strcmp(type114.Breakpoints(1).TunableSizeName, 'N') && ...
       isa(type114.StructTypeInfo, 'Simulink.lookuptable.StructTypeInfo'), 'les proprietes');
assignin('base', 'type114', type114);
new_system('type114m');
add_block('built-in/Constant', 'type114m/a', 'Value', '0.5');
add_block('simulink/Lookup Tables/n-D Lookup Table', 'type114m/t', 'DataSpecification', ...
          'Lookup table object', 'LookupTableObject', 'type114', 'NumberOfTableDimensions', '1');
add_block('built-in/Outport', 'type114m/y');
add_line('type114m', 'a/1', 't/1');
add_line('type114m', 't/1', 'y/1');
set_param('type114m', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', 'FixedStep', '1', ...
          'StopTime', '0');
etat114 = warning('off', 'Simulink:Data:ParameterPrecisionLoss');
r114 = sim('type114m');
warning(etat114);
assert(r114.yout(1) == 2, 'DataType int8 : 1.4 et 2.6 lus 1 et 3');
type114.Table.DataType = 'auto';
type114.Table.Max = 3;
vu114 = '';
try
    sim('type114m');
catch err
    vu114 = err.message;
end
assert(contains(vu114, 'type114m/t') && contains(vu114, 'type114'), 'une table hors de ses bornes');
bdclose('type114m');
evalin('base', 'clear type114');

% FIND_SYSTEM à partir d'une poignée rend des poignées ; ALLBLOCKDIAGRAMS
new_system('cherche114');
add_block('built-in/Gain', 'cherche114/g1');
new_system('biblio114', 'Library');
assert(isequal(find_system(get_param('cherche114', 'Handle'), 'BlockType', 'Gain'), ...
               get_param('cherche114/g1', 'Handle')), ...
       'FIND_SYSTEM a partir d''une poignee rend des poignees');
assert(numel(Simulink.allBlockDiagrams()) == 2 && ...
       strcmp(getfullname(Simulink.allBlockDiagrams('library')), 'biblio114') && ...
       strcmp(getfullname(Simulink.allBlockDiagrams("model")), 'cherche114'), ...
       'ALLBLOCKDIAGRAMS : tous, ou d''un genre');
bdclose('all');

% Batterie : une table à 1, 2 ou 3 dimensions, ses points donnés dans un
% objet — explicites, régulièrement espacés, ou par des Simulink.Breakpoint
% — rangé dans l'espace de base, celui du modèle ou un dictionnaire, ou
% donnés dans le bloc — explicites ou régulièrement espacés. La table est
% affine en chaque coordonnée : l'interpolation la rend exactement.
dossier114 = tempname();
mkdir(dossier114);
dico114 = fullfile(dossier114, 'tables114.sldd');
dd114 = Simulink.data.dictionary.create(dico114);
sd114 = getSection(dd114, 'Design Data');
pointsExplicites114 = {[0 1 3 4], [-2 0 5], [1 2 3]};
coefficients114 = [2, -3, 0.5];
requetes114 = [2.5, 1, 1.5];
cas114 = {};
for n = 1:3
    for spec = {'Explicit values', 'Even spacing', 'Reference'}
        for ou = {'base', 'modele', 'dictionnaire'}
            cas114(end + 1, :) = {n, spec{1}, ou{1}}; %#ok<SAGROW>
        end
    end
    cas114(end + 1, :) = {n, 'bloc explicite', ''}; %#ok<SAGROW>
    cas114(end + 1, :) = {n, 'bloc espace', ''}; %#ok<SAGROW>
end
for kC = 1:size(cas114, 1)
    [n, spec, ou] = cas114{kC, :};
    if any(strcmp(spec, {'Even spacing', 'bloc espace'}))
        points = {0:3, -2:2:4, 1:0.5:2};
    else
        points = pointsExplicites114;
    end
    points = points(1:n);
    grilles = cell(1, n);
    [grilles{:}] = ndgrid(points{:});
    table = 7;
    for d = 1:n
        table = table + coefficients114(d) * grilles{d};
    end
    attendu = 7 + sum(coefficients114(1:n) .* requetes114(1:n));
    new_system('bat114');
    set_param('bat114', 'SaveFormat', 'Array', 'Solver', 'FixedStepDiscrete', 'FixedStep', ...
              '1', 'StopTime', '0', ...
              'DataDictionary', dico114);
    for d = 1:n
        add_block('built-in/Constant', sprintf('bat114/u%d', d), 'Value', ...
                  num2str(requetes114(d)));
    end
    add_block('simulink/Lookup Tables/n-D Lookup Table', 'bat114/t', ...
              'NumberOfTableDimensions', num2str(n));
    add_block('built-in/Outport', 'bat114/y');
    for d = 1:n
        add_line('bat114', sprintf('u%d/1', d), sprintf('t/%d', d));
    end
    add_line('bat114', 't/1', 'y/1');
    switch spec
        case 'bloc explicite'
            set_param('bat114/t', 'Table', mat2str(table), 'BreakpointsForDimension1', ...
                      mat2str(points{1}));
            for d = 2:n
                set_param('bat114/t', sprintf('BreakpointsForDimension%d', d), mat2str(points{d}));
            end
            if n == 3
                set_param('bat114/t', 'Table', sprintf('reshape(%s, %s)', mat2str(table(:).'), ...
                                                       mat2str(size(table))));
            end
        case 'bloc espace'
            set_param('bat114/t', 'BreakpointsSpecification', 'Even spacing', 'Table', ...
                      sprintf('reshape(%s, %s)', mat2str(table(:).'), mat2str(size(table))));
            for d = 1:n
                set_param('bat114/t', sprintf('BreakpointsForDimension%dFirstPoint', d), ...
                          num2str(points{d}(1)), sprintf('BreakpointsForDimension%dSpacing', d), ...
                          num2str(points{d}(2) - points{d}(1)));
            end
        otherwise
            lut = Simulink.LookupTable;
            lut.Table.Value = table;
            lut.BreakpointsSpecification = spec;
            noms = {};
            for d = 1:n
                switch spec
                    case 'Explicit values'
                        lut.Breakpoints(d).Value = points{d};
                    case 'Even spacing'
                        lut.Breakpoints(d).FirstPoint = points{d}(1);
                        lut.Breakpoints(d).Spacing = points{d}(2) - points{d}(1);
                    otherwise
                        bp = Simulink.Breakpoint;
                        bp.Breakpoints.Value = points{d};
                        noms{d} = sprintf('bp114_%d', d); %#ok<SAGROW>
                        ranger114(ou, noms{d}, bp, sd114);
                end
            end
            if strcmp(spec, 'Reference')
                lut.Breakpoints = noms;
            end
            ranger114(ou, 'lut114', lut, sd114);
            set_param('bat114/t', 'DataSpecification', 'Lookup table object', ...
                      'LookupTableObject', 'lut114');
    end
    contexte114 = sprintf('%d dimension(s), %s, %s', n, spec, ou);
    r114 = sim('bat114');
    assert(abs(r114.yout(1) - attendu) < 1e-9, sprintf('%s : %g attendu, %g rendu', contexte114, ...
                                                      attendu, r114.yout(1)));
    bdclose('bat114');
    evalin('base', 'clear lut114 bp114_1 bp114_2 bp114_3');
    for nom = {'lut114', 'bp114_1', 'bp114_2', 'bp114_3'}
        if exist(sd114, nom{1})
            deleteEntry(sd114, nom{1});
        end
    end
end
fprintf('objets de table : %d cas croises\n', size(cas114, 1));

% Les refus, chacun avec son identifiant et le nom du bloc : l'objet
% absent, d'une autre classe, ses dimensions, ses tailles, ses points, ses
% références.
bonne114 = Simulink.LookupTable;
bonne114.Table.Value = [1 2 3; 4 5 6];
bonne114.Breakpoints(1).Value = [0 1];
bonne114.Breakpoints(2).Value = [0 1 2];
mauvais114 = {
    'absente', '', 'Simulink:blocks:LookupTableObjectNotSpecified'
    'inconnue', 'personne114', 'Simulink:blocks:LookupTableObjectNotFound'
    'classe', 'nombre114', 'Simulink:blocks:LookupTableObjectInvalidClass'
    'dimensions', 'ligne114', 'Simulink:blocks:LookupTableObjectDimensionMismatch'
    'tailles', 'tailles114', 'Simulink:blocks:LookupTableObjectSizeMismatch'
    'points', 'desordre114', 'Simulink:blocks:LookupBreakpointsNotMonotonic'
    'vide', 'vide114', 'Simulink:blocks:LookupTableObjectEmpty'
    'reference', 'reference114', 'Simulink:blocks:LookupTableObjectNotFound'
    'referenceClasse', 'referenceClasse114', 'Simulink:blocks:LookupTableObjectInvalidClass'
    'nombreDePoints', 'deuxPoints114', 'Simulink:blocks:LookupTableObjectDimensionMismatch'
    };
assignin('base', 'nombre114', 3);
ligne114 = Simulink.LookupTable;
ligne114.Table.Value = [1 2 3];
ligne114.Breakpoints(1).Value = [0 1 2];
assignin('base', 'ligne114', ligne114);
tailles114 = copy(bonne114);
tailles114.Breakpoints(2).Value = [0 1];
assignin('base', 'tailles114', tailles114);
desordre114 = copy(bonne114);
desordre114.Breakpoints(2).Value = [0 2 1];
assignin('base', 'desordre114', desordre114);
assignin('base', 'vide114', Simulink.LookupTable);
reference114 = copy(bonne114);
reference114.BreakpointsSpecification = 'Reference';
reference114.Breakpoints = {'bpAbsent114', 'bpAbsent114'};
assignin('base', 'reference114', reference114);
referenceClasse114 = copy(reference114);
referenceClasse114.Breakpoints = {'nombre114', 'nombre114'};
assignin('base', 'referenceClasse114', referenceClasse114);
deuxPoints114 = copy(bonne114);
deuxPoints114.Breakpoints(3).Value = [0 1];
assignin('base', 'deuxPoints114', deuxPoints114);
for k = 1:size(mauvais114, 1)
    new_system('refus114');
    add_block('built-in/Constant', 'refus114/a');
    add_block('built-in/Constant', 'refus114/b');
    add_block('simulink/Lookup Tables/n-D Lookup Table', 'refus114/t', ...
              'NumberOfTableDimensions', '2', 'DataSpecification', 'Lookup table object', ...
              'LookupTableObject', mauvais114{k, 2});
    add_block('built-in/Outport', 'refus114/y');
    add_line('refus114', 'a/1', 't/1');
    add_line('refus114', 'b/1', 't/2');
    add_line('refus114', 't/1', 'y/1');
    vu114 = [];
    try
        sim('refus114');
    catch err
        vu114 = err;
    end
    assert(isa(vu114, 'MException') && strcmp(vu114.identifier, mauvais114{k, 3}) && ...
           ~isempty(strfind(vu114.message, 'refus114/t')), ...
           sprintf('refus ''%s'' : %s attendu, rendu %s', mauvais114{k, 1}, mauvais114{k, 3}, ...
                   texteErreur114(vu114)));
    bdclose('refus114');
end
% des points régulièrement espacés mal réglés dans le bloc, un Prelookup
% au nombre de points faux
espaces114 = {
    'n-D Lookup Table', {'BreakpointsSpecification', 'Even spacing', ...
                         'BreakpointsForDimension1Spacing', '0'}, ...
                         'Simulink:blocks:LookupEvenSpacingInvalid'
    'n-D Lookup Table', {'BreakpointsSpecification', 'Even spacing', ...
                         'BreakpointsForDimension1FirstPoint', '[1 2]'}, ...
                         'Simulink:blocks:LookupEvenSpacingInvalid'
    'Prelookup', {'BreakpointsSpecification', 'Even spacing', 'BreakpointsNumPoints', '1'}, ...
        'Simulink:blocks:LookupEvenSpacingInvalid'
    'Prelookup', {'BreakpointsSpecification', 'Even spacing', 'BreakpointsNumPoints', '2.5'}, ...
        'Simulink:blocks:LookupEvenSpacingInvalid'
    'Prelookup', {'BreakpointsSpecification', 'Breakpoint object', 'BreakpointObject', ...
                  'ligne114'}, 'Simulink:blocks:LookupTableObjectInvalidClass'
    'Prelookup', {'BreakpointsSpecification', 'Breakpoint object'}, ...
        'Simulink:blocks:LookupTableObjectNotSpecified'
    };
for k = 1:size(espaces114, 1)
    new_system('refus114');
    add_block('built-in/Constant', 'refus114/a');
    add_block(['simulink/Lookup Tables/' espaces114{k, 1}], 'refus114/t', espaces114{k, 2}{:});
    add_line('refus114', 'a/1', 't/1');
    add_block('built-in/Terminator', 'refus114/fin');
    add_line('refus114', 't/1', 'fin/1');
    if strcmp(espaces114{k, 1}, 'Prelookup')
        add_block('built-in/Terminator', 'refus114/fin2');
        add_line('refus114', 't/2', 'fin2/1');
    end
    vu114 = [];
    try
        sim('refus114');
    catch err
        vu114 = err;
    end
    assert(isa(vu114, 'MException') && strcmp(vu114.identifier, espaces114{k, 3}) && ...
           ~isempty(strfind(vu114.message, 'refus114/t')), ...
           sprintf('espacement %d : %s attendu, rendu %s', k, espaces114{k, 3}, ...
                   texteErreur114(vu114)));
    bdclose('refus114');
end
% un objet défini dans le dictionnaire et dans l'espace de base est ambigu
addEntry(sd114, 'tailles114', bonne114);
new_system('double114');
set_param('double114', 'SaveFormat', 'Array', 'DataDictionary', dico114);
add_block('built-in/Constant', 'double114/a');
add_block('built-in/Constant', 'double114/b');
add_block('simulink/Lookup Tables/n-D Lookup Table', 'double114/t', ...
          'NumberOfTableDimensions', '2', 'DataSpecification', 'Lookup table object', ...
          'LookupTableObject', 'tailles114');
add_block('built-in/Outport', 'double114/y');
add_line('double114', 'a/1', 't/1');
add_line('double114', 'b/1', 't/2');
add_line('double114', 't/1', 'y/1');
vu114 = '';
try
    sim('double114');
catch err
    vu114 = err.identifier;
end
assert(strcmp(vu114, 'Simulink:Data:DuplicateDefinition'), ...
       'un objet de table dans le dictionnaire et dans l''espace de base');
evalin('base', 'clear tailles114');
r114 = sim('double114');
assert(r114.yout(1) == 5, 'l''objet du dictionnaire seul : la table lue au point (1, 1)');
bdclose('all');
evalin('base', ['clear nombre114 ligne114 desordre114 vide114 reference114 ' ...
                'referenceClasse114 deuxPoints114']);
Simulink.data.dictionary.closeAll('-discard');
rmdir(dossier114, 's');

disp('donnees de simulink : toutes les verifications passent');

function ranger114(ou, nom, valeur, section)
    switch ou
        case 'base'
            assignin('base', nom, valeur);
        case 'modele'
            assignin(get_param('bat114', 'ModelWorkspace'), nom, valeur);
        otherwise
            assignin(section, nom, valeur);
    end
end

function t = texteErreur114(e)
    if isa(e, 'MException')
        t = sprintf('%s (%s)', e.identifier, e.message);
    else
        t = 'aucune erreur';
    end
end

function poserPropriete(objet, nom, valeur)
    objet.(nom) = valeur; %#ok<NASGU>
end
