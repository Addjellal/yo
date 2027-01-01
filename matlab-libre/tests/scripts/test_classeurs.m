% test_classeurs.m — classeurs Excel (.xlsx) : lecture, écriture, défauts.
% Les classeurs à lire sont écrits ici en XML puis rangés par ZIP : ils ne
% doivent rien à notre écrivain. Le nombre de série du 1er janvier 2021 est
% 44197 dans le calendrier 1900 et 42735 dans le calendrier 1904.
disp('--- classeurs ---');
dossier = tempname;
mkdir(dossier);

%% Lecture : textes partagés et en ligne, logiques, erreurs, dates, formules
partages = ['<sst xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">' ...
            '<si><t>nom</t></si><si><r><t>a &amp; </t></r><r><t>b</t></r></si></sst>'];
donnees = ['<row r="1"><c r="A1" t="s"><v>0</v></c><c r="B1" t="inlineStr"><is><t>note</t>' ...
           '</is></c><c r="C1" t="str"><v>jour</v></c></row>' ...
           '<row r="2"><c r="A2" t="s"><v>1</v></c><c r="B2"><v>1.5</v></c>' ...
           '<c r="C2" s="1"><v>44197</v></c></row>' ...
           '<row r="4"><c r="A4" t="b"><v>1</v></c><c r="B4" t="e"><v>#N/A</v></c>' ...
           '<c r="C4" s="1"><f>C2+1</f><v>44198.5</v></c></row>'];
f = classeur(dossier, 'lu.xlsx', donnees, partages, '', '');
C = readcell(f);
assert(isequal(size(C), [4 3]));
assert(isequal(C(1, :), {'nom', 'note', 'jour'}) && strcmp(C{2, 1}, 'a & b') && C{2, 2} == 1.5);
assert(C{2, 3} == datetime(2021, 1, 1) && C{4, 3} == datetime(2021, 1, 2, 12, 0, 0));
assert(all(cellfun(@(v) isa(v, 'missing'), C(3, :))));
assert(islogical(C{4, 1}) && C{4, 1} && isa(C{4, 2}, 'missing'));
[num, txt, brut] = xlsread(f);
assert(isequaln(num(:, 1:2), [NaN 1.5; NaN NaN; 1 NaN]) && num(1, 3) == 44197);
assert(strcmp(txt{2, 1}, 'a & b') && strcmp(brut{4, 2}, '#N/A'));
assert(isequal(sheetnames(f), ["Données"; "Vide"]));
assert(isempty(readmatrix(f, 'Sheet', 'Vide')));
T = readtable(f, 'Range', 'A1:C2');
assert(isequal(T.Properties.VariableNames, {'nom', 'note', 'jour'}));
assert(T.note == 1.5 && T.jour == datetime(2021, 1, 1));
assert(readmatrix(f, 'Range', 'B2:B2') == 1.5);

% Le calendrier 1904 : 1462 jours d'écart.
f = classeur(dossier, 'mac.xlsx', strrep(donnees, '44197', '42735'), partages, ...
             '<workbookPr date1904="1"/>', '');
C = readcell(f);
assert(C{2, 3} == datetime(2021, 1, 1));
writematrix(datetime(2021, 1, 1), f, 'Sheet', 'Vide');
C = readcell(f, 'Sheet', 'Vide');
assert(C{1} == datetime(2021, 1, 1));

% Cases fusionnées : la valeur est à la première.
f = classeur(dossier, 'fus.xlsx', ['<row r="1"><c r="A1"><v>7</v></c></row>' ...
             '<row r="2"><c r="A2"><v>1</v></c><c r="B2"><v>2</v></c></row>'], partages, ...
             '', '<mergeCells count="1"><mergeCell ref="A1:B1"/></mergeCells>');
assert(isequaln(readmatrix(f), [7 NaN; 1 2]));

%% Aller et retour
f = fullfile(dossier, 'neuf.xlsx');
M = [1 2.5 -3; 1e-300 pi 1e300];
writematrix(M, f);
assert(isequal(readmatrix(f), M));
C = {'é <&> "x"', 1, true; datetime(2020, 2, 29), '  bords ', 0.1};
writecell(C, f, 'Sheet', 'Cases');
assert(isequal(readcell(f, 'Sheet', 'Cases'), C));
assert(isequal(sheetnames(f), ["Sheet1"; "Cases"]));
assert(isequal(readmatrix(f), M));
T = table([1; 2], {'un'; 'deux'}, [true; false], 'VariableNames', {'n', 'mot', 'vrai'});
writetable(T, f, 'Sheet', 'Table');
lue = readtable(f, 'Sheet', 'Table');
assert(isequal(lue.n, T.n) && isequal(lue.mot, T.mot));
assert(isequal(double(lue.vrai), [1; 0]));
noms = {'n', 'mot', 'vrai'};
assert(isequal(lue.Properties.VariableNames, noms));

