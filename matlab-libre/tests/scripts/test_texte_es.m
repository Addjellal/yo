% test_texte_es.m — chaînes, formatage et fichiers.
% « (?i) » et « (?-i) » en tete l'emportent sur la fonction (page
% « Regular Expressions », Search Flags).
assert(regexp('xabC', '(?i)abc', 'once') == 2);
assert(isempty(regexpi('abC', '(?-i)abc')));
assert(strcmp(regexprep('AbA', '(?i)a', 'x'), 'xbx'));

disp('--- texte et entrees-sorties ---');

assert(strcmp(upper('abc'), 'ABC'));
assert(strcmp(lower('ABC'), 'abc'));
assert(strcmp(strtrim('  x  '), 'x'));
assert(strcmp(strcat('a', 'b', 'c'), 'abc'));
assert(strcmp(strrep('abcabc', 'b', 'X'), 'aXcaXc'));
assert(isequal(strfind('abcabc', 'bc'), [2 5]));
assert(strcmp(strjoin({'a', 'b', 'c'}, '-'), 'a-b-c'));
morceaux = strsplit('a,b,c', ',');
assert(numel(morceaux) == 3 && strcmp(morceaux{2}, 'b'));
[jeton, reste] = strtok('un deux trois');
assert(strcmp(jeton, 'un'));
assert(strcmp(strtrim(reste), 'deux trois'));
assert(contains('bonjour', 'jour'));
assert(startsWith('bonjour', 'bon'));
assert(endsWith('bonjour', 'jour'));
assert(strlength('abcd') == 4);
assert(strcmp(blanks(3), '   '));
assert(strcmp(fliplr('abc'), 'cba'));

% Comparaisons vectorisées.
r = strcmp({'a', 'b'}, 'a');
assert(r(1) && ~r(2));
assert(strcmpi('ABC', 'abc'));
assert(strncmp('abcdef', 'abcxxx', 3));

% Expressions régulières.
assert(isequal(regexp('a1b22c', '\d+'), [2 4]));
correspondances = regexp('a1b22c', '\d+', 'match');
assert(numel(correspondances) == 2 && strcmp(correspondances{2}, '22'));
assert(strcmp(regexprep('abc', 'b', 'X'), 'aXc'));
assert(strcmp(regexprep('2024-01-02', '(\d+)-(\d+)-(\d+)', '$3/$2/$1'), '02/01/2024'));
% E70, page regexp, table « Anchors » : « \<expr » debut de mot, « expr\> »
% fin de mot, avec les exemples de la page ('\<n\w*', '\w*e\>') ; « \< »
% etait lu comme un « < » litteral. Dans une classe, rien ne change.
assert(isequal(regexp('the nice note', '\<n\w*', 'match'), {'nice', 'note'}));
assert(isequal(regexp('the nice note', '\w*e\>', 'match'), {'the', 'nice', 'note'}));
assert(isequal(regexp('one tone none', '\<one\>'), 1));
assert(isequal(regexp('a_b1 x', '\<\w'), [1 6]), 'le souligne et le chiffre sont du mot');
assert(isequal(regexpi('Nice NOTE', '\<n\w*', 'match'), {'Nice', 'NOTE'}));
assert(isequal(regexp('a<b>', '[\<\>]', 'match'), {'<', '>'}), 'dans une classe, < et >');
assert(strcmp(regexprep('the cat', '\<(\w)', '$1$1'), 'tthe ccat'));
% E70, page regexprep : une cellule de motifs s'applique motif par motif,
% chacun au resultat du precedent (« applies each subsequent expression to
% the preceding result ») ; un seul remplacement sert a tous ; deux
% cellules vont par paires ; un texte de cellules garde sa forme.
assert(strcmp(regexprep('abc', {'a', 'b'}, {'b', 'c'}), 'ccc'), 'motifs en sequence');
assert(strcmp(regexprep('abc', {'a', 'c'}, '-'), '-b-'), 'un remplacement pour tous');
assert(isequal(regexprep({'abc'; 'bab'}, {'a', 'b'}, {'1', '2'}), {'12c'; '212'}));
assert(strcmp(regexprep("abc", ["a" "b"], ["x" "y"]), "xyc"), 'tableaux de chaines');
assert(strcmp(regexprep('aXbX', 'X', {'1', '2'}, 'once'), 'a1b2'), 'N remplacements');
assert(strcmp(regexprep('abc', {}, 'x'), 'abc'), 'aucun motif');
leve = false;
try
    regexprep('abc', {'a', 'b'}, {'1'});
catch err
    leve = strcmp(err.identifier, 'MatLibre:regexprep:nombreRemplacements');
