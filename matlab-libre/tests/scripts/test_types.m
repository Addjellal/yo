% test_types.m — types de données : duration, calendarDuration, datetime,
% categorical, table, timetable, containers.Map et tableaux creux.
% Les valeurs de référence viennent de la documentation MathWorks ou d'un
% calcul indépendant (calendrier grégorien proleptique).
disp('--- types ---');

%% ---------------------------------------------------------------- duration
d = hours(2) + minutes(30);
assert(strcmp(class(d), 'duration'));
assert(seconds(d) == 9000);
assert(abs(hours(d) - 2.5) < 1e-12);
assert(minutes(d) == 150);
assert(strcmp(strtrim(char(d)), '2.5 hr'));      % format hérité de hours

e = duration(1, 15, 30);
assert(seconds(e) == 4530);
assert(strcmp(char(e), '01:15:30'));
assert(d > e);
assert(~(d < e));
assert(d ~= e);

% Millisecondes et formats d'horloge.
f = duration(0, 0, 1.5);
f.Format = 'hh:mm:ss.SSS';
assert(strcmp(char(f), '00:00:01.500'));
assert(milliseconds(f) == 1500);

% Tableau de durées : indexation, end, tri, somme.
v = seconds([60 120 180]);
assert(numel(v) == 3);
assert(seconds(v(2)) == 120);
assert(seconds(v(end)) == 180);
assert(seconds(sum(v)) == 360);
assert(isequal(seconds(sort(seconds([3 1 2]))), [1 2 3]));
assert(seconds(max(v)) == 180);
assert(seconds(abs(seconds(-5))) == 5);

% Arithmétique mixte.
assert(seconds(days(1)) == 86400);
assert(seconds(years(1)) == 31556952);           % 365,2425 jours
assert(hours(days(1)) == 24);
assert(seconds(seconds(10) * 3) == 30);
assert(seconds(10) / seconds(5) == 2);

%% -------------------------------------------------------- calendarDuration
cd1 = calmonths(3) + caldays(2);
assert(strcmp(class(cd1), 'calendarDuration'));
assert(calmonths(cd1) == 3);
assert(caldays(cd1) == 2);
assert(strcmp(strtrim(char(cd1)), '3mo 2d'));

cd2 = calyears(1) + calmonths(2) + caldays(3) + hours(4);
assert(calmonths(cd2) == 14);
assert(calyears(cd2) == 1);
assert(seconds(time(cd2)) == 14400);
assert(strcmp(strtrim(char(cd2)), '1y 2mo 3d 04:00:00'));
assert(calmonths(calmonths(3) * 2) == 6);
assert(calweeks(caldays(14)) == 2);

%% ---------------------------------------------------------------- datetime
t = datetime(2024, 2, 29, 13, 30, 0);
assert(strcmp(class(t), 'datetime'));
assert(year(t) == 2024 && month(t) == 2 && day(t) == 29);
assert(hour(t) == 13 && minute(t) == 30 && second(t) == 0);
assert(strcmp(char(t), '29-Feb-2024 13:30:00'));
assert(quarter(t) == 1);
assert(week(t) == 9);                            % semaine ISO 8601
assert(weekday(t) == 5);                         % jeudi
assert(~isweekend(t));
assert(strcmp(day(t, 'name'), 'Thursday'));

% Différence de dates : duration ; somme avec une durée de calendrier.
t2 = datetime(2024, 3, 1);
assert(seconds(t2 - t) == 37800);                % 10 h 30 min
assert(strcmp(char(t + caldays(1)), '01-Mar-2024 13:30:00'));
assert(strcmp(char(datetime(2024, 1, 31) + calmonths(1)), '29-Feb-2024'));

% Comparaisons, tri, extremums.
liste = [datetime(2024,1,3), datetime(2024,1,1), datetime(2024,1,2)];
assert(numel(liste) == 3);
trie = sort(liste);
assert(day(trie(1)) == 1 && day(trie(3)) == 3);
assert(day(max(liste)) == 3);
assert(day(min(liste)) == 1);

% Conversions documentées.
assert(datenum(datetime(2024, 1, 1)) == datenum(2024, 1, 1));
assert(posixtime(datetime(1970, 1, 1)) == 0);
assert(exceltime(datetime(1900, 1, 1)) == 2);
assert(abs(juliandate(datetime(2000, 1, 1, 12, 0, 0)) - 2451545) < 1e-6);

% Lecture de texte et format d'entrée.
assert(year(datetime('2024-05-17')) == 2024);
u = datetime('17/05/2024', 'InputFormat', 'dd/MM/uuuu');
assert(month(u) == 5 && day(u) == 17);
% Les identifiants de la page « datetime », sur son exemple : le 9 avril
% 2014 à 21 h 41 min 6,12345 s ; un texte entre apostrophes est écrit tel
% quel, et les décimales sont coupées, non arrondies.
instant = datetime(2014, 4, 9, 21, 41, 6.12345);
formats = {'y', '2014', 'yy', '14', 'yyy', '2014', 'yyyyy', '02014', 'u', '2014', 'Q', '2', ...
           'QQ', '02', 'QQQ', 'Q2', 'M', '4', 'MM', '04', 'MMM', 'Apr', 'MMMM', 'April', ...
           'MMMMM', 'A', 'd', '9', 'dd', '09', 'D', '99', 'DDD', '099', 'e', '4', 'ee', '04', ...
           'eee', 'Wed', 'eeee', 'Wednesday', 'eeeee', 'W', 'a', 'PM', 'h', '9', 'hh', '09', ...
           'H', '21', 'm', '41', 's', '6', 'ss', '06', 'SSS', '123', ...
           'uuuu-MM-dd''T''HH:mm:ss', '2014-04-09T21:41:06', ...
           'eeee, MMMM d, yyyy h:mm a', 'Wednesday, April 9, 2014 9:41 PM', ...
           '''le'' d ''o''''clock''', 'le 9 o''clock'};
for k = 1:2:numel(formats)
    assert(strcmp(char(instant, formats{k}), formats{k + 1}), 'format %s', formats{k});
end
assert(datetime('2014-04-09T21:41:06', 'InputFormat', 'uuuu-MM-dd''T''HH:mm:ss') == ...
       datetime(2014, 4, 9, 21, 41, 6));
assert(datetime('8/6/2024 5:07 PM', 'InputFormat', 'M/d/yyyy h:mm a') == ...
       datetime(2024, 8, 6, 17, 7, 0));
assert(datetime('12:30 AM 01/02/2024', 'InputFormat', 'hh:mm a dd/MM/uuuu') == ...
       datetime(2024, 2, 1, 0, 30, 0));
% Un texte illisible donne NaT parmi d'autres ; seul, une erreur.
d = datetime({'2020-01-05', '2020-xx-05', '', '2020-02-07'}, 'InputFormat', 'yyyy-MM-dd');
assert(isequal(isnat(d), [false true true false]) && day(d(4)) == 7);
refuse = false;
try
    datetime({'mardi', 'jeudi'}, 'InputFormat', 'yyyy-MM-dd');
catch e
    refuse = strcmp(e.identifier, 'MATLAB:datetime:ParseErr');
end
assert(refuse, 'aucun texte lisible');