%% WriteMode, Range, et les autres feuilles gardées
f = fullfile(dossier, 'modes.xlsx');
writematrix(magic(3), f);
writematrix([0 0], f, 'Range', 'B2');
attendu = magic(3);
attendu(2, 2:3) = 0;
assert(isequal(readmatrix(f), attendu));
writematrix([9 9 9], f, 'WriteMode', 'append');
assert(isequal(readmatrix(f), [attendu; 9 9 9]));
writematrix(5, f, 'Sheet', 'Autre');
writematrix(4, f, 'Sheet', 'Sheet1', 'WriteMode', 'overwritesheet');
assert(isequal(readmatrix(f), 4) && readmatrix(f, 'Sheet', 'Autre') == 5);
writematrix(6, f, 'WriteMode', 'replacefile');
assert(isequal(sheetnames(f), "Sheet1") && readmatrix(f) == 6);
writematrix([1; 2], f, 'Sheet', 'Loin', 'Range', 'C3');
assert(isequal(readmatrix(f, 'Sheet', 'Loin', 'Range', 'C3:C4'), [1; 2]));

%% Options d'import
f = fullfile(dossier, 'options.xlsx');
writecell({'a', 'b'; 1, 'x'; 2, 'y'}, f);
o = detectImportOptions(f);
assert(isequal(o.VariableNames, {'a', 'b'}) && isequal(o.VariableTypes, {'double', 'char'}));
o = setvartype(o, 'b', 'string');
T = readtable(f, o);
assert(isequal(T.b, ["x"; "y"]));
o.SelectedVariableNames = {'a'};
assert(isequal(readmatrix(f, o), [1; 2]));
[a, b] = readvars(f);
assert(isequal(a, [1; 2]) && isequal(b, {'x'; 'y'}));
A = importdata(fullfile(dossier, 'neuf.xlsx'));
assert(isequal(A.data.Sheet1, M));

%% xlswrite et xlsread
f = fullfile(dossier, 'ancien.xlsx');
[ok, message] = xlswrite(f, {'t', 'u'; 1, 2});
assert(ok && isempty(message.message));
[num, txt] = xlsread(f);
assert(isequal(num, [1 2]) && isequal(txt, {'t', 'u'}));

%% Un fichier abîmé est une erreur, et il reste tel quel
f = fullfile(dossier, 'neuf.xlsx');
fid = fopen(f);
octets = fread(fid, Inf, '*uint8');
fclose(fid);
abime = fullfile(dossier, 'abime.xlsx');
for garde = [0 10 100 round(numel(octets) / 2) numel(octets) - 5]
    fid = fopen(abime, 'w');
    fwrite(fid, octets(1:garde));
    fclose(fid);
    refus(@() readmatrix(abime), 'MATLAB:spreadsheet:book:fileOpen');
    refus(@() writematrix(1, abime, 'Sheet', 'Z'), 'MATLAB:spreadsheet:book:fileOpen');
    infos = dir(abime);
    assert(infos.bytes == garde);
end
% Une entité XML déclarée, qui pourrait gonfler sans fin, est refusée.
mauvais = classeur(dossier, 'entite.xlsx', donnees, ...
                   ['<!DOCTYPE sst [<!ENTITY a "aaaa">]>' partages], '', '');
refus(@() readcell(mauvais), 'MATLAB:spreadsheet:book:fileOpen');
mauvais = classeur(dossier, 'rang.xlsx', strrep(donnees, 't="s"><v>1<', 't="s"><v>99<'), ...
                   partages, '', '');
refus(@() readcell(mauvais), 'MATLAB:spreadsheet:book:fileOpen');

%% Ce que MatLibre ne sait pas traiter est refusé, sans fichier écrit
for ext = {'.xls', '.xlsb', '.ods'}
    f = fullfile(dossier, ['refus' ext{1}]);
    refus(@() writematrix(1, f), 'MATLAB:spreadsheet:book:unsupportedFormat');
    assert(~isfile(f));
    fid = fopen(f, 'w');
    fwrite(fid, 'x');
    fclose(fid);
    refus(@() readtable(f), 'MATLAB:spreadsheet:book:unsupportedFormat');