end
assert(leve, 'deux cellules de tailles differentes');
% Pages regexp et regexprep, options : « 'noemptymatch' | 'emptymatch' |
% Ignore zero length matches (default), or include them ». Une
% correspondance vide comptait : regexp('abc', 'x*', 'match') rendait
% quatre textes vides, regexprep('abc', '^', '__') rendait '__abc'.
assert(isempty(regexp('abc', 'x*')) && isempty(regexp('abc', 'x*', 'match')));
assert(isequal(regexp('abc', 'x*', 'emptymatch'), 1:4));
assert(isequal(regexpi('ABC', 'x*', 'emptymatch'), 1:4));
assert(isempty(regexp('ab', 'x*', 'emptymatch', 'noemptymatch')), 'la derniere option dit vrai');
assert(isequal(regexp('baab', 'a*', 'match'), {'aa'}));
assert(isequal(regexp('baab', 'a*', 'start'), 2));
assert(isempty(regexp('abc', 'x*', 'once')));
assert(isequal(regexp('abc', 'x*', 'split'), {'abc'}));
assert(strcmp(regexprep('abc', '^', '__'), 'abc'), 'sans emptymatch, ^ ne remplace rien');
assert(strcmp(regexprep('abc', '^', '__', 'emptymatch'), '__abc'), 'exemple de la page');
assert(strcmp(regexprep('abc', 'x*', '-', 'emptymatch'), '-a-b-c-'));
assert(strcmp(regexprep('a b', '\<', '*'), 'a b'));
assert(strcmp(regexprep('a b', '\<', '*', 'emptymatch'), '*a *b'));
assert(strcmp(regexprep('aXbX', 'X*', '-'), 'a-b-'));
assert(strcmp(regexprep('xxa', 'x*', '-', 'emptymatch', 'once'), '-a'));
% Quantificateurs paresseux et alternatives. Ce qui ne depend pas de la
% lecture : une correspondance non vide se trouve, une branche vide
% essayee en second ne gene pas.
assert(isequal(regexp('aaa', 'a+?', 'match'), {'a', 'a', 'a'}));
assert(isequal(regexp('<a><b>', '<.*?>', 'match'), {'<a>', '<b>'}));
assert(isequal(regexp('abc', 'b|x*', 'match'), {'b'}));
assert(strcmp(regexprep('abc', 'b|x*', '-'), 'a-c'));
% Notre lecture de « Ignore zero length matches », qu'aucune page ne
% tranche : la correspondance vide trouvee la premiere est ecartee et la
% recherche avance d'un caractere, sans chercher au meme endroit une
% correspondance non vide (Perl rendrait trois 'a', et 'a-c').
assert(isempty(regexp('aaa', 'a*?', 'match')));
assert(isequal(regexp('aaa', 'a*?', 'emptymatch'), 1:4));
assert(isempty(regexp('abc', 'x*|b', 'match')));
assert(strcmp(regexprep('abc', 'x*|b', '-'), 'abc'));
% « ^ » ne prend qu'au debut du texte, meme quand la recherche reprend
% plus loin : la libc++ de macOS le laissait prendre au debut de chaque
% recherche (trois 'a', '__a__b__c__'). « \^ » et « [^...] » restent.
assert(isequal(regexp('aaa', '^a', 'match'), {'a'}));
assert(strcmp(regexprep('aaa', '^a', 'b'), 'baa'));
assert(strcmp(regexprep('abc', '^|c', '_', 'emptymatch'), '_ab_'));
assert(isequal(regexp('a^b^', '\^'), [2 4]));
assert(isequal(regexp('aba', '[^a]', 'match'), {'b'}));
assert(isequal(regexp('ab ab', '(^|\s)ab', 'start'), [1 3]));
% Une classe « [...] » se passe d'un bloc, « [:alpha:] » compris : ni son
% « ^ », ni ses « \< », ni ses parentheses ne sont des ancres ou des
% groupes. Le « ^ » de « [[:alpha:]^] » se perdait apres la premiere
% recherche, et « [(] » decalait les groupes nommes.
assert(isequal(regexp('a^b', '[[:alpha:]^]', 'match'), {'a', '^', 'b'}));
assert(strcmp(regexprep('x1^2', '[[:digit:]^]', '#'), 'x###'));
assert(isequal(regexp('1<b', '[[:digit:]\<]', 'match'), {'1', '<'}));
assert(isequal(regexp('a^a', '[\]^]', 'match'), {'^'}));
jetonNomme = regexp('f(x)', '[(](?<nom>\w)[)]', 'names');
assert(strcmp(jetonNomme.nom, 'x'), 'une parenthese dans une classe n''est pas un groupe');
clear jetonNomme
% Une recherche demandee par l'utilisateur garde une correspondance vide :
% « Objects with property values satisfying the regular expression are
% returned » (page findobj), et un texte vide satisfait '^$'.
figureVide = figure('Visible', 'off');
assert(isequal(findobj(figureVide, 'flat', '-regexp', 'Tag', '^$'), figureVide));
assert(isempty(findobj(figureVide, 'flat', '-regexp', 'Tag', '[^'']')), 'exemple de la page');
close(figureVide);
clear figureVide

% Formatage.
assert(strcmp(sprintf('%d', 42), '42'));
assert(strcmp(sprintf('%5.2f', pi), ' 3.14'));
assert(strcmp(sprintf('%s=%d', 'x', 3), 'x=3'));
assert(strcmp(sprintf('%e', 1000), '1.000000e+03'));
assert(strcmp(sprintf('%-5d|', 1), '1    |'));
assert(strcmp(sprintf('%03d', 7), '007'));
assert(strcmp(sprintf('%x', 255), 'ff'));
assert(strcmp(sprintf('%%'), '%'));
assert(strcmp(sprintf('%d,', [1 2 3]), '1,2,3,'));
assert(strcmp(num2str(42), '42'));
assert(strcmp(mat2str([1 2; 3 4]), '[1 2;3 4]'));
assert(str2double('2.5') == 2.5);
assert(isnan(str2double('abc')));
assert(isequal(str2num('[1 2 3]'), [1 2 3]));

% Conversions de type.
assert(double('A') == 65);
assert(strcmp(char(65), 'A'));
assert(isstring(string('x')));
assert(iscellstr({'a', 'b'}));

% Fichiers.
nom = [tempname() '.txt'];
fid = fopen(nom, 'w');
fprintf(fid, 'ligne un\nligne deux\n');
fclose(fid);
contenu = fileread(nom);
assert(~isempty(strfind(contenu, 'ligne deux')));
fid = fopen(nom, 'r');
premiere = fgetl(fid);
fclose(fid);
assert(strcmp(premiere, 'ligne un'));
delete(nom);

% Fichier délimité.
nomCsv = [tempname() '.csv'];
dlmwrite(nomCsv, [1 2; 3 4], ',');
relu = dlmread(nomCsv, ',');
assert(isequal(relu, [1 2; 3 4]));
delete(nomCsv);

%% ------------------------------------------------------------- sscanf
% Conversions, littéraux, largeurs de champ, suppression et taille imposée.
assert(isequal(sscanf('1 2 3', '%f'), [1;2;3]));
assert(sscanf('12', '%d') == 12);
assert(abs(sscanf('1.5e3', '%f') - 1500) < 1e-12);
assert(isequal(sscanf('[1 2 3]', '[%f %f %f]'), [1;2;3]));
assert(sscanf('a=5', 'a=%d') == 5);
assert(isequal(sscanf('1,2,3', '%f,'), [1;2;3]));
assert(strcmp(sscanf('abc', '%s'), 'abc'));
assert(strcmp(sscanf('ab', '%c'), 'ab'));
assert(sscanf('ff', '%x') == 255);
assert(sscanf('17', '%o') == 15);
% Le troisième argument limite la lecture, ou range en matrice, colonne
% par colonne comme partout dans MATLAB.
assert(isequal(sscanf('1 2 3 4', '%f', 2), [1;2]));
assert(isequal(sscanf('1 2 3 4', '%f', [2 2]), [1 3; 2 4]));
assert(isequal(sscanf('1234', '%2d'), [12;34]));
assert(isequal(sscanf('1 2 3 4', '%*f %f'), [2;4]));
assert(isempty(sscanf('', '%f')));
% La lecture s'arrête au premier champ qui ne correspond pas, et rend la
% position atteinte.
[valeursLues, compteLu, ~, positionLue] = sscanf('1 2 x', '%f');
assert(isequal(valeursLues, [1;2]) && compteLu == 2 && positionLue == 5);

%% ------------------------------------- char empile, comme sous MATLAB
% « char(S1,S2,...) » et « char(C) » empilent une ligne par texte,
% completee d'espaces jusqu'a la plus longue.
empile = char('un', 'deux');
assert(isequal(size(empile), [2 4]));
assert(strcmp(empile(1,:), 'un  '));
assert(strcmp(strtrim(empile(2,:)), 'deux'));
listeEmpile = cellstr(empile);
assert(numel(listeEmpile) == 2);
assert(strcmp(listeEmpile{2}, 'deux'));
% Un seul argument : la conversion ordinaire, inchangee.
assert(strcmp(char(72), 'H'));
assert(strcmp(char([72 105]), 'Hi'));
assert(isequal(size(char('abc')), [1 3]));
% Une cellule s'empile aussi.
assert(isequal(size(char({'a', 'bbb'})), [2 3]));

% newline vaut char(10).
assert(double(newline) == 10);
assert(numel(strsplit(['a' newline 'b'], newline)) == 2);

%% ------------------------------------------------------- affichage
% MatLibre demarre en « format short », comme MATLAB : pi s'ecrit 3.1416.
assert(strcmp(strtrim(evalc('disp(pi)')), '3.1416'));
assert(strcmp(strtrim(evalc('disp(single(pi))')), '3.1416'));
assert(strcmp(class(float(pi)), 'single'));
assert(float(pi) == single(pi));
% « format long » ecrit en entier, et non arrondi a quatre decimales.
format long
assert(strcmp(strtrim(evalc('disp(pi)')), '3.141592653589793'));
% Un single n'en porte que sept : au-dela on ecrirait le bruit de sa
% conversion, pas la valeur. MATLAB s'arrete a sept lui aussi.
assert(strcmp(strtrim(evalc('disp(single(pi))')), '3.1415927'));
assert(strcmp(strtrim(evalc('disp(single(1/3))')), '0.3333333'));
% Un tableau de singles n'aligne pas plus de chiffres qu'il n'en porte.
ligneSingle = strtrim(evalc('disp(single([pi 1/3]))'));
assert(~isempty(strfind(ligneSingle, '3.1415927')));
assert(isempty(strfind(ligneSingle, '3.14159274')));
% « format » seul revient au reglage de depart ; la casse et les blancs
% de l'option ne comptent pas.
format
assert(strcmp(strtrim(evalc('disp(pi)')), '3.1416'));
format LONG
assert(strcmp(strtrim(evalc('disp(pi)')), '3.141592653589793'));
format('short')
assert(strcmp(strtrim(evalc('disp(pi)')), '3.1416'));
% Les formes exponentielles suivent la meme regle de chiffres.
format longE
assert(strcmp(strtrim(evalc('disp(single(pi))')), '3.1415927e+00'));
assert(strcmp(strtrim(evalc('disp(pi)')), '3.141592653589793e+00'));
format long e
assert(strcmp(strtrim(evalc('disp(pi)')), '3.141592653589793e+00'));
format

%% ------------------------------------------- readmatrix et writematrix
% Ce qu'on ecrit, on doit le relire a l'identique — c'est le seul controle
% qui vaille pour un format de fichier.
fichierCsv = [tempname() '.csv'];
writematrix(magic(4), fichierCsv);
assert(isequal(readmatrix(fichierCsv), magic(4)));
% Les nombres a virgule survivent aussi, et NaN et Inf gardent leur nom.
donnees = [1.5 -2.25; NaN Inf];
writematrix(donnees, fichierCsv);
relu = readmatrix(fichierCsv);
assert(isnan(relu(2, 1)) && isinf(relu(2, 2)));
assert(abs(relu(1, 1) - 1.5) < 1e-15 && abs(relu(1, 2) + 2.25) < 1e-15);
% Un separateur impose.
writematrix([1 2; 3 4], fichierCsv, 'Delimiter', 'semi');
texteBrut = fileread(fichierCsv);
assert(~isempty(strfind(texteBrut, '1;2')));
assert(isequal(readmatrix(fichierCsv), [1 2; 3 4]));
% Une ligne d'en-tete est reconnue toute seule ; « Range » commence ou
% l'on veut.
fid = fopen(fichierCsv, 'w');
fprintf(fid, 'temps;mesure\n0;1.5\n1;2.5\n2;3.5\n');
fclose(fid);
assert(isequal(readmatrix(fichierCsv), [0 1.5; 1 2.5; 2 3.5]));
assert(isequal(readmatrix(fichierCsv, 'Range', 'B2'), [2.5; 3.5]));
avecEnTete = readmatrix(fichierCsv, 'NumHeaderLines', 0, 'Delimiter', ';');
assert(isequal(size(avecEnTete), [4 2]));
assert(all(isnan(avecEnTete(1, :))));      % la ligne de titres n'a pas de nombre
assert(isequal(avecEnTete(2:end, :), [0 1.5; 1 2.5; 2 3.5]));
% Une tabulation, devinee elle aussi.
fid = fopen(fichierCsv, 'w');
fprintf(fid, '1\t2\t3\n4\t5\t6\n');
fclose(fid);
assert(isequal(readmatrix(fichierCsv), [1 2 3; 4 5 6]));
delete(fichierCsv);

%% -------------------------------------------------- display et inputname
% « display(x) » ecrit « x = ... » quand on lui passe une variable, et le
% texte seul quand on lui passe une expression. C'est « inputname » qui
% fait la difference.
maVariable = 3;
sortie = evalc('display(maVariable)');
assert(~isempty(strfind(sortie, 'maVariable =')));
sortie = evalc('display(''un message'')');
assert(~isempty(strfind(sortie, 'un message')));
assert(isempty(strfind(sortie, 'ans =')));
assert(isempty(strfind(sortie, '''')));

%% ----------------------------------------------------------------- split
% split rend du texte de la meme espece que celui qu'on lui donne : des
% cellules pour un caractere, des chaines pour une chaine.
morceaux = split('a,b,c', ',');
assert(iscell(morceaux) && numel(morceaux) == 3 && strcmp(morceaux{2}, 'b'));
assert(isstring(split(string('a,b'), ',')));
grille = split(string({'a-b'; 'c-d'}), '-');
assert(isequal(size(grille), [2 2]));
assert(strcmp(char(grille(2, 1)), 'c'));
[bouts, seps] = split('a1b2c', {'1', '2'});
assert(numel(bouts) == 3 && strcmp(bouts{3}, 'c'));
assert(numel(seps) == 2 && strcmp(seps{1}, '1'));
% Sans separateur, ce sont les espaces qui coupent.
assert(numel(split('a b c')) == 3);
assert(numel(splitlines(sprintf('un\ndeux\ntrois'))) == 3);
% Les trois fins de ligne se valent.
assert(numel(splitlines(sprintf('un\r\ndeux'))) == 2);

%% ------------------------------------------------------------------ JSON
donnees = jsondecode('{"nom":"a","valeurs":[1,2,3]}');
assert(strcmp(donnees.nom, 'a'));
assert(isequal(donnees.valeurs(:)', [1 2 3]));
assert(isequal(jsondecode('[[1,2],[3,4]]'), [1 2; 3 4]));
assert(iscell(jsondecode('[1,"a"]')));
assert(jsondecode('true'));
assert(isempty(jsondecode('null')));
assert(strcmp(jsonencode(struct('a', 1, 'b', 'deux')), '{"a":1,"b":"deux"}'));
assert(strcmp(jsonencode([1 2; 3 4]), '[[1,2],[3,4]]'));
assert(strcmp(jsonencode({1, 'a', true}), '[1,"a",true]'));
% Le tour complet ne perd rien.
tourJson = jsondecode(jsonencode(struct('x', [1 2 3], 't', 'oui')));
assert(isequal(tourJson.x(:)', [1 2 3]) && strcmp(tourJson.t, 'oui'));
% Un texte qui n'est pas du JSON est refuse, en le disant.
jsonRefuse = false;
try
    jsondecode('{"a":}');
catch
    jsonRefuse = true;
end
assert(jsonRefuse);

% La table de la page jsondecode, ligne par ligne.
valeurJson = jsondecode('[1,null,3]');
assert(isequaln(valeurJson, [1; NaN; 3]), 'null parmi des nombres : NaN');
assert(isa(jsondecode('null'), 'double') && isequal(size(jsondecode('null')), [0 0]));
valeurJson = jsondecode('[true,false]');
assert(islogical(valeurJson) && isequal(valeurJson, [true; false]), 'des booleens : logical');
assert(islogical(jsondecode('true')) && isscalar(jsondecode('true')));
assert(isequal(jsondecode('["one","two","three"]'), {'one'; 'two'; 'three'}));
valeurJson = jsondecode('[{"n":1,"t":"a"},{"t":"b","n":2}]');
assert(isstruct(valeurJson) && isequal(size(valeurJson), [2 1]), 'memes champs : un tableau');
assert(isequal([valeurJson.n], [1 2]) && strcmp(valeurJson(2).t, 'b'));
assert(iscell(jsondecode('[{"a":1},{"b":2}]')), 'des champs differents : une cellule');
assert(isequal(jsondecode('[1,"a",null,true]'), {1; 'a'; []; true}));
assert(iscell(jsondecode('[true,null]')), 'null ne devient NaN que parmi des nombres');
% Des tableaux de tableaux : la dimension exterieure la premiere.
valeurJson = jsondecode('[[[1,2],[3,4]],[[5,6],[7,8]],[[9,10],[11,12]]]');
assert(isequal(size(valeurJson), [3 2 2]) && valeurJson(3, 1, 2) == 10 && ...
       valeurJson(2, 2, 1) == 7);
assert(isequaln(jsondecode('[[1,2],[null,null],[3,null]]'), [1 2; NaN NaN; 3 NaN]));
assert(isequal(jsondecode('[[1,2],[3]]'), {[1; 2]; 3}), 'des tailles differentes : une cellule');
assert(isequal(jsondecode('[]'), []) && isequal(jsondecode('[[],[]]'), {[]; []}));
assert(isempty(fieldnames(jsondecode('{}'))) && isscalar(jsondecode('{}')));
% Les noms, rendus valides par makeValidName ; deux qui se confondent
% gardent chacun leur valeur, le meme nom deux fois la derniere.
valeurJson = jsondecode('{"a b":1,"aB":2,"_id":3,"end":4,"v":5,"v":6}');
assert(isequal(valeurJson, struct('aB', 1, 'aB_1', 2, 'x_id', 3, 'xEnd', 4, 'v', 6)));
% Les nombres se lisent au plus pres, quel que soit le nombre de chiffres.
valeurJson = jsondecode(['[0.1,-2.5e-3,1E5,1.7976931348623157e308,5e-324,' ...
                         '123456789012345678901234567890,9007199254740993,-0]']);
assert(isequal(valeurJson, [0.1; -0.0025; 100000; realmax; 5e-324; ...
                            123456789012345678901234567890; 9007199254740992; 0]));
assert(1 / valeurJson(end) == -Inf, 'le zero garde son signe');
% Les echappements ; une paire de substitution garde ses deux unites.
assert(strcmp(jsondecode('"a\"\\\/\b\f\n\r\t\u0041"'), ...
              ['a"\/' char([8 12 10 13 9]) 'A']));
assert(isequal(double(jsondecode('"\u00e9\ud83d\ude00"')), [233 55357 56832]));
assert(isequal(jsondecode(sprintf(' \t\r\n[ 1 ,\n2 ] ')), [1; 2]));
assert(isequal(jsondecode("[1,2]"), [1; 2]), 'une chaine vaut un texte');
% Ce qui n'est pas du JSON est refuse, avec la ligne et la colonne.
mauvaisJson = {'', '{"a":}', '[1,2', '{"a" 1}', '01', '"abc', '[1,]', 'tru', '1 2', ...
               '{a:1}', '"\x"', '-', '1.', '[1 2]', '{"a":1,}', '+1', '.5', '"\u12"', 'nullement'};
for iJson = 1:numel(mauvaisJson)
    jsonRefuse = '';
    try
        jsondecode(mauvaisJson{iJson});
    catch errJson
        jsonRefuse = errJson.identifier;
    end
    assert(startsWith(jsonRefuse, 'MATLAB:json:'), ['refuse : ' mauvaisJson{iJson}]);
end
messageJson = '';
try
    jsondecode(sprintf('{"a":1,\n "b":x}'));
catch errJson
    messageJson = errJson.message;
end
assert(contains(messageJson, 'line 2, column 6'), 'le message situe l''erreur');
jsonRefuse = false;
try
    jsondecode(12);
catch
    jsonRefuse = true;
end
assert(jsonRefuse, 'un nombre n''est pas un texte JSON');

% La table de la page jsonencode.
assert(strcmp(jsonencode({1 2; 3 4}), '[1,3,2,4]'), 'une cellule s''aplatit en colonnes');
assert(strcmp(jsonencode({5}), '[5]') && strcmp(jsonencode({}), '[]') && ...
       strcmp(jsonencode([]), '[]') && strcmp(jsonencode(''), '""'));
assert(strcmp(jsonencode(["a" "b"; "c" "d"]), '[["a","b"],["c","d"]]'));
assert(strcmp(jsonencode("a"), '"a"') && strcmp(jsonencode(["a"; "b"]), '["a","b"]'));
assert(strcmp(jsonencode(['abc'; 'def']), '["abc","def"]'));
assert(strcmp(jsonencode([true false; false true]), '[[true,false],[false,true]]'));
assert(strcmp(jsonencode(struct('x', {1 2; 3 4})), '[[{"x":1},{"x":2}],[{"x":3},{"x":4}]]'), ...
       'une matrice de structures donne des tableaux imbriques');
assert(strcmp(jsonencode(struct('a', {})), '[]') && strcmp(jsonencode(struct()), '{}'));
assert(strcmp(jsonencode([1 NaN Inf]), '[1,null,null]') && strcmp(jsonencode(NaN), 'null'));
assert(strcmp(jsonencode([NaN Inf -Inf], 'ConvertInfAndNaN', false), '[NaN,Infinity,-Infinity]'));
assert(isequaln(jsondecode('[NaN,Infinity,-Infinity]'), [NaN; Inf; -Inf]));
% Un nom repete garde son champ, meme numerote apres une collision.
r = jsondecode('{"a b":1,"aB":2,"aB":3}');
assert(isequal(fieldnames(r), {'aB'; 'aB_1'}) && r.aB == 1 && r.aB_1 == 3);
assert(strcmp(jsonencode(containers.Map({'Jan', 'Feb', 'Mar'}, [327 368 197])), ...
              '{"Feb":368,"Jan":327,"Mar":197}'));
assert(strcmp(jsonencode(containers.Map([10 9], {'x', 'y'})), '{"9":"y","10":"x"}'));
assert(strcmp(jsonencode(categorical({'a', 'b'; 'c', 'a'})), '[["a","b"],["c","a"]]'));
assert(strcmp(jsonencode(datetime(2015, 4, 8)), ['"' char(string(datetime(2015, 4, 8))) '"']));
assert(strcmp(jsonencode(table([1; 2], {'x'; 'y'}, 'VariableNames', {'n', 't'})), ...
              '[{"n":1,"t":"x"},{"n":2,"t":"y"}]'));
assert(strcmp(jsonencode(table(1, 'VariableNames', {'n'})), '[{"n":1}]'), ...
       'une table d''une ligne reste un tableau');
% Les objets : leurs proprietes publiques, calculees comprises ; une
% methode jsonencode decide, meme sous une structure ; une enumeration
% s'ecrit par son nom.
assert(strcmp(jsonencode(JsonEssai(4)), '{"a":4,"b":"x","double":8}'));
assert(strcmp(jsonencode([JsonEssai(1) JsonEssai(2)]), ...
              '[{"a":1,"b":"x","double":2},{"a":2,"b":"x","double":4}]'));
assert(strcmp(jsonencode(struct('q', JsonMethodeEssai)), '{"q":{"ici":1}}'));
assert(strcmp(jsonencode(JsonMethodeEssai), '{"ici":1}'));
assert(strcmp(jsonencode(JsonCouleurEssai.Vert), '"Vert"'));
assert(strcmp(jsonencode([JsonCouleurEssai.Vert JsonCouleurEssai.Rouge]), '["Vert","Rouge"]'));
% Les nombres : le plus court texte qui se relit exactement.
assert(strcmp(jsonencode([pi 0.1 100 0.1 + 0.2]), ...
              '[3.141592653589793,0.1,100,0.30000000000000004]'));
assert(strcmp(jsonencode(single(0.1)), '0.1') && strcmp(jsonencode(intmax('int64')), ...
                                                       '9223372036854775807'));
hasardJson = [randn(1, 200) .* 10 .^ randi([-300 300], 1, 200)];
assert(isequal(jsondecode(jsonencode(hasardJson)), hasardJson'), 'l''aller-retour est exact');
assert(strcmp(jsonencode(sprintf('q"\\/\n\t%c', 1)), '"q\"\\/\n\t\u0001"'));
% La mise en forme de la page : deux espaces, un element par ligne.
nlJson = newline;
assert(strcmp(jsonencode(struct('a', [1 2], 'b', JsonMethodeEssai), PrettyPrint=true), ...
              ['{' nlJson '  "a": [' nlJson '    1,' nlJson '    2' nlJson '  ],' nlJson ...
               '  "b": {' nlJson '    "ici": 1' nlJson '  }' nlJson '}']));
refusJson = {1 + 2i, sparse([1 0]), @sin};
for iJson = 1:numel(refusJson)
    jsonRefuse = false;
    try
        jsonencode(refusJson{iJson});
    catch
        jsonRefuse = true;
    end
    assert(jsonRefuse, ['jsonencode refuse un ' class(refusJson{iJson})]);
end
% Un JSON tres profond est refuse ou lu, sans jamais faire tomber le programme.
try
    jsondecode([repmat('[', 1, 200000) repmat(']', 1, 200000)]);
catch errJson
    assert(~isempty(errJson.message));
end

%% ------------------------------------------ lecture et ecriture de cases
bac = tempdir();
fCases = fullfile(bac, 'matlibre_cases.csv');
writecell({'nom', 'valeur'; 'a', 1; 'b', 2.5}, fCases);
cases = readcell(fCases);
assert(isequal(size(cases), [3 2]));
assert(strcmp(cases{2, 1}, 'a') && cases{3, 2} == 2.5);
[colonneA, colonneB] = readvars(fCases);
assert(numel(colonneA) == 2 && colonneB(2) == 2.5);

% importdata reconnait le fichier a son extension et a sa forme.
apportees = importdata(fCases);
assert(isequal(apportees.data, [1; 2.5]));
assert(strcmp(apportees.colheaders{2}, 'valeur'));
fNombres = fullfile(bac, 'matlibre_nombres.csv');
writematrix([1 2; 3 4], fNombres);
assert(isequal(importdata(fNombres), [1 2; 3 4]));
fMat = fullfile(bac, 'matlibre_apport.mat');
valeurRangee = 7;
save(fMat, 'valeurRangee');
assert(importdata(fMat).valeurRangee == 7);
delete(fCases); delete(fNombres); delete(fMat);

%% --------------------------------------------------------------- matfile
fLent = fullfile(bac, 'matlibre_matfile.mat');
if isfile(fLent)
    delete(fLent);
end
depot = matfile(fLent, 'Writable', true);
depot.x = magic(4);
depot.y = 'coucou';
assert(isequal(depot.x, magic(4)));
assert(isequal(depot.x(1, :), [16 2 3 13]));
% Une ecriture partielle ne detruit ni le reste de la matrice ni les
% autres variables du fichier.
depot.x(1, 1) = 99;
assert(depot.x(1, 1) == 99 && depot.x(2, 2) == 11);
assert(strcmp(depot.y, 'coucou'));
assert(numel(who(depot)) == 2);
% Sans « Writable », le fichier est en lecture seule.
lecture = matfile(fLent);
assert(~lecture.Properties.Writable);
matfileRefuse = false;
try
    lecture.z = 1;
catch
    matfileRefuse = true;
end
assert(matfileRefuse);
delete(fLent);

%% ---------------------------------------------------------------- fscanf
fLu = fullfile(bac, 'matlibre_fscanf.txt');
fid = fopen(fLu, 'w');
fprintf(fid, '1 2 3 4 5 6');
fclose(fid);
fid = fopen(fLu, 'r');
assert(isequal(fscanf(fid, '%d')', [1 2 3 4 5 6]));
fclose(fid);
% La lecture s'arrete ou on le demande, et reprend la ou elle s'etait
% arretee : c'est ce qui distingue fscanf de sscanf.
fid = fopen(fLu, 'r');
premiers = fscanf(fid, '%d', 3);
suivants = fscanf(fid, '%d');
fclose(fid);
assert(isequal(premiers(:)', [1 2 3]));
assert(isequal(suivants(:)', [4 5 6]));
fid = fopen(fLu, 'r');
grilleLue = fscanf(fid, '%d', [2 3]);
fclose(fid);
assert(isequal(grilleLue, [1 3 5; 2 4 6]));
delete(fLu);

%% -------------------------------------------------------- chemins et dir
% genpath descend dans les sous-dossiers et laisse de cote ceux que
% MATLAB reserve.
chemins = genpath(fullfile(matlabroot(), 'aide'));
assert(~isempty(strfind(chemins, 'aide')));
assert(chemins(end) == pathsep());
inventaire = what(fullfile(matlabroot(), 'matlab'));
assert(numel(inventaire.m) > 100);
% fileattrib decrit un fichier existant et refuse ce qui n'existe pas.
fAttribut = fullfile(bac, 'matlibre_attribut.txt');
fid = fopen(fAttribut, 'w');
fclose(fid);
[trouve, ~, attributs] = fileattrib(fAttribut);
assert(trouve && attributs.UserRead == 1 && attributs.directory == 0);
delete(fAttribut);
assert(~fileattrib(fullfile(bac, 'matlibre_absent_xyz.txt')));

%% ------------------------------------------------------------- calendrier
assert(eomday(2024, 2) == 29);
assert(eomday(2023, 2) == 28);
assert(eomday(2024, 4) == 30);
fevrier = calendar(2024, 2);
assert(isequal(size(fevrier), [6 7]));
assert(fevrier(1, 5) == 1);          % le 1er fevrier 2024 est un jeudi
assert(max(fevrier(:)) == 29);
assert(weeknum(datenum(2024, 1, 8)) == 2);
assert(yyyymmdd(datetime(2024, 2, 3)) == 20240203);
assert(months('31-mar-2024', '30-apr-2024') == 1);
assert(months(datenum(2024, 1, 15), datenum(2024, 3, 14)) == 1);
% L'horloge a des fractions de seconde : la page datestr (R2024a) montre
% « datestr(now, ...FFF...) » rendre 33.228 s, et la page clock des secondes
% decimales. Avant, l'ecart valait 0 ou 1.
for lire = {@() datetime(clock), @() datetime('now'), ...
            @() datetime(now, 'ConvertFrom', 'datenum')}
    avant = lire{1}();
    pause(0.05);
    ecart = seconds(lire{1}() - avant);
    assert(ecart > 0.04 && abs(ecart - round(ecart)) > 1e-5, func2str(lire{1}));
end

% datestr ecrit « 31-Mar-2024 » : datenum doit savoir le relire.
assert(datenum('31-Mar-2024') == datenum(2024, 3, 31));
assert(strcmp(datestr(datenum('31-Mar-2024 13:45:00')), '31-Mar-2024 13:45:00'));
% DATESTR en entier : les symboles de MATLAB, les formats numeriques, le
% format 1 a minuit, l'arrondi qui retient, les vecteurs de date.
instant = datenum(2024, 3, 5, 14, 7, 9.25);
attendus = {'ddd', 'Tue'; 'dddd', 'Tuesday'; 'mmmm', 'March'; 'mmm', 'Mar'; 'm', 'M'; ...
            'd', 'T'; 'yy', '24'; 'QQ-YY', 'Q1-24'; 'FFF', '250'; 'HH:MM PM', ' 2:07 PM'; ...
            'yyyy-mm-dd HH:MM:SS.FFF', '2024-03-05 14:07:09.250'};
for k = 1:size(attendus, 1)
    assert(strcmp(datestr(instant, attendus{k, 1}), attendus{k, 2}), attendus{k, 1});
end
numeros = {0, '05-Mar-2024 14:07:09'; 1, '05-Mar-2024'; 2, '03/05/24'; 13, '14:07:09'; ...
           14, ' 2:07:09 PM'; 17, 'Q1-24'; 21, 'Mar.05,2024 14:07:09'; 23, '03/05/2024'; ...
           29, '2024-03-05'; 30, '20240305T140709'; 31, '2024-03-05 14:07:09'};
for k = 1:size(numeros, 1)
    assert(strcmp(datestr(instant, numeros{k, 1}), numeros{k, 2}), ...
           sprintf('format %d', numeros{k, 1}));
end
assert(strcmp(datestr(datenum(2024, 3, 5)), '05-Mar-2024'), 'a minuit, le format 1');
assert(strcmp(datestr(datenum(2024, 3, 5, 23, 59, 59.6)), '06-Mar-2024 00:00:00'), ...
       'la seconde arrondie retient jusqu''au jour');
assert(strcmp(datestr(datenum(2024, 3, 5, 0, 30, 0), 'HH:MM AM'), '12:30 AM'), 'minuit et demi');
assert(strcmp(datestr([2024 3 5 14 7 9]), '05-Mar-2024 14:07:09') && ...
       isequal(datestr([2024 3 5 0 0 0; 2024 13 1 0 0 0]), ['05-Mar-2024'; '01-Jan-2025']), ...
       'les vecteurs de date');
% « if the minutes element is 70, then datestr adjusts the hours element by 1
% [...]. If the minutes element is -15 [...] sets the minutes element to 45.
% datestr sets month values less than 1 to 1. » (page datestr, R2024a)
assert(strcmp(datestr([2003 10 24 12 70 7]), '24-Oct-2003 13:10:07') && ...
       strcmp(datestr([2003 10 24 12 -15 7]), '24-Oct-2003 11:45:07') && ...
       strcmp(datestr([2003 -2 24 12 0 7]), '24-Jan-2003 12:00:07'), 'un champ hors de ses bornes');
assert(strcmp(datestr(instant, -1), '05-Mar-2024 14:07:09') && ...
       strcmp(datestr(floor(instant), -1), '05-Mar-2024') && ...
       strcmp(datestr(datetime(2024, 3, 5, 14, 7, 9)), '05-Mar-2024 14:07:09'), ...
       'le format -1 est celui d''office ; une datetime');
assert(size(datestr(instant + (0:5)), 1) == 6, 'six numeros de serie, non un vecteur de date');
assert(isequal(datestr(datenum(2024, [1 2], 1), 'mmmm'), ['January '; 'February']), ...
       'plusieurs dates : une ligne chacune, completee d''espaces');
try
    datestr(instant, 32);
    error('datestr:essai', 'le format 32 aurait du etre refuse');
catch err
    assert(strcmp(err.identifier, 'MATLAB:datestr:DateFormat'));
end

%% ------------------------------- la famille moderne des chaines
% ERASE, REPLACE, INSERTAFTER, INSERTBEFORE, EXTRACT* et COUNT : toutes
% acceptent un texte, une cellule ou un tableau string, et rendent la
% forme qu'on leur donne.
assert(strcmp(erase('bonjour le monde', 'le '), 'bonjour monde'));
assert(isequal(erase({'a1b', 'a2b'}, 'a'), {'1b', '2b'}));
assert(strcmp(erase('abc', ''), 'abc'), 'un motif vide ne retire rien');

% REPLACE prend plusieurs motifs a la fois, la ou STRREP n'en prend qu'un.
assert(strcmp(replace('a-b-c', '-', '+'), 'a+b+c'));
assert(strcmp(replace('abc', {'a', 'c'}, {'x', 'y'}), 'xby'));
assert(strcmp(replace('aXa', 'a', 'b'), 'bXb'));
assert(isequal(replace({'aa', 'ba'}, 'a', 'Z'), {'ZZ', 'bZ'}));

% L'insertion se fait a chaque occurrence, non seulement a la premiere.
assert(strcmp(insertAfter('abc', 'b', 'X'), 'abXc'));
assert(strcmp(insertAfter('a,b,c', ',', ' '), 'a, b, c'));
assert(strcmp(insertBefore('abc', 'b', 'X'), 'aXbc'));
assert(strcmp(insertBefore('fichier.txt', '.', '_v2'), 'fichier_v2.txt'));

% Un motif absent rend la chaine vide, non une erreur : c'est ce qui
% permet d'enchainer sans tester.
assert(strcmp(extractAfter('bonjour monde', 'bonjour '), 'monde'));
assert(strcmp(extractBefore('bonjour monde', ' monde'), 'bonjour'));
assert(isempty(extractAfter('abc', 'z')));
assert(isempty(extractBefore('abc', 'z')));
assert(strcmp(extractAfter('abcdef', 3), 'def'));
assert(strcmp(extractBefore('abcdef', 4), 'abc'));
assert(strcmp(extractBetween('<a>texte</a>', '<a>', '</a>'), 'texte'));
assert(strcmp(extractBetween('abcdef', 2, 4), 'bcd'));
assert(strcmp(extractBetween('<a>x</a>', '<a>', '</a>', ...
                             'Boundaries', 'inclusive'), '<a>x</a>'));

% COUNT compte sans recouvrement : « aaa » ne contient qu'une fois « aa ».
assert(count('abcabc', 'abc') == 2);
assert(count('aaa', 'aa') == 1);
assert(isequal(count({'aa', 'aaa'}, 'a'), [2 3]));
assert(count('ABC', 'abc', 'IgnoreCase', true) == 1);

% MATCHES exige l'egalite entiere, la ou CONTAINS se contente d'une
% occurrence.
assert(matches('abc', 'abc'));
assert(~matches('abc', 'ab'));
assert(contains('abc', 'ab'), 'CONTAINS, lui, dit oui');
assert(isequal(matches({'a', 'b'}, 'a'), [true false]));
assert(matches('ABC', 'abc', 'IgnoreCase', true));

% REGEXPTRANSLATE rend un texte cherchable litteralement : sans lui, le
% point d'« a.b » serait un joker et trouverait aussi « axb ».
assert(strcmp(regexptranslate('escape', 'a.b*c'), ['a\' '.b\' '*c']));
assert(strcmp(regexptranslate('wildcard', '*.txt'), ['.*\' '.txt']));
assert(~isempty(regexp('a.b', regexptranslate('escape', 'a.b'), 'once')));
assert(isempty(regexp('axb', regexptranslate('escape', 'a.b'), 'once')), ...
       'echappe, le point ne joue plus le joker');

% NaN et les infinis s'ecrivent comme MATLAB les ecrit — NaN, Inf, -Inf —
% et non comme la bibliotheque C (nan, inf) : un texte que MAT2STR rend se
% relit, et un message qui cite une valeur la cite telle qu'on l'a tapee.
assert(strcmp(num2str(NaN), 'NaN') && strcmp(num2str(Inf), 'Inf') && ...
       strcmp(num2str(-Inf), '-Inf'), 'num2str de NaN et des infinis');
assert(isequal(num2str([1 NaN; Inf 2]), ['  1  NaN'; 'Inf    2']), 'num2str d''une matrice');
% num2str d'un tableau : la largeur commune de MATLAB, puis les blancs de
% tete otes.
assert(strcmp(num2str([1 2.5]), '1         2.5'));
assert(strcmp(num2str([1 10 100]), '1   10  100'));
assert(strcmp(num2str([pi exp(1)]), '3.1416      2.7183'));
% format short au plus pres de MATLAB (E8).
format short
assert(strcmp(evalc('disp([1.5 2.25])'), sprintf('    1.5000    2.2500\n')));
assert(strcmp(evalc('disp([1 NaN 3])'), sprintf('     1   NaN     3\n')));
assert(strcmp(evalc('disp([1000.5 2])'), sprintf('   1.0e+03 *\n\n    1.0005    0.0020\n')));
assert(strcmp(evalc('disp([1+2i 3-4i])'), sprintf('   1.0000 + 2.0000i   3.0000 - 4.0000i\n')));
assert(strcmp(strtrim(evalc('x = 1e10')), 'x = 1.0000e+10'));
assert(strcmp(mat2str([1 NaN -Inf Inf]), '[1 NaN -Inf Inf]'), 'mat2str de NaN et des infinis');
assert(isequaln(eval(mat2str([1 NaN -Inf Inf])), [1 NaN -Inf Inf]), 'mat2str se relit');
assert(strcmp(mat2str(complex(1, Inf)), '1+Infi') && strcmp(mat2str(complex(1, -Inf)), '1-Infi'));
assert(strcmp(num2str(complex(NaN, 2)), 'NaN+2i'));
assert(strcmp(int2str(Inf), 'Inf') && strcmp(int2str(-Inf), '-Inf'));
% « Converted missing values, such as NaN, display as <missing> » ; les
% autres nombres s'ecrivent comme num2str les ecrit, tout le tableau a la
% precision du plus grand (exemples de la page « string »).
assert(ismissing(string(NaN)) && string(-Inf) == "-Inf", 'string de NaN et des infinis');
assert(isequal(string([137 3.1e-3 8.5e-6]), ["137" "0.0031" "8.5e-06"]));
assert(isequal(string([256 pi 8.9e-3]), ["256" "3.141593" "0.0089"]));
assert(string(pi) == "3.1416" && "a" + pi == "a3.1416" && isequal(["x" 2.5], ["x" "2.5"]));
assert(isequal(string(logical([0 1])), ["false" "true"]) && "x" + true == "xtrue");
assert(isequal(string({137, 'foo'}), ["137" "foo"]) && isequal(string(['ab'; 'cd']), ["ab"; "cd"]));
% « Converting a string that does not represent a single numeric value to
% double will produce a NaN result. »
assert(isequal(double(["256" "3.1416" "8.9e-3"]), [256 3.1416 0.0089]) && isnan(double("abc")));
assert(isnan(double("1 2")) && isnan(double("")));
assert(str2double('1,200.34') == 1200.34 && str2double('3.14 + 2.7i') == 3.14 + 2.7i);
assert(isequaln(str2double({'2.718', 'x'; '137', 5}), [2.718 NaN; 137 NaN]));
% Les comparaisons de chaines suivent l'ordre des codes.
assert("ABC" < "abc" && isequal(["Sanchez" "Jones" "de Ponte"] > "Matthews", [true false true]));
assert(isequal(["Mercury" "Gemini"] == 'Gemini', [false true]));
assert(isequal(sort(["Santos" "Burns"; "Jones" "Morita"; "Petrov" "Adams"]), ...
               ["Jones" "Adams"; "Petrov" "Burns"; "Santos" "Morita"]));
assert(isequal(strcat(["a" "b"], "c"), ["ac" "bc"]) && isequal(cellstr(["a" "b "]), {'a', 'b '}));

%% ------------------------------------------- textscan (exemples de sa page)
C = textscan('0.41 8.24 3.57 6.24 9.27', '%f');
assert(isequal(C{1}, [0.41; 8.24; 3.57; 6.24; 9.27]));
C = textscan('0.41 8.24 3.57 6.24 9.27', '%3.1f %*1d');
assert(isequal(C{1}, [0.4; 8.2; 3.5; 6.2; 9.2]), 'largeur, precision et champ saute');
C = textscan('0xFF 0x100 0x3C5E A F 10', '%x');
assert(isa(C{1}, 'uint64') && isequal(double(C{1}'), [255 256 15454 10 15 16]));
C = textscan('0b101010 0b11 0b100 1001 10', '%b');
assert(isequal(double(C{1}'), [42 3 4 9 2]));
T = ['09/12/2005 Level1 12.34 45 1.23e10 inf Nan Yes 5.1+3i' newline ...
     '10/12/2005 Level2 23.54 60 9e19 -inf  0.001 No 2.2-.5i' newline ...
     '11/12/2005 Level3 34.90 12 2e5   10  100   No 3.1+.1i' newline];
C = textscan(T, '%{dd/MM/yyyy}D Level%d %f32 %d8 %u %f %f %s %f');
assert(isdatetime(C{1}) && day(C{1}(2)) == 10 && isequal(C{2}, int32([1; 2; 3])));
assert(isa(C{3}, 'single') && isequal(C{4}, int8([45; 60; 12])));
assert(isequal(C{5}, [intmax('uint32'); intmax('uint32'); 200000]));
assert(isequal(C{6}, [Inf; -Inf; 10]) && isequal(C{8}, {'Yes'; 'No'; 'No'}));
assert(isequal(C{9}, [5.1 + 3i; 2.2 - 0.5i; 3.1 + 0.1i]));
C = textscan(sprintf('abc, 2, NA, 3, 4\n// Comment Here\ndef, na, 5, 6, 7\n'), ...
             '%s %n %n %n %n', 'Delimiter', ',', 'TreatAsEmpty', {'NA', 'na'}, ...
             'CommentStyle', '//');
assert(isequal(C{1}, {'abc'; 'def'}) && isequaln(C{2}, [2; NaN]) && isequaln(C{3}, [NaN; 5]));
C = textscan(sprintf('1, 2, 3, 4,  , 6\n7, 8, 9,  , 11, 12\n'), '%f %f %f %f %u8 %f', ...
             'Delimiter', ',', 'EmptyValue', -Inf);
assert(isequal(C{4}, [4; -Inf]) && isequal(C{5}, uint8([0; 11])));
C = textscan(sprintf('1,2,3\n4,5,6'), '%f %f %f', 'Delimiter', ',', 'CollectOutput', true);
assert(isequal(C, {[1 2 3; 4 5 6]}));
C = textscan(sprintf('a,b,,,c\n'), '%s', 'Delimiter', ',', 'MultipleDelimsAsOne', true);
assert(isequal(C{1}, {'a'; 'b'; 'c'}));
C = textscan('"a b" c', '%q %s', 'TextType', 'string');
assert(isequal(C, {"a b", "c"}));
[C, position] = textscan('1 2 3 4', '%f', 2);
assert(isequal(C{1}, [1; 2]) && position == 3);
% Un fichier se lit d'ou il en est, et la fin s'y voit.
f = [tempname '.txt'];
fid = fopen(f, 'w');
fprintf(fid, 'nom age\nAnne 32\nBob 41\n');
fclose(fid);
fid = fopen(f);
C = textscan(fid, '%s %f', 'HeaderLines', 1);
assert(isequal(C, {{'Anne'; 'Bob'}, [32; 41]}) && feof(fid) == 1);
frewind(fid);
C = textscan(fid, '%s %s', 1);
assert(isequal(C, {{'nom'}, {'age'}}) && feof(fid) == 0);
C = textscan(fid, '%s %f');
assert(isequal(C{2}, [32; 41]));
fclose(fid);
delete(f);
% « %*[^\n] » saute le reste de la ligne, et d'elle seule.
C = textscan(sprintf('a banana\nb x\nc\nd n n\n'), '%s %*[^\n]');
assert(isequal(C, {{'a'; 'b'; 'c'; 'd'}}));
C = textscan(sprintf('1,x,y\n2\n3,z\n'), '%f %*[^\n]', 'Delimiter', ',');
assert(isequal(C, {[1; 2; 3]}));
% Une ligne plus courte que le format ne prend rien a la suivante.
C = textscan(sprintf('1,2\n3,4,5\n\n6\n7,8,9'), '%f %f %f', 'Delimiter', ',', 'CollectOutput', true);
assert(isequaln(C{1}, [1 2 NaN; 3 4 5; 6 NaN NaN; 7 8 9]));
C = textscan(sprintf('a,b\nc,d,e\n'), '%s %s %d', 'Delimiter', ',');
assert(isequal(C{1}, {'a'; 'c'}) && isequal(C{3}(1), int32(0)));
% Un grand fichier lu par morceaux rend la meme chose que d'un coup.
f = [tempname '.txt'];
fid = fopen(f, 'w');
valeurs = [1:20000; (1:20000) / 7];
fprintf(fid, '%d;%.15g\r\n', valeurs);
fclose(fid);
fid = fopen(f);
lues = zeros(0, 2);
while ~feof(fid)
    C = textscan(fid, '%f %f', 3500, 'Delimiter', ';', 'CollectOutput', true);
    lues = [lues; C{1}]; %#ok<AGROW>
end
fclose(fid);
assert(size(lues, 1) == 20000 && max(max(abs(lues - valeurs'))) < 1e-9);
fid = fopen(f);
textscan(fid, '%f %f', 2, 'Delimiter', ';');
assert(ftell(fid) == numel(sprintf('%d;%.15g\r\n', valeurs(:, 1:2))) && feof(fid) == 0);
fclose(fid);
delete(f);
% Une virgule decimale n'est pas un separateur de milliers.
f = [tempname '.csv'];
fid = fopen(f, 'w');
fprintf(fid, 'temps;valeur\n1;3,14\n2;2,72\n');
fclose(fid);
T = readtable(f);
assert(isequal(T.temps, [1; 2]) && ~isnumeric(T.valeur) && strcmp(char(T.valeur(1)), '3,14'));
C = readcell(f);
assert(isequal(C{2, 1}, 1) && strcmp(C{2, 2}, '3,14'));
M = readmatrix(f);
assert(isequaln(M, [1 NaN; 2 NaN]));
delete(f);
assert(str2double('1,200.34') == 1200.34);

%% --------------------------------- fread et fwrite : tailles, sauts, ordre
f = [tempname '.bin'];
fid = fopen(f, 'w+');
assert(fwrite(fid, 1:9) == 9);
frewind(fid);
[A, n] = fread(fid, [2 Inf]);
assert(isequal(A, [1 3 5 7 9; 2 4 6 8 0]) && n == 9);
frewind(fid);
[A, n] = fread(fid, [2 3], 'uint8=>uint8');
assert(isequal(A, uint8([1 3 5; 2 4 6])) && isa(A, 'uint8') && n == 6 && ftell(fid) == 6);
frewind(fid);
assert(isequal(fread(fid, 2, 'uint16', 0, 'b'), [258; 772]), 'poids fort d''abord');
frewind(fid);
assert(isequal(fread(fid, [1 4], '2*uint8', 1), [1 2 4 5]), 'un octet saute apres deux');
fclose(fid);
fid = fopen(f, 'w');
fwrite(fid, intmax('int64') - 1, 'int64');
fwrite(fid, [1 2], 'uint16', 0, 'ieee-be');
fclose(fid);
fid = fopen(f);
assert(fread(fid, 1, '*int64') == intmax('int64') - 1, 'un int64 sans passer par un double');
assert(isequal(fread(fid)', [0 1 0 2]));
fclose(fid);
delete(f);

disp('texte et entrees-sorties : toutes les verifications passent');