% dateshift et between.
assert(strcmp(char(dateshift(t, 'start', 'month')), '01-Feb-2024 00:00:00'));
assert(strcmp(char(dateshift(t, 'start', 'year')),  '01-Jan-2024 00:00:00'));
ecart = between(datetime(2024,1,31), datetime(2024,3,1));
assert(calmonths(ecart) == 1 && caldays(ecart) == 1);

% Valeur manquante.
assert(isnat(NaT));
assert(~isnat(t));
assert(isdatetime(t) && ~isdatetime(1));

%% ------------------------------------------------------------- categorical
c = categorical({'petit', 'grand', 'petit'});
assert(iscategorical(c));
assert(isequal(categories(c), {'grand'; 'petit'}));
assert(isequal(countcats(c), [1 2]));
assert(isequal(double(c), [2 1 2]));
assert(isequal(cellstr(c), {'petit', 'grand', 'petit'}));
assert(iscategory(c, 'grand'));
assert(~iscategory(c, 'moyen'));
assert(sum(c == 'petit') == 2);

% Catégories ordonnées : les comparaisons deviennent licites.
o = categorical({'bas', 'haut', 'moyen'}, {'bas', 'moyen', 'haut'}, {}, 'Ordinal', true);
assert(isordinal(o));
assert(o(1) < o(2));
assert(o(3) < o(2));
assert(isequal(cellstr(sort(o)), {'bas', 'moyen', 'haut'}));

% Manipulation de l'ensemble des catégories.
c2 = addcats(c, {'moyen'});
assert(numel(categories(c2)) == 3);
c3 = removecats(c2, {'moyen'});
assert(numel(categories(c3)) == 2);
c4 = renamecats(c, {'grand', 'petit'}, {'G', 'P'});
assert(isequal(categories(c4), {'G'; 'P'}));
c5 = mergecats(c, {'petit', 'grand'}, 'tous');
assert(numel(categories(c5)) == 1);
assert(countcats(c5) == 3);

% Valeur hors de l'ensemble : indéfinie.
c6 = categorical({'a', 'z'}, {'a'});
assert(isequal(isundefined(c6), [false true]));

%% -------------------------------------------------------------------- table
t1 = table([1; 2; 3], {'a'; 'b'; 'c'}, 'VariableNames', {'n', 'lettre'});
assert(istable(t1));
assert(height(t1) == 3 && width(t1) == 2);
assert(isequal(size(t1), [3 2]));
assert(isequal(t1.n, [1; 2; 3]));
assert(isequal(t1.Properties.VariableNames, {'n', 'lettre'}));

% Sous-table et extraction par accolades.
sous = t1(2:3, :);
assert(height(sous) == 2);
assert(isequal(sous.n, [2; 3]));
assert(t1{1, 1} == 1);
assert(isequal(t1{:, 'n'}, [1; 2; 3]));

% Ajout, suppression et renommage de variables.
t1.carre = t1.n .^ 2;
assert(isequal(t1.carre, [1; 4; 9]));
t2 = removevars(t1, 'carre');
assert(width(t2) == 2);
t3 = renamevars(t2, 'n', 'nombre');
assert(isequal(t3.Properties.VariableNames, {'nombre', 'lettre'}));
t4 = addvars(t2, [10; 20; 30], 'NewVariableNames', {'poids'});
assert(isequal(t4.poids, [10; 20; 30]));

% Tri, tête et queue.
t5 = sortrows(t1, 'n', 'descend');
assert(isequal(t5.n, [3; 2; 1]));
assert(height(head(t1, 2)) == 2);
assert(isequal(tail(t1, 1).n, 3));

% Conversions.
m = array2table([1 2; 3 4]);
assert(isequal(m.Properties.VariableNames, {'A1', 'A2'}));
assert(isequal(table2array(m), [1 2; 3 4]));
cellules = cell2table({1, 'a'; 2, 'b'}, 'VariableNames', {'n', 's'});
assert(isequal(cellules.n, [1; 2]));
assert(isequal(table2cell(cellules), {1, 'a'; 2, 'b'}));
clear s
s(1).a = 1; s(1).b = 'x'; s(2).a = 2; s(2).b = 'y';
ts = struct2table(s);
assert(isequal(ts.Properties.VariableNames, {'a', 'b'}));
assert(isequal(ts.a, [1; 2]));
assert(isequal(ts.b, {'x'; 'y'}));

% Concaténation verticale.
t6 = [t2; t2];
assert(height(t6) == 6);

% Calculs groupés et jointures.
g = table([1; 2; 3], {'x'; 'y'; 'x'}, 'VariableNames', {'v', 'g'});
r = groupsummary(g, 'g', 'sum', 'v');
assert(height(r) == 2);
assert(isequal(r.GroupCount, [2; 1]));
assert(isequal(r.sum_v, [4; 2]));

ja = table([1; 2], {'a'; 'b'}, 'VariableNames', {'k', 'n'});
jb = table([2; 1], [20; 10], 'VariableNames', {'k', 'm'});
jj = innerjoin(ja, jb);
assert(height(jj) == 2);
assert(isequal(jj.m, [10; 20]));

% varfun sur des colonnes numériques.
vf = varfun(@sum, t2(:, 'n'));
assert(vf.sum_n == 6);