end
f = fullfile(dossier, 'son.flac');
refus(@() audiowrite(f, [0; 1], 8000), 'audio:audiowrite:unsupportedFormat');
assert(~isfile(f));
fid = fopen(f, 'w');
fwrite(fid, ['fLaC' zeros(1, 60)]);
fclose(fid);
refus(@() audioread(f), 'audio:audioread:unsupportedFormat');

rmdir(dossier, 's');
disp('classeurs : toutes les verifications passent');

function f = classeur(dossier, nom, lignes, partages, proprietes, apres)
% Un classeur de deux feuilles, écrit morceau par morceau.
    base = tempname;
    tete = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>';
    ns = 'xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main"';
    od = 'http://schemas.openxmlformats.org/officeDocument/2006/relationships';
    pr = 'http://schemas.openxmlformats.org/package/2006/relationships';
    ct = 'application/vnd.openxmlformats-officedocument.spreadsheetml.';
    ecrire(base, '[Content_Types].xml', [tete ...
        '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">' ...
        '<Default Extension="rels" ContentType="application/vnd.openxmlformats-' ...
        'package.relationships+xml"/><Default Extension="xml" ContentType="application/xml"/>' ...
        '<Override PartName="/xl/workbook.xml" ContentType="' ct 'sheet.main+xml"/>' ...
        '<Override PartName="/xl/styles.xml" ContentType="' ct 'styles+xml"/>' ...
        '<Override PartName="/xl/sharedStrings.xml" ContentType="' ct 'sharedStrings+xml"/>' ...
        '<Override PartName="/xl/worksheets/s1.xml" ContentType="' ct 'worksheet+xml"/>' ...
        '<Override PartName="/xl/worksheets/s2.xml" ContentType="' ct 'worksheet+xml"/>' ...
        '</Types>']);
    ecrire(base, '_rels/.rels', [tete '<Relationships xmlns="' pr '"><Relationship Id="r1" ' ...
        'Type="' od '/officeDocument" Target="xl/workbook.xml"/></Relationships>']);
    ecrire(base, 'xl/workbook.xml', [tete '<workbook ' ns ' xmlns:r="' od '">' proprietes ...
        '<sheets><sheet name="Données" sheetId="1" r:id="r1"/>' ...
        '<sheet name="Vide" sheetId="2" r:id="r2"/></sheets></workbook>']);
    ecrire(base, 'xl/_rels/workbook.xml.rels', [tete '<Relationships xmlns="' pr '">' ...
        '<Relationship Id="r1" Type="' od '/worksheet" Target="worksheets/s1.xml"/>' ...
        '<Relationship Id="r2" Type="' od '/worksheet" Target="worksheets/s2.xml"/>' ...
        '<Relationship Id="r3" Type="' od '/styles" Target="styles.xml"/>' ...
        '<Relationship Id="r4" Type="' od '/sharedStrings" Target="sharedStrings.xml"/>' ...
        '</Relationships>']);
    ecrire(base, 'xl/styles.xml', [tete '<styleSheet ' ns '><fonts count="1"><font/></fonts>' ...
        '<fills count="1"><fill/></fills><borders count="1"><border/></borders>' ...
        '<cellStyleXfs count="1"><xf/></cellStyleXfs><cellXfs count="2"><xf numFmtId="0"/>' ...
        '<xf numFmtId="14" applyNumberFormat="1"/></cellXfs></styleSheet>']);
    ecrire(base, 'xl/sharedStrings.xml', [tete partages]);
    ecrire(base, 'xl/worksheets/s1.xml', [tete '<worksheet ' ns '><sheetData>' lignes ...
        '</sheetData>' apres '</worksheet>']);
    ecrire(base, 'xl/worksheets/s2.xml', [tete '<worksheet ' ns '><sheetData/></worksheet>']);
    f = fullfile(dossier, nom);
    zip([f '.zip'], {'[Content_Types].xml', '_rels', 'xl'}, base);
    movefile([f '.zip'], f);
    rmdir(base, 's');
end

function ecrire(base, nom, texte)
    f = fullfile(base, nom);
    [parent, ~] = fileparts(f);
    if ~isfolder(parent), mkdir(parent); end
    fid = fopen(f, 'w', 'n', 'UTF-8');
    fprintf(fid, '%s', texte);
    fclose(fid);
end

function refus(action, identifiant)
% L'action doit échouer, avec cet identifiant.
    try
        action();
    catch e
        assert(strcmp(e.identifier, identifiant), ...
               sprintf('%s attendu, %s obtenu : %s', identifiant, e.identifier, e.message));
        return
    end
    error('test:pasDErreur', 'Aucune erreur, %s attendu.', identifiant);
end