% Lecture et écriture d'un fichier délimité.
% tempdir finit par un séparateur, comme dans MATLAB : [tempdir 'f'] est
% un fichier du dossier temporaire, non '/tmpf' à la racine du disque.
dossierTemporaire = tempdir;
assert(any(dossierTemporaire(end) == '/\'));
chemin = [tempdir 'matlibre_test_table.csv'];
writetable(t2, chemin);
relu = readtable(chemin);
assert(isequal(relu.Properties.VariableNames, {'n', 'lettre'}));
assert(isequal(relu.n, [1; 2; 3]));
delete(chemin);

%% --------------------------------------------------------------- timetable
temps = datetime(2024, 1, 1) + caldays(0:2)';
tt = timetable(temps, [10; 20; 30], 'VariableNames', {'mesure'});
assert(istimetable(tt));
assert(height(tt) == 3 && width(tt) == 1);
assert(isequal(tt.mesure, [10; 20; 30]));
assert(isregular(tt));
assert(numel(tt.Properties.RowTimes) == 3);

tt2 = tt(2:3, :);
assert(height(tt2) == 2);
assert(isequal(tt2.mesure, [20; 30]));

% Aller-retour avec table.
plate = timetable2table(tt);
assert(istable(plate));
assert(width(plate) == 2);
retour = table2timetable(plate);
assert(istimetable(retour));
assert(isequal(retour.mesure, [10; 20; 30]));

% Ré-échantillonnage linéaire sur un sous-ensemble d'instants.
re = retime(tt, datetime(2024, 1, 1) + caldays([0; 2]), 'linear');
assert(isequal(re.mesure, [10; 30]));

%% ------------------------------------------------------------ containers.Map
carte = containers.Map({'un', 'deux'}, {1, 2});
assert(carte.Count == 2);
assert(carte('un') == 1);
carte('trois') = 3;
assert(carte.Count == 3);
assert(isKey(carte, 'trois'));
copie = carte;                       % sémantique de poignée
copie('quatre') = 4;
assert(carte.Count == 4);
remove(carte, 'quatre');
assert(carte.Count == 3);
% Rangée dans une structure ou une cellule, la carte reste une poignée :
% on y écrit à travers le champ, et l'original le voit.
porteuse.carte = carte;
porteuse.carte('cinq') = 5;
casier = {carte};
casier{1}('six') = 6;
assert(isKey(carte, 'cinq') && isKey(carte, 'six') && carte.Count == 5, ...
       'une ecriture a travers un champ ou une case touche la carte partagee');
refuseNiveau = false;
try
    porteuse.carte('cinq').x = 1;
catch err
    refuseNiveau = strcmp(err.identifier, 'MATLAB:Containers:Map:OnlyOneLevel');
end
assert(refuseNiveau, 'un seul niveau d''indexation dans une carte');
remove(carte, 'cinq');
remove(carte, 'six');
% Des clés numériques se rangent dans l'ordre des nombres.
assert(isequal(keys(containers.Map([10 9 -1 2.5], {1, 2, 3, 4})), {-1, 2.5, 9, 10}));

%% ------------------------------------------------------------------- creux
A = sparse([1 3], [2 3], [5 7], 3, 3);
assert(issparse(A));
assert(nnz(A) == 2);
assert(A(1, 2) == 5);
assert(isequal(full(A), [0 5 0; 0 0 0; 0 0 7]));
assert(~issparse(full(A)));
B = speye(3);
assert(nnz(B) == 3);
assert(isequal(full(B * A), full(A)));

%% ------------------------------------------------- structures : champ ajouté
% Les dimensions de struct sont celles de la cellule qui n'a pas un seul
% élément (page struct) ; « {} » donne un tableau 0×0.
assert(isequal(size(struct('x', {1 2; 3 4})), [2 2]));
assert(isequal(size(struct('x', {1; 2}, 'y', 'c')), [2 1]));
assert(isequal(size(struct('a', {}, 'b', {1 2})), [0 0]));
assert(isscalar(struct('a', {{1 2}}, 'b', {3})));
taillesRefusees = false;
try
    struct('a', {1 2}, 'b', {1; 2});
catch
    taillesRefusees = true;
end
assert(taillesRefusees, 'deux cellules de tailles différentes');
clear q
q(1).a = 1;
q(1).b = 2;                          % ajout d'un champ par indexation
assert(isequal(fieldnames(q), {'a'; 'b'}));
clear w
w(1).a = 1; w(2).a = 2; w(2).b = 'y';
assert(isequal(fieldnames(w), {'a'; 'b'}));
assert(isempty(w(1).b));

%% ------------------------------------------------------------ matlab.lang
% Les exemples de la page makeValidName, et ses options.
assert(strcmp(matlab.lang.makeValidName('mon nom'), 'monNom'), ...
       'un blanc s''efface, la minuscule qui le suit devient capitale');
[nomsRendus, nomsModifies] = matlab.lang.makeValidName( ...
    {'Item_#', 'Price/Unit', '1st order', 'Contact'});
assert(isequal(nomsRendus, {'Item__', 'Price_Unit', 'x1stOrder', 'Contact'}));
assert(islogical(nomsModifies) && isequal(nomsModifies, [true true true false]));
assert(isequal(matlab.lang.makeValidName({'Item_#', 'Price/Unit'}, ...
                                         'ReplacementStyle', 'delete'), {'Item_', 'PriceUnit'}));
assert(isequal(matlab.lang.makeValidName(["Item_#" "Price/Unit"], ...
                                         ReplacementStyle="hex"), ["Item_0x23" "Price0x2FUnit"]));
assert(strcmp(matlab.lang.makeValidName('1a', 'Prefix', 'm_'), 'm_1a'));
assert(strcmp(matlab.lang.makeValidName('_id'), 'x_id'));
assert(strcmp(matlab.lang.makeValidName('end'), 'xEnd'), 'un mot réservé');
assert(strcmp(matlab.lang.makeValidName('été'), 'x_t_'), 'un accent compte pour un caractère');
assert(strcmp(matlab.lang.makeValidName(''), 'x'));
prefixeRefuse = false;
try
    matlab.lang.makeValidName('a b', 'Prefix', '1');
catch
    prefixeRefuse = true;
end
assert(prefixeRefuse);
assert(strcmp(matlab.lang.makeValidName('2eme'), 'x2eme'));
assert(isequal(matlab.lang.makeUniqueStrings({'a', 'a'}), {'a', 'a_1'}));
assert(isvarname('abc'));
assert(~isvarname('2a'));

%% ------------------------------------------- remise en forme des tables
% stack empile plusieurs variables en une, avec une colonne indicatrice.
tableLarge = table([1; 2], [10; 20], [100; 200], 'VariableNames', {'a', 'b', 'c'});
[tableHaute, indicesSources] = stack(tableLarge, {'b', 'c'});
assert(height(tableHaute) == 4 && width(tableHaute) == 3);
assert(isequal(tableHaute.Properties.VariableNames, {'a', 'Indicator', 'Value'}));
assert(isequal(tableHaute.Value', [10 100 20 200]));
assert(isequal(indicesSources', [1 1 2 2]));
assert(isequal(tableHaute.a', [1 1 2 2]));
% Les noms sont réglables, et unstack refait la table de départ.
tableNommee = stack(tableLarge, {'b', 'c'}, ...
                    'NewDataVariableName', 'valeur', 'IndexVariableName', 'quoi');
tableRefaite = unstack(tableNommee, 'valeur', 'quoi');
assert(height(tableRefaite) == 2);
assert(isequal(tableRefaite.Properties.VariableNames, {'a', 'b', 'c'}));
assert(isequal(tableRefaite.b', [10 20]) && isequal(tableRefaite.c', [100 200]));
% unstack seul, sur une table déjà haute.
tableEmpilee = table([1; 1; 2; 2], {'b'; 'c'; 'b'; 'c'}, [10; 100; 20; 200], ...
                     'VariableNames', {'g', 'quoi', 'v'});
tableEtalee = unstack(tableEmpilee, 'v', 'quoi');
assert(height(tableEtalee) == 2);
assert(isequal(tableEtalee.b', [10 20]));
% Deux valeurs dans la même case : il faut une fonction d'agrégation.
tableDouble = table([1; 1], {'b'; 'b'}, [10; 20], 'VariableNames', {'g', 'quoi', 'v'});
erreurAttrapee = false;
try
    unstack(tableDouble, 'v', 'quoi');
catch
    erreurAttrapee = true;
end
assert(erreurAttrapee);
assert(unstack(tableDouble, 'v', 'quoi', 'AggregationFunction', @sum).b == 30);
% rows2vars transpose.
tableTransposee = rows2vars(table([1; 2], [3; 4], 'VariableNames', {'a', 'b'}));
assert(isequal(tableTransposee.Properties.VariableNames, ...
               {'OriginalVariableNames', 'Var1', 'Var2'}));
assert(isequal(tableTransposee.Var1', [1 3]));
% mergevars réunit, splitvars sépare.
tableFusionnee = mergevars(tableLarge, {'a', 'b'});
assert(isequal(size(tableFusionnee.a), [2 2]));
assert(isequal(tableFusionnee.Properties.VariableNames, {'a', 'c'}));
tableSeparee = splitvars(tableFusionnee);
assert(isequal(tableSeparee.Properties.VariableNames, {'a_1', 'a_2', 'c'}));
assert(isequal(splitvars(table([1 2; 3 4], 'VariableNames', {'ab'})).Properties.VariableNames, ...
               {'ab_1', 'ab_2'}));

%% ---------------------------------------------- sélecteurs d'indexation
% timerange choisit des lignes par période, avec les quatre bornes.
tableTemporelle = timetable(seconds([1; 2; 3; 4]), (10:10:40)');
assert(isequal(tableTemporelle(timerange(seconds(2), seconds(4)), :).Var1', [20 30]));
assert(isequal(tableTemporelle(timerange(seconds(2), seconds(4), 'closed'), :).Var1', [20 30 40]));
assert(isequal(tableTemporelle(timerange(seconds(2), seconds(4), 'open'), :).Var1', 30));
assert(isequal(tableTemporelle(timerange(seconds(2), seconds(4), 'openleft'), :).Var1', [30 40]));
% withtol retrouve un instant à une tolérance près.
assert(isequal(tableTemporelle(withtol(seconds(2.05), seconds(0.1)), :).Var1', 20));
assert(isequal(tableTemporelle(withtol(seconds([1.02; 3.05]), seconds(0.1)), :).Var1', [10 30]));
assert(height(tableTemporelle(withtol(seconds(2.5), seconds(0.1)), :)) == 0);
% vartype choisit des variables par type.
tableMelangee = table([1; 2], {'a'; 'b'}, true(2, 1), ...
                      'VariableNames', {'n', 'lettre', 'vrai'});
assert(isequal(tableMelangee(:, vartype('numeric')).Properties.VariableNames, {'n'}));
assert(isequal(tableMelangee(:, vartype('cellstr')).Properties.VariableNames, {'lettre'}));
assert(isequal(tableMelangee(:, vartype('logical')).Properties.VariableNames, {'vrai'}));
assert(width(timetable(seconds([1; 2]), [1; 2], {'a'; 'b'})(:, vartype('numeric'))) == 1);

%% --------------------------------------------------- fuseaux horaires
% Décalage d'hiver et d'été, sur les deux hémisphères.
assert(hours(tzoffset(datetime(2020, 1, 15, 'TimeZone', 'Europe/Paris'))) == 1);
assert(hours(tzoffset(datetime(2020, 7, 15, 'TimeZone', 'Europe/Paris'))) == 2);
assert(~isdst(datetime(2020, 1, 15, 'TimeZone', 'Europe/Paris')));
assert(isdst(datetime(2020, 7, 15, 'TimeZone', 'Europe/Paris')));
assert(hours(tzoffset(datetime(2020, 1, 15, 'TimeZone', 'America/New_York'))) == -5);
assert(hours(tzoffset(datetime(2020, 7, 15, 'TimeZone', 'America/New_York'))) == -4);
assert(hours(tzoffset(datetime(2020, 1, 15, 'TimeZone', 'Australia/Sydney'))) == 11);
assert(hours(tzoffset(datetime(2020, 7, 15, 'TimeZone', 'Australia/Sydney'))) == 10);
assert(hours(tzoffset(datetime(2020, 1, 1, 'TimeZone', 'Asia/Kolkata'))) == 5.5);
% Les bascules de 2020, à la minute : 8 mars aux États-Unis, 29 mars en
% Europe. L'heure qui se répète à l'automne compte pour l'heure d'été,
% comme dans MATLAB.
assert(~isdst(datetime(2020, 3, 8, 1, 59, 0, 'TimeZone', 'America/New_York')));
assert(isdst(datetime(2020, 3, 8, 2, 0, 0, 'TimeZone', 'America/New_York')));
assert(isdst(datetime(2020, 11, 1, 1, 59, 0, 'TimeZone', 'America/New_York')));
assert(~isdst(datetime(2020, 11, 1, 2, 0, 0, 'TimeZone', 'America/New_York')));
assert(~isdst(datetime(2020, 3, 29, 1, 59, 0, 'TimeZone', 'Europe/Paris')));
assert(isdst(datetime(2020, 3, 29, 2, 0, 0, 'TimeZone', 'Europe/Paris')));
assert(isdst(datetime(2020, 10, 25, 2, 59, 0, 'TimeZone', 'Europe/Paris')));
assert(~isdst(datetime(2020, 10, 25, 3, 0, 0, 'TimeZone', 'Europe/Paris')));
% Changer de fuseau décrit le même instant dans une autre heure locale.
dateParis = datetime(2020, 1, 15, 12, 0, 0, 'TimeZone', 'Europe/Paris');
dateUTC = dateParis;
dateUTC.TimeZone = 'UTC';
assert(hour(dateUTC) == 11 && minute(dateUTC) == 0 && second(dateUTC) == 0);
dateNewYork = dateParis;
dateNewYork.TimeZone = 'America/New_York';
assert(hour(dateNewYork) == 6 && minute(dateNewYork) == 0);
dateEte = datetime(2020, 7, 15, 12, 0, 0, 'TimeZone', 'Europe/Paris');
dateTokyo = dateEte;
dateTokyo.TimeZone = 'Asia/Tokyo';
assert(hour(dateTokyo) == 19 && minute(dateTokyo) == 0 && second(dateTokyo) == 0);
% Un décalage fixe est accepté, avec ses minutes.
dateFixe = datetime(2020, 1, 1, 12, 0, 0, 'TimeZone', '+05:30');
assert(hours(tzoffset(dateFixe)) == 5.5);
dateFixe.TimeZone = 'UTC';
assert(hour(dateFixe) == 6 && minute(dateFixe) == 30);
% La table des fuseaux se consulte, et un nom inconnu est refusé.
assert(height(timezones('Europe')) >= 20);
assert(isequal(timezones.Properties.VariableNames, {'Name', 'UTCOffset', 'DSTRule'}));
erreurFuseau = false;
try
    datetime(2020, 1, 1, 'TimeZone', 'Mars/Olympus');
catch
    erreurFuseau = true;
end
assert(erreurFuseau);

%% ------------------------------------------------------ valeurs manquantes
% ismissing reconnait le manquant propre a chaque type : NaN pour un
% nombre, la chaine vide pour du texte.
assert(isequal(ismissing([1 NaN 3]), [false true false]));
assert(isequal(ismissing([1 2 -99], -99), [false false true]));
assert(isequal(ismissing({'a', '', 'c'}), [false true false]));
assert(isequal(ismissing({'a', 'x', 'c'}, {'x'}), [false true false]));
% La chaine vide n'est pas manquante ; <missing> l'est. Un indicateur
% remplace les valeurs manquantes du type (« pour les garder, ajoutez
% missing »). Un tableau de caracteres, des entiers n'en ont pas.
assert(isequal(ismissing(["a" "" missing]), [false false true]));
assert(isequal(ismissing([1 NaN -99], -99), [false false true]));
assert(isequal(ismissing(["a" "Unset" missing], "Unset"), [false true false]));
assert(isequal(ismissing(["a" "Unset" missing], ["Unset" missing]), [false true true]));
assert(isequal(ismissing(['a'; ' ']), [false; false]) && ~any(ismissing(int8([0 1]))));
trouee = table([1; NaN; -99], ["x"; "NA"; missing], {'a'; ''; '.'});
assert(isequal(ismissing(trouee), logical([0 0 0; 1 0 1; 0 1 0])));
assert(isequal(ismissing(trouee, {'' '.' 'NA' NaN -99}), logical([0 0 0; 1 1 1; 1 0 1])));
nette = standardizeMissing(trouee, {'NA', -99, '.'});
assert(isequal(ismissing(nette), logical([0 0 0; 1 1 1; 1 1 1])));
assert(height(rmmissing(nette)) == 1);
assert(isequal(standardizeMissing('a b', ' '), 'a b'));
assert(isequaln(fillmissing(["a" missing "c" missing], 'previous'), ["a" "a" "c" "c"]));
assert(isequaln(fillmissing([missing "a" missing], 'next'), ["a" "a" missing]));
assert(isequal(fillmissing(["a" missing], 'constant', "z"), ["a" "z"]));
assert(isequal(fillmissing({'a', '', 'c'}, 'constant', 'z'), {'a', 'z', 'c'}));
jours = datetime(2020, 1, 1:3);
jours(2) = missing;
assert(isequal(fillmissing(jours, 'linear'), datetime(2020, 1, 1:3)));
assert(isa(fillmissing(single([1 NaN 3]), 'linear'), 'single'));

%% ------------------------------------------------------------ missing
% « [missing 1 2 3 4] », « [missing "a" "b"] » : missing prend la valeur
% manquante du type de ses voisins, dans un crochet comme dans une
% affectation, ou il est refuse.
assert(isequaln([missing 1 2 3 4], [NaN 1 2 3 4]));
assert(isequal(isnat([missing datetime(2014, 1:4, 1)]), [true false false false false]));
assert(isequal(ismissing([missing "a" "b"]), [true false false]));
assert(isequal(ismissing([seconds(1) missing]), [false true]));
x = [3 4 5];
x(2) = missing;
assert(isequaln(x, [3 NaN 5]));
s = struct('x', [1 2]);
s.x(1) = missing;
assert(isequaln(s.x, [NaN 2]));
c = categorical({'a', 'b'});
c(2) = missing;
assert(isequal(isundefined(c), [false true]));
g = table([1; 2], ["a"; "b"]);
g.Var1(2) = missing;
g.Var2(1) = missing;
assert(isequal(ismissing(g), [false true; true false]));
clear m
m(3) = missing;
assert(isa(m, 'missing') && isequal(size(m), [1 3]) && all(ismissing(m)));
assert(isa(missing, 'missing') && ~isequal(missing, missing) && ~(missing == missing));
for refus = {int8([1 2]), true, 'ab'}
    texte = '';
    try
        y = refus{1};
        y(1) = missing;
    catch err
        texte = err.message;
    end
    assert(strcmp(texte, sprintf('Conversion to %s from missing is not possible.', ...
                                 class(refus{1}))), texte);
end

% Une chaine manquante n'est egale a rien, traverse les fonctions de texte
% et rend manquante la somme ou elle entre.
a = ["b" missing "a"];
assert(isequal(a == a, [true false true]) && isequal(a ~= a, [false true false]));
assert(~isequal(a, a) && isequaln(a, a) && ~any(a == string(missing)));
assert(isequal(strcmp(a, a), [true false true]));
assert(ismissing("Jones" + string(missing)) && ismissing(join(a)));
assert(isequaln(upper(a), ["B" missing "A"]) && isequaln(strlength(a), [1 NaN 1]));
assert(isequaln(sort(a), ["a" "b" missing]) && isequaln(sort(a, 'descend'), [missing "b" "a"]));
assert(isequaln(sort(a, 'MissingPlacement', 'first'), [missing "a" "b"]));
assert(isequaln(sort([3 NaN 1], 'descend', 'MissingPlacement', 'last'), [3 1 NaN]));
assert(isequal(sort([3 -4 1], 'ComparisonMethod', 'abs'), [1 3 -4]));
assert(numel(unique([a a])) == 4);
assert(strcmp(sprintf('%s,', a), 'b,<missing>,a,'));
assert(strcmp(jsonencode(a), '["b",null,"a"]') && isequal(cellstr(a), {'b', '', 'a'}));
% « MATLAB expands the array and fills unallocated elements with missing
% values. »
a = ["x" "y"];
a(4) = "z";
assert(isequal(ismissing(a), [false false true false]));

% rmmissing retire les valeurs d'un vecteur, les lignes d'une matrice.
assert(isequal(rmmissing([1 NaN 3]), [1 3]));
assert(isequal(rmmissing([1 NaN; 2 3]), [2 3]));
assert(isequal(rmmissing([1 NaN; 2 3], 2), [1; 2]));
[sansNaN, marque] = rmmissing([1 NaN 3]);
assert(isequal(sansNaN, [1 3]) && isequal(marque(:)', [false true false]));

% standardizeMissing traduit un code d'absence en vrai manquant, ce qui
% permet ensuite a rmmissing de faire son travail.
assert(isequaln(standardizeMissing([1 2 -99], -99), [1 2 NaN]));
propre = standardizeMissing({'a', 'N/A'}, {'N/A'});
assert(isempty(propre{2}));

% Sur une table, le manquant se cherche variable par variable.
tManque = table([1; NaN; 3], {'a'; 'b'; ''}, 'VariableNames', {'x', 'y'});
assert(isequal(size(ismissing(tManque)), [3 2]));
assert(height(rmmissing(tManque)) == 1);

%% ------------------------------------------------- groupes et agregation
[groupes, noms] = findgroups({'b', 'a', 'b'});
assert(isequal(groupes, [2 1 2]));
assert(strcmp(noms{1}, 'a') && strcmp(noms{2}, 'b'));
% Deux classements croises donnent un groupe par couple.
assert(isequal(findgroups([1 1 2], {'x', 'y', 'x'}), [1 2 3]));
% Un manquant n'appartient a aucun groupe.
assert(isnan(sum(findgroups([3 NaN 1]) .* [0 1 0])));

assert(isequal(splitapply(@sum, [1 2 3 4], [1 1 2 2]), [3; 7]));
assert(isequal(splitapply(@(v) [min(v) max(v)], [1 5 2 8], [1 1 2 2]), [1 5; 2 8]));
[moyennes, ecarts] = splitapply(@(v) deal(mean(v), std(v)), [1 3 10 20], [1 1 2 2]);
assert(isequal(moyennes, [2; 15]));
assert(abs(ecarts(1) - sqrt(2)) < 1e-12);

%% ------------------------------------------------------- tableau croise
tCroise = table({'a'; 'a'; 'b'}, [1; 2; 1], [10; 20; 30], ...
                'VariableNames', {'g', 'c', 'v'});
croise = pivot(tCroise, 'Rows', 'g', 'Columns', 'c', ...
               'DataVariable', 'v', 'Method', 'sum');
assert(height(croise) == 2 && width(croise) == 3);
assert(croise.x1(1) == 10 && croise.x2(1) == 20);
% Sans variable de donnees, pivot compte les lignes.
comptes = pivot(tCroise, 'Rows', 'g', 'Columns', 'c');
assert(comptes.x1(2) == 1 && comptes.x2(2) == 0);

%% --------------------------------------------------------------- X.empty
% La seule methode statique que MATLAB donne a toute classe.
assert(isequal(size(double.empty), [0 0]));
assert(isequal(size(double.empty(0, 3)), [0 3]));
assert(strcmp(class(cell.empty(0, 2)), 'cell'));
assert(strcmp(class(int8.empty), 'int8'));
assert(isempty(duration.empty));
videRefuse = false;
try
    double.empty(2, 3);
catch
    videRefuse = true;
end
assert(videRefuse);


% CATEGORICAL accepte les couples nom-valeur apres l'ensemble des
% categories, et les catégorielles ordonnees se comparent.
niveaux = categorical({'faible', 'moyen', 'fort', 'moyen'}, ...
                      {'faible', 'moyen', 'fort'}, 'Ordinal', true);
assert(niveaux(1) < niveaux(2));
assert(niveaux(3) > niveaux(2));
assert(strcmp(char(max(niveaux)), 'fort'));
assert(strcmp(char(min(niveaux)), 'faible'));
[~, positionMax] = max(niveaux);
assert(positionMax == 3);
% Les noms affiches restent acceptes en troisieme position.
renommees = categorical({'a', 'b'}, {'a', 'b'}, {'Alpha', 'Beta'});
assert(isequal(cellstr(categories(renommees))', {'Alpha', 'Beta'}));
% Une catégorielle non ordonnee refuse MAX : « plus grand » n'a pas de
% sens sans ordre.
refuseMax = false;
try
    max(categorical({'x', 'y'}));
catch
    refuseMax = true;
end
assert(refuseMax);
% Un appel a un seul argument marche toujours.
assert(numel(categories(categorical({'x', 'y', 'x'}))) == 2);
disp('categorielles ordonnees : ok');

% TIMETABLE nomme ses variables comme le fait TABLE, et RETIME sait
% construire une grille reguliere.
instantsEssai = datetime(2024, 1, 1) + hours(0:11)';
mesuresEssai = 20 + (0:11)';
serieEssai = timetable(instantsEssai, mesuresEssai);
assert(isequal(serieEssai.Properties.VariableNames, {'mesuresEssai'}));
% « end » se resout sur ce que la chaine vaut a cet endroit, meme quand
% la propriete passe par SUBSREF.
assert(serieEssai.Time(end) == instantsEssai(end));
assert(serieEssai.mesuresEssai(end) == 31);
agregee = retime(serieEssai, 'regular', 'mean', 'TimeStep', hours(4));
assert(height(agregee) == 3);
assert(isequal(agregee.Properties.VariableNames, {'mesuresEssai'}));
% Trois tranches de quatre points : les moyennes sont celles des tranches.
assert(max(abs(agregee.mesuresEssai' - [21.5 25.5 29.5])) < 1e-12);
% La moyenne des moyennes redonne la moyenne generale, les tranches
% etant de meme taille.
assert(abs(mean(agregee.mesuresEssai) - mean(mesuresEssai)) < 1e-12);
% La cadence peut aussi se nommer.
parHeure = retime(serieEssai, 'hourly', 'mean');
assert(height(parHeure) == height(serieEssai));
refuseGrille = false;
try
    retime(serieEssai, 'regular', 'mean');
catch
    refuseGrille = true;
end
assert(refuseGrille, '''regular'' sans TimeStep doit etre refuse');
disp('timetable : ok');

%% ----------------------------------------- resumer, transformer, filtrer
% GROUPSUMMARY reduit chaque groupe a une valeur ; GROUPTRANSFORM garde la
% taille ; GROUPFILTER garde ou jette des groupes entiers. Les trois
% partagent le meme classement.
x = [1 2 3 4];
g = {'a', 'b', 'a', 'b'};
assert(isequal(groupsummary(x, g, 'sum')', [4 6]));
assert(isequal(groupsummary(x, g)', [2 2]), 'sans methode, les effectifs');
assert(isequal(groupsummary(x, g, @max)', [3 4]));
assert(isequal(groupsummary(x, g, 'mean')', [2 3]));
[~, ~, identifiants] = groupsummary(x, g, 'sum');
assert(isequal(identifiants(:)', {'a', 'b'}));
% La somme des sommes par groupe est la somme totale : rien ne se perd.
assert(abs(sum(groupsummary(x, g, 'sum')) - sum(x)) < 1e-12);

y = [1 3 10 20]';
h = {'a'; 'a'; 'b'; 'b'};
assert(isequal(grouptransform(y, h, 'center')', [-1 1 -5 5]));
assert(isequal(size(grouptransform(y, h, 'center')), size(y)), ...
       'la transformation garde la forme');
% Centrer par groupe annule la moyenne de chaque groupe, non la moyenne
% totale : c'est toute la difference avec un centrage global.
centre = grouptransform(y, h, 'center');
assert(abs(mean(centre(1:2))) < 1e-12 && abs(mean(centre(3:4))) < 1e-12);
assert(max(abs(grouptransform(y, h, @(v) v / sum(v)) - [0.25; 0.75; 1/3; 2/3])) < 1e-12);
% Combler les manquants par la moyenne du groupe, non par celle de tout.
avecTrou = [1; NaN; 10; 20];
comble = grouptransform(avecTrou, h, 'meanfill');
assert(abs(comble(2) - 1) < 1e-12, 'la moyenne du groupe a, non de tout');

z = [1 2 3 40]';
assert(isequal(groupfilter(z, h, @(v) mean(v) > 10)', [3 40]));
assert(numel(groupfilter(z, h, @(v) numel(v) >= 2)) == 4, 'les deux groupes passent');
assert(isempty(groupfilter(z, h, @(v) false)));
[~, garde] = groupfilter(z, h, @(v) mean(v) > 10);
assert(isequal(garde(:)', [false false true true]), ...
       'le filtre porte sur le groupe entier, non sur l''element');

% SPRINTFC etiquette element par element, la ou SPRINTF concatene.
assert(isequal(sprintfc('%d', [1 2 3]), {'1', '2', '3'}));
assert(isequal(sprintfc('point %d', 1:2), {'point 1', 'point 2'}));
assert(isequal(size(sprintfc('%.2f', zeros(2, 3))), [2 3]));
assert(strcmp(sprintf('%d ', 1:3), '1 2 3 '), 'SPRINTF, lui, recycle le format');

% TIMEIT : un temps positif, et une fonction lente mesuree plus longue
% qu'une rapide.
t = timeit(@() sum(1:100));
assert(t > 0 && t < 1);
assert(timeit(@() sum(1:100000)) > timeit(@() sum(1:10)), ...
       'plus de travail, plus de temps');

%% ------------------------------------------------ dictionnaires
% Un dictionnaire se copie par valeur : c'est ce qui le separe de
% CONTAINERS.MAP, qui est une poignee et se partage.
d = dictionary(["a", "b"], [1 2]);
assert(d("a") == 1 && d("b") == 2);
assert(numEntries(d) == 2);
d("c") = 3;
assert(numEntries(d) == 3 && d("c") == 3);
% Ecrire sur une cle existante remplace, sans ajouter d'entree.
d("a") = 10;
assert(numEntries(d) == 3 && d("a") == 10);

copie = remove(d, "a");
assert(numEntries(copie) == 2, 'la copie a perdu l''entree');
assert(numEntries(d) == 3, 'et l''original l''a gardee : c''est une valeur');

assert(isKey(d, "b") && ~isKey(d, "z"));
assert(isequal(sort(keys(d))', sort(["a", "b", "c"])));
assert(numel(values(d)) == 3);

% Une cle absente leve, sauf si l'on donne un repli.
leve = false;
try
    d("z");
catch
    leve = true;
end
assert(leve);
assert(lookup(d, "z", 'FallbackValue', -1) == -1);

% Les cles numeriques marchent aussi. La premiere insertion fixe les
% types : « new entries must be convertible to the configured types », et
% ce qui ne se convertit pas est refuse.
n = dictionary([1 2], [10 20]);
assert(n(2) == 20);
assert(isKey(n, 1));
m = dictionary("a", 1);
m(3) = 5;
assert(isequal(keys(m), ["a"; "3"]) && m("3") == 5);
m("b") = "7";
assert(m("b") == 7 && isa(m("b"), 'double'));
[typeCle, typeValeur] = types(m);
assert(typeCle == "string" && typeValeur == "double");
refus = {@() insert(m, {1}, 5), 'TypeMismatch'; ...
         @() m("absente"), 'KeyNotFound'; ...
         @() m{"a"}, 'BraceIndexing'; ...
         @() dictionary("a", [1 2]), 'SizeMismatch'; ...
         @() dictionary("a", table(1)), 'UnsupportedType'; ...
         @() keys(dictionary), 'UnconfiguredDictionary'};
for k = 1:size(refus, 1)
    recu = '';
    try
        refus{k, 1}();
    catch err
        recu = err.identifier;
    end
    assert(strcmp(recu, ['MATLAB:dictionary:' refus{k, 2}]), '%s : %s', refus{k, 2}, recu);
end

% Un dictionnaire vide n'est pas encore configure.
vide = dictionary();
assert(numEntries(vide) == 0);
assert(~isConfigured(vide));
vide("x") = 1;
assert(isConfigured(vide) && numEntries(vide) == 1);

% Les valeurs peuvent etre de n'importe quel type.
% Des tailles diverses se rangent dans des cellules : « d(cle) » rend la
% cellule, « d{cle} » ce qu'elle porte.
melange = dictionary(["t", "v"], {'texte', [1 2 3]});
assert(isequal(melange("t"), {'texte'}) && strcmp(melange{"t"}, 'texte'));
assert(isequal(melange{"v"}, [1 2 3]) && melange{"v"}(2) == 2);
melange{"n"} = 4;
assert(melange{"n"} == 4 && numEntries(melange) == 3);

% T(lignes, :) = [] et T(:, variables) = [] suppriment, comme les pages
% « Add and Delete Table Rows » et « ... Table Variables » ; de meme les
% elements des tableaux de dates, de durees et de categories.
aCouper = table([1; 2; 3], ["a"; "b"; "c"], {1; 2; 3}, 'VariableNames', {'x', 'y', 'z'}, ...
                'RowNames', {'u', 'v', 'w'});
aCouper([1 3], :) = [];
assert(isequal(aCouper.x, 2) && isequal(aCouper.Properties.RowNames, {'v'}));
aCouper(:, "y") = [];
assert(isequal(aCouper.Properties.VariableNames, {'x', 'z'}));
aCouper = table([1; 2; 3]);
aCouper(aCouper.Var1 > 1, :) = [];
assert(height(aCouper) == 1);
refus = '';
try
    aCouper(1, 1) = [];
catch err
    refus = err.identifier;
end
assert(strcmp(refus, 'MATLAB:table:InvalidEmptyAssignment'));
refus = '';
try
    aCouper(10, :) = [];
catch err
    refus = err.message;
end
assert(~isempty(refus) && height(aCouper) == 1);
aCouper = timetable(datetime(2020, 1, (1:3)'), [1; 2; 3], ["a"; "b"; "c"]);
aCouper(2, :) = [];
aCouper(:, 'Var2') = [];
assert(isequal(aCouper.Var1, [1; 3]) && isequal(day(aCouper.Time), [1; 3]) && width(aCouper) == 1);
% Une partie designee puis un champ : seule la partie change, et [] n'y
% supprime rien.
aCouper = timetable(datetime(2020, 1, (1:3)'), [1; 2; 3], 'VariableUnits', {'m'});
aCouper.y = [4; 5; 6];
aCouper(1, :) = [];
assert(isequal(aCouper.y, [5; 6]));
refus = {@() subsasgn(aCouper, substruct('()', {2, ':'}, '.', 'Var1'), []), ...
         @() subsasgn(aCouper, substruct('()', {2}), []), ...
         @() subsasgn(table([1; 2]), substruct('()', {2, ':'}, '.', 'Var1'), [])};
for kRefus = 1:numel(refus)
    message = '';
    try
        refus{kRefus}();
    catch err
        message = err.message;
    end
    assert(~isempty(message), sprintf('refus %d', kRefus));
end
aCouper = table([1; 2; 3], ["a"; "b"; "c"]);
aCouper(2, :).Var1 = 7;
aCouper{3, 1}(1) = 8;
assert(isequal(aCouper.Var1, [1; 7; 8]) && isequal(aCouper.Var2, ["a"; "b"; "c"]));
aCouper = datetime(2020, 1, 1:3); aCouper(2) = [];
assert(isequal(day(aCouper), [1 3]));
aCouper = hours(1:3); aCouper(1) = [];
assert(isequal(hours(aCouper), [2 3]));
aCouper = categorical({'a', 'b'; 'c', 'd'}); aCouper(1, :) = [];
assert(isequal(cellstr(aCouper), {'c', 'd'}));

% Un tableau de cles rend un tableau de valeurs de ses dimensions ;
% « d(cle) = [] » retire l'entree.
roues = dictionary(["Unicycle" "Bicycle" "Tricycle"], [1 2 3]);
assert(isequal(roues(["Tricycle"; "Unicycle"]), [3; 1]));
assert(isequal(isKey(roues, ["Bicycle" "x"; "y" "Unicycle"]), [true false; false true]));
roues(["Truck" "Motorcycle"]) = [4 2];
roues("Truck") = [];
assert(isequal(keys(roues), ["Unicycle"; "Bicycle"; "Tricycle"; "Motorcycle"]));
assert(isequal(values(roues, 'cell'), {1; 2; 3; 2}));
assert(isequal(insert(roues, ["Bicycle" "Car"], [9 4], 'Overwrite', false).values, [1; 2; 3; 2; 4]));
assert(isequal(lookup(roues, ["Bicycle" "Bus"], 'FallbackValue', 0), [2 0]));
assert(strcmp(evalc('disp(dictionary(["Uni" "Tri"], [1 3]))'), sprintf([ ...
    '  dictionary (string ⟼ double) with 2 entries:\n\n' ...
    '    "Uni" ⟼ 1\n    "Tri" ⟼ 3\n'])));
assert(strcmp(strtrim(evalc('disp(dictionary)')), 'dictionary with unset key and value types.'));
[sansCle, sansValeur] = types(dictionary);
assert(ismissing(sansCle) && ismissing(sansValeur));

% entries : une table, une structure par entree, ou une cellule.
e = entries(roues);
assert(istable(e) && isequal(e.Key, keys(roues)) && isequal(e.Value, values(roues)));
e = entries(roues, "struct");
assert(isequal(size(e), [4 1]) && e(2).Key == "Bicycle" && e(2).Value == 2);
e = entries(roues, "cell");
assert(isequal(size(e), [4 2]) && isequal(e{3, 2}, 3));

% configureDictionary fixe les types avant toute entree.
types_ = configureDictionary("string", "single");
assert(isConfigured(types_) && numEntries(types_) == 0 && isa(values(types_), 'single'));
types_("a") = pi;
assert(isa(types_("a"), 'single'));
assert(strcmp(jsonencode(roues), '{"Unicycle":1,"Bicycle":2,"Tricycle":3,"Motorcycle":2}'));
assert(strcmp(jsonencode(melange), '{"t":"texte","v":[1,2,3],"n":4}'));
assert(strcmp(jsonencode(dictionary), '{}'));
% Un objet « handle » y reste lui-meme.
b1 = BasculeEssai(); b2 = BasculeEssai();
d = dictionary("un", b1);
d("deux") = b2;
o = d("un"); o.Libre = 5;
assert(b1.Libre == 5 && isvalid(o) && b2.Libre == 0);
c = values(d, 'cell'); c{2}.Libre = 6;
assert(b2.Libre == 6 && numel(values(d)) == 2);
e = entries(d, 'struct'); e(1).Value.Libre = 7;
assert(b1.Libre == 7);
o = lookup(d, "trois", 'FallbackValue', b2); o.Libre = 8;
assert(b2.Libre == 8);
[~, type] = types(d);
assert(type == "BasculeEssai" && contains(evalc('disp(d)'), 'BasculeEssai'));
d("un") = [];
assert(numEntries(d) == 1);
% h(1) d'un seul objet est cet objet.
o = b1(1); o.Libre = 9;
assert(b1.Libre == 9 && isvalid(b1(1)) && isequal(isvalid([b1 b2]), [true true]));

%% -------------------------------------------------------- INNER2OUTER
% Echanger les deux niveaux d'une table de tables ne deplace aucune
% donnee : seule la facon de la nommer change. Applique deux fois, on
% retrouve la table de depart — c'est ce qui definit l'operation.
un = table([1; 2], [3; 4], 'VariableNames', {'a', 'b'});
deux = table([5; 6], [7; 8], 'VariableNames', {'a', 'b'});
imbriquee = table(un, deux, 'VariableNames', {'un', 'deux'});
echangee = inner2outer(imbriquee);
assert(isequal(echangee.Properties.VariableNames, {'a', 'b'}));
assert(isequal(echangee.a.Properties.VariableNames, {'un', 'deux'}));
assert(isequal(echangee.a.un, imbriquee.un.a));
assert(isequal(echangee.a.deux, imbriquee.deux.a));
assert(isequal(echangee.b.un, imbriquee.un.b));
retour = inner2outer(echangee);
assert(isequal(retour.Properties.VariableNames, imbriquee.Properties.VariableNames));
assert(isequal(retour.un.a, imbriquee.un.a));
assert(isequal(retour.deux.b, imbriquee.deux.b));

% Une variable interieure absente d'une des tables ne figure que la ou
% elle existe : il n'y a rien d'autre a y mettre.
trois = table([9; 10], 'VariableNames', {'a'});
bancale = inner2outer(table(un, trois, 'VariableNames', {'un', 'trois'}));
assert(isequal(bancale.Properties.VariableNames, {'a', 'b'}));
assert(isequal(bancale.a.Properties.VariableNames, {'un', 'trois'}));
assert(isequal(bancale.b.Properties.VariableNames, {'un'}));

% Une table dont les variables ne sont pas des tables est refusee.
refuseSimple = false;
try
    inner2outer(table([1; 2]));
catch err
    refuseSimple = strcmp(err.identifier, 'MATLAB:inner2outer:NestedTablesRequired');
end
assert(refuseSimple);
refusePasTable = false;
try
    inner2outer([1 2 3]);
catch err
    refusePasTable = strcmp(err.identifier, 'MATLAB:inner2outer:InvalidInput');
end
assert(refusePasTable);

% === unique et fieldnames d'une table =====================================
% L'exemple de la page « unique » : les lignes distinctes, sans les noms.
A = table([38;43;38;40;38], [71;69;64;67;64], [176;163;131;185;131], ...
          'VariableNames', {'Age', 'Height', 'Weight'}, ...
          'RowNames', {'Fred';'Betty';'Bob';'George';'Jane'});
[C, ia, ic] = unique(A);
assert(isequal(C.Properties.RowNames(:)', {'Bob', 'Fred', 'George', 'Betty'}));
assert(isequal(ia, [3; 1; 4; 2]) && isequal(ic, [2; 4; 1; 3; 1]));
assert(isequal(table2array(C(ic, :)), table2array(A)));
[~, ia] = unique(A, 'last');
assert(isequal(ia, [5; 1; 4; 2]));
[~, ia, ic] = unique(A, 'stable');
assert(isequal(ia, (1:4)') && isequal(ic, [1; 2; 3; 4; 3]));
assert(isequal(fieldnames(A), {'Age'; 'Height'; 'Weight'; 'Properties'; 'Row'; 'Variables'}));
% du texte, une variable à deux colonnes, des NaN distincts ou non
T = table({'b'; 'a'; 'b'; 'a'}, [1 2; 3 4; 1 2; 3 5], [NaN; 1; NaN; 1]);
[~, ia] = unique(T);
assert(isequal(ia, [2; 4; 1; 3]));
[~, ia, ic] = unique(T, 'TreatMissingAsDistinct', false);
assert(isequal(ia, [2; 4; 1]) && isequal(ic, [3; 1; 3; 2]));
% une timetable : l'instant range les lignes, et les distingue
tt = timetable(datetime(2024, 1, [2; 1; 2; 1; 3]), [1; 5; 1; 6; 1]);
[u, ia, ic] = unique(tt);
assert(istimetable(u) && isequal(ia, [2; 4; 1; 5]) && isequal(ic, [3; 1; 3; 2; 4]));
assertError(@() unique(A, 'legacy'), 'MATLAB:UNIQUE:UnknownInput');
% des entiers de 64 bits qui ne diffèrent qu'au dernier chiffre, une chaîne
% manquante et une vide, des variables à plusieurs colonnes
grand = intmax('int64');
[u, ia] = unique(table([grand; grand - 1; grand]));
assert(isequal(u.Var1, [grand - 1; grand]) && isequal(ia, [2; 1]));
assert(height(unique(table([""; string(missing); ""]))) == 2);
jours = reshape(datetime(2024, 1, [1 1 1 2 3 2]), 3, 2);
durees = seconds([1 2; 1 3; 1 2]);
genres = categorical({'a' 'b'; 'a' 'b'; 'a' 'b'});
for v = {jours, durees, genres, ["x" "y"; "x" "z"; "x" "y"], table([1; 2; 1], [4; 4; 4])}
    [~, ia, ic] = unique(table([7; 7; 7], v{1}));
    if isequal(v{1}, genres), attendus = {1, [1; 1; 1]}; else, attendus = {[1; 2], [1; 2; 1]}; end
    assert(isequal({ia, ic}, attendus), class(v{1}));
end
% sans table : la dernière occurrence
[~, ia, ic] = unique([3 1 3 2], 'last');
assert(isequal(ia, [2; 4; 3]) && isequal(ic, [3; 1; 3; 2]));
[~, ia] = unique([1 2; 3 4; 1 2], 'rows', 'last');
assert(isequal(ia, [3; 2]));
[c, ia] = unique({'x', 'y', 'x'}, 'stable', 'last');
assert(isequal(c, {'x', 'y'}) && isequal(ia, [3; 2]));
assertError(@() unique(1:3, 'legacy'), 'MATLAB:UNIQUE:UnknownInput');
disp('unique d''une table : ok');

disp('types : toutes les verifications passent');
