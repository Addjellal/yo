% test_langage.m — sémantique du langage : contrôle, portées, types.
%
% Comme dans MATLAB depuis R2016b, les fonctions locales d'un script sont
% écrites à la fin du fichier.
disp('--- langage ---');

% Affectations et opérateurs composés.
a = 1;
a += 2;
assert(a == 3);
a *= 4;
assert(a == 12);

% Comparaisons et court-circuit.
assert(true && ~false);
assert(1 > 0 || effetDeBord());

% if / elseif / else.
assert(strcmp(classer(-1), 'negatif'));
assert(strcmp(classer(0), 'nul'));
assert(strcmp(classer(2), 'positif'));

% Boucles, break et continue.
somme = 0;
for k = 1:10
    if mod(k, 2) == 0
        continue;
    end
    if k > 7
        break;
    end
    somme = somme + k;
end
assert(somme == 1 + 3 + 5 + 7);

% while avec condition composée.
n = 0;
x = 100;
while x > 1 && n < 50
    x = x / 2;
    n = n + 1;
end
assert(n == 7);

% switch avec cellule de cas.
assert(strcmp(jour(6), 'week-end'));
assert(strcmp(jour(1), 'lundi'));
assert(strcmp(jour(3), 'semaine'));

% Récursion.
assert(fact(6) == 720);

% varargin, nargin, nargout.
[a1, a2] = compte(1, 2, 3);
assert(a1 == 3 && a2 == 6);
assert(combien(1) == 1);
assert(combien(1, 2) == 2);

% Fermetures.
g = fabriquerCompteur(10);
assert(g(5) == 15);

% Poignées dans une cellule.
operations = {@(x) x + 1, @(x) x * 2, @sqrt};
assert(operations{1}(1) == 2);
assert(operations{2}(3) == 6);
assert(abs(operations{3}(9) - 3) < 1e-12);

% Structures et tableaux de structures.
s.nom = 'essai';
s.valeur = 42;
assert(isfield(s, 'nom'));
assert(numel(fieldnames(s)) == 2);
s = rmfield(s, 'nom');
assert(~isfield(s, 'nom'));
t(1).x = 1;
t(2).x = 2;
assert(numel(t) == 2);
assert(t(2).x == 2);

% Champ dynamique.
u = struct();
champ = 'dyn';
u.(champ) = 5;
assert(u.dyn == 5);

% Cellules imbriquées.
c = {1, {2, 3}, 'quatre'};
assert(numel(c) == 3);
assert(iscell(c{2}));
assert(c{2}{2} == 3);
[p, q] = c{1:2};
assert(p == 1);

% cellfun et arrayfun.
assert(isequal(cellfun(@numel, {'a', 'bb', 'ccc'}), [1 2 3]));
assert(isequal(arrayfun(@(v) v^2, 1:3), [1 4 9]));
% Sans sortie demandee, la fonction peut n'en rendre aucune.
assert(strcmp(strtrim(evalc('arrayfun(@(v) fprintf(''%d;'', v), 1:3)')), '1;2;3;'));
assert(strcmp(strtrim(evalc('cellfun(@(v) disp(v), {''a''})')), 'a'));
% Le tableau a la classe des resultats, qui doit etre la meme pour tous.
assert(strcmp(arrayfun(@(v) char(v), 65:67), 'ABC') && isa(arrayfun(@int8, 1:2), 'int8'));
assert(isequal(arrayfun(@(v) intmax('int64') - v, int64([0 1]')), intmax('int64') - int64([0 1]')));
assert(isequal(cellfun(@(c) string(c), {'a', 'b'; 'c', 'd'}), ["a" "b"; "c" "d"]));
champs = arrayfun(@(v) struct('n', v), 1:3);
assert(isstruct(champs) && isequal([champs.n], 1:3));
leve = '';
try
    q = arrayfun(@(v) disp(v), []);
    q = cellfun(@(c) c, {1, 'a'});
catch err
    leve = err.identifier;
end
assert(strcmp(leve, 'MatLibre:cellfun:classesDifferentes') && isequal(q, []));
clear champs q
r = cellfun(@(v) v * 2, {1, 2}, 'UniformOutput', false);
assert(r{2} == 4);

% Erreurs et identifiants.
leve = false;
try
    error('MonModule:monErreur', 'valeur %d refusee', 7);
catch e
    leve = strcmp(e.identifier, 'MonModule:monErreur');
    assert(~isempty(strfind(e.message, '7')));
end
assert(leve);

% global et persistent.
global compteurGlobal
compteurGlobal = 0;
incrementer();
incrementer();
assert(compteurGlobal == 2);
appels();
assert(appels() == 2);

% Types entiers et logiques.
assert(int8(200) == 127);
assert(uint8(-5) == 0);
assert(isa(single(1), 'single'));
assert(islogical(true));
assert(class(1) == 'double');
assert(int32(7) / int32(2) == 4);

% Nombres complexes.
z = 3 + 4i;
assert(abs(z) == 5);
assert(real(z) == 3 && imag(z) == 4);
assert(conj(z) == 3 - 4i);
assert(abs(sqrt(-4) - 2i) < 1e-12);

%% ------------------- affectation multiple dans une liste separee
% Une cible qui designe plusieurs elements consomme autant de sorties :
% c'est l'idiome [c{:}] = deal(...) de MATLAB.
c = cell(1, 3);
[c{:}] = deal(1, 2, 3);
assert(isequal(c, {1, 2, 3}));
d = cell(1, 2);
[d{:}] = size(zeros(2, 3));
assert(isequal(d, {2, 3}));
e = cell(1, 3);
[e{1:2}] = deal(4, 5);
assert(isequal(e{1}, 4) && isequal(e{2}, 5) && isempty(e{3}));
f = cell(1, 3);
[f{[1 3]}] = deal(7, 8);
assert(isequal(f{1}, 7) && isempty(f{2}) && isequal(f{3}, 8));
% Sur un tableau de structures, le champ se remplit element par element.
s = struct('a', {[] []});
[s.a] = deal(7, 8);
assert(s(1).a == 7 && s(2).a == 8);
% Un champ absent est cree.
t = struct('x', {1 2});
[t.y] = deal(10, 20);
assert(t(1).y == 10 && t(2).y == 20);
% Les cibles simples n'ont pas change de comportement.
[g, h] = deal(1, 2);
assert(g == 1 && h == 2);
cc = {0 0};
cc{end} = 5;
assert(isequal(cc, {0, 5}));
cc{end+1} = 6;
assert(numel(cc) == 3 && cc{3} == 6);

% « [s(2:3).a] = ... » : une sortie par élément désigné, même au-delà de la
% fin, et même quand le tableau n'existe pas encore.
sListe = struct('a', {1, 2, 3});
[sListe(1:2).a] = deal(0);
assert(isequal([sListe.a], [0 0 3]));
[sListe([3 1]).a] = deal(8, 9);
assert(isequal([sListe.a], [9 0 8]));
[sListe(end:end + 1).a] = deal(7, 6);
assert(isequal([sListe.a], [9 0 7 6]));
[sListe(logical([1 0 0 1])).a] = deal(-1, -2);
assert(isequal([sListe.a], [-1 0 7 -2]));
[sListe(:).b] = deal('x');
assert(isequal({sListe.b}, {'x', 'x', 'x', 'x'}));
[sNeuve(1:3).n] = deal(1, 2, 3);
assert(isequal(size(sNeuve), [1 3]) && isequal([sNeuve.n], 1:3));
[sListe(2).a, resteListe] = deal(10, 11);
assert(sListe(2).a == 10 && resteListe == 11);

%% --------------------------------------------- syntaxe commande
% MATLAB accepte « f arg1 arg2 » pour n'importe quelle fonction, pas pour
% une liste choisie : c'est ainsi que s'ecrivent « cvx_begin sdp » ou
% « hold on ». La regle est syntaxique, sauf que le nom ne doit pas etre
% une variable — « x -1 » soustrait quand x en est une.
assert(strcmp(evalc('disp bonjour'), sprintf('bonjour\n')));
% evalc capture aussi les avertissements et fprintf(2, ...) : tout ce qui
% s'écrirait dans la fenêtre de commande, hors les erreurs. lastwarn les
% retient comme ailleurs.
lastwarn('');
sortieAvert = evalc('warning(''essai:evalc'', ''un avertissement capture'')');
assert(~isempty(strfind(sortieAvert, 'Warning: un avertissement capture')), ...
       'evalc capture les avertissements');
[~, idAvert] = lastwarn();
assert(strcmp(idAvert, 'essai:evalc'));
assert(~isempty(strfind(evalc('fprintf(2, ''vers la sortie d''''erreur'')'), ...
                        'vers la sortie d''erreur')), 'evalc capture fprintf(2, ...)');
sortieImbriquee = evalc('x = evalc(''warning(''''dedans'''')''); disp(numel(x) > 0)');
assert(~isempty(strfind(sortieImbriquee, '1')) && ...
       isempty(strfind(sortieImbriquee, 'dedans')), ...
       'un evalc dans un evalc garde pour lui ce qu''il capture');

xCmd = 10;
assert(xCmd -1 == 9);          % xCmd est une variable : soustraction
assert(xCmd - 1 == 9);
assert(xCmd-1 == 9);

% Un nom qui n'est pas une variable prend ses arguments comme du texte.
% La syntaxe commande n'existe qu'en instruction seule : « r = f arg » est
% une erreur de syntaxe en MATLAB aussi.
assert(strcmp(commandeDEssai('un', 'deux'), 'un|deux'));
sortieCmd = evalc('commandeDEssai trois quatre');
assert(~isempty(strfind(sortieCmd, 'trois|quatre')));
% L'apostrophe groupe : « f 'un texte' » ne fait qu'un argument.
sortieCmd = evalc('commandeDEssai ''un texte'' seul');
assert(~isempty(strfind(sortieCmd, 'un texte|seul')));
% Un operateur colle au mot en fait partie.
sortieCmd = evalc('commandeDEssai -verbose');
assert(~isempty(strfind(sortieCmd, '-verbose')));

% Une barre oblique collee au mot aussi : sans cela « addpath /usr/lib »
% et « cd /tmp » se liraient comme des divisions, et un chemin absolu ne
% s'ecrit pas autrement.
sortieCmd = evalc('commandeDEssai /usr/local/lib');
assert(~isempty(strfind(sortieCmd, '/usr/local/lib')));
sortieCmd = evalc('commandeDEssai /a/b-c-5bbd/d');
assert(~isempty(strfind(sortieCmd, '/a/b-c-5bbd/d')));
sortieCmd = evalc('commandeDEssai \\serveur\\part');
assert(~isempty(strfind(sortieCmd, '\\serveur\\part')));
% De meme tout operateur colle au mot et detache du nom : « ls ./d »
% appelle ls('./d') (page « Choose Command Syntax or Function Syntax »).
for motCmd = {'./d', '../a/b.m', '..', '.', '*.m', '*x', '==d', '<d', '.^2', '--help'}
    sortieCmd = evalc(['commandeDEssai ' motCmd{1}]);
    assert(~isempty(strfind(sortieCmd, motCmd{1})), motCmd{1});
end
% Deux mots de suite sont une commande, quoi qu'il vienne apres : la page
% « Choose Command Syntax or Function Syntax » donne « strcmp class(A) int8 »
% pour strcmp('class(A)','int8').
casCmd = {'deux -args {0}', 'deux|-args|{0}'; 'class(A) int8', 'class(A)|int8'
          'deux - trois', 'deux|-|trois'};
% Un groupe entre parentheses, crochets ou accolades passe tel qu'il est
% ecrit : « codegen foo2 -args {0, ones(3,5)} » est un exemple de MATLAB Coder.
casCmd = [casCmd; {'f -args {0, ones(3,5)} -c', 'f|-args|{0, ones(3,5)}|-c'
                   'f {0,coder.typeof(''a'')} "b"', 'f|{0,coder.typeof(''a'')}|"b"'
                   'f {"A",[1 2;3 4]}', 'f|{"A",[1 2;3 4]}'
                   'f(a,b{1}) c', 'f(a,b{1})|c'}];
for k = 1:size(casCmd, 1)
    sortieCmd = evalc(['commandeDEssai ' casCmd{k, 1}]);
    assert(contains(sortieCmd, ['''' strrep(casCmd{k, 2}, '''', '''''') '''']) || ...
           contains(sortieCmd, casCmd{k, 2}), '%s : %s', casCmd{k, 1}, sortieCmd);
end
% Hors d'un groupe, la virgule et le point-virgule finissent la commande ; un
% crochet que rien ne ferme n'ouvre pas de groupe.
eval('commandeDEssai un {2; suiteCmd = 1;');
assert(suiteCmd == 1);
eval('commandeDEssai un; suiteCmd = [2, 3];');
assert(isequal(suiteCmd, [2 3]));
clear casCmd suiteCmd

% L'espace de travail compte : a l'invite, « a -b » soustrait.
dixCmd = 10; deuxCmd = 2;
assert(eval('dixCmd -deuxCmd') == 8);
eval('dixCmd ./deuxCmd;');
assert(ans == 5);
eval('dixCmd *deuxCmd;');
assert(ans == 20);
% Un script lit les variables de qui l'appelle ; un signe egal affecte.
dossierCmd = tempname; mkdir(dossierCmd);
fid = fopen(fullfile(dossierCmd, 'scriptOperateur.m'), 'w');
fprintf(fid, 'dixCmd ./deuxCmd;\nquotientCmd = ans;\nficheCmd .nom = ''x'';\n');
fclose(fid);
addpath(dossierCmd);
scriptOperateur;
assert(quotientCmd == 5 && strcmp(ficheCmd.nom, 'x'));
rmpath(dossierCmd);
rmdir(dossierCmd, 's');
% Une variable, elle, se divise toujours : les espaces ne changent rien.
sixDivise = 6; troisDivise = 3;
assert(sixDivise /troisDivise == 2);
assert(sixDivise / troisDivise == 2);
assert(sixDivise/troisDivise == 2);

% Un mot-cle en argument reste un mot : « dbstop if error » est une
% commande, pas un « if ». Le premier jeton, lui, ne peut pas etre un
% mot-cle, donc « if x > 1 » reste un vrai if.
sortieCmd = evalc('commandeDEssai if error');
assert(~isempty(strfind(sortieCmd, 'if|error')));
xGarde = 3;
if xGarde > 1
    assert(true);
end
for kGarde = 1:2
end
assert(kGarde == 2);

%% ------------------------------------------ « for » sur un intervalle
% MATLAB parcourt un intervalle sans le construire : « for k = 1:1e9 »
% n'alloue rien. Ici, construire le vecteur demandait seize gigaoctets,
% et le programme se faisait tuer avant d'entrer dans la boucle.
compte = 0;
for k = 1:2000000000
    compte = compte + 1;
    if compte >= 1000
        break
    end
end
assert(compte == 1000);

% Le parcours reste celui de MATLAB, dans tous les cas de figure.
sommeCroissante = 0;
for k = 1:10, sommeCroissante = sommeCroissante + k; end
assert(sommeCroissante == 55);
sommePas = 0;
for k = 10:-2:1, sommePas = sommePas + k; end
assert(sommePas == 30);
sommeFractionnaire = 0;
for k = 0:0.25:1, sommeFractionnaire = sommeFractionnaire + k; end
assert(abs(sommeFractionnaire - 2.5) < 1e-12);
toursVides = 0;
for k = 1:0, toursVides = toursVides + 1; end
assert(toursVides == 0);
% « Loop indices are initialized to empty double even when the loop is not
% entered » (MATLAB Answers 337980, avec son « whos » : 0x0 double). La variable
% gardait sa valeur d'avant ou, neuve, n'existait pas : « j » y valait 1i.
for k = 1:0, end
assert(isequal(size(k), [0 0]) && isa(k, 'double'), 'une boucle vide laisse []');
k = 3;
for k = int8(5):int8(2), end
assert(isequal(size(k), [0 0]) && isa(k, 'double'), 'une boucle vide laisse [] : int8');
k = 3;
for k = [], end
assert(isequal(size(k), [0 0]), 'une boucle sur []');
sommeContinue = 0;
for k = 1:10
    if mod(k, 2) == 0
        continue
    end
    sommeContinue = sommeContinue + k;
end
assert(sommeContinue == 25);
% La variable de boucle garde sa derniere valeur, et reste un double.
for kFinal = 1:5, end
assert(kFinal == 5);
assert(strcmp(class(kFinal), 'double'));
% Une boucle sur une matrice parcourt toujours ses colonnes.
colonnes = 0;
for colonne = magic(3)
    assert(isequal(size(colonne), [3 1]));
    colonnes = colonnes + 1;
end
assert(colonnes == 3);

%% ---------------------------------------------------- eval avec sortie
% MATLAB : « eval(texte) » execute ; « x = eval(texte) » evalue une
% expression et rend sa valeur, jusqu'a nargout valeurs.
assert(eval('1+1') == 2);
assert(isequal(eval('[1 2 3]'), [1 2 3]));
[lignesEval, colonnesEval] = eval('size(magic(3))');
assert(lignesEval == 3 && colonnesEval == 3);
assert(eval('zzzInconnu', '42') == 42);
% Les variables temporaires de eval ne restent pas dans l'espace de travail.
assert(exist('matlibre__eval1__', 'var') == 0);

% evalin evalue DANS l'espace vise, avec ou sans sortie : sans cela,
% « evalin('base','x') » lisait la portee courante.
assert(essaiEvalin() == 6);

% Un evalc dans un evalc ne laisse rien echapper vers la console : le plus
% interne rend son texte au plus externe, qui le capture aussi.
sortieImbriquee = evalc('interne = evalc(''disp(42)''); disp([''vu : '' strtrim(interne)])');
assert(~isempty(strfind(sortieImbriquee, 'vu : 42')));

%% ------------------------------------------- « return » dans un script
% MATLAB : « return force le retour du controle au programme appelant
% avant la fin du script ou de la fonction ». Un script s'arrete donc sur
% « return » — et rien de plus : ni la fonction qui l'a lance, ni, dans une
% interface, la boucle d'evenements que l'exception traverserait.
clear marqueRetour
scriptQuiRend;                      % appele par son nom
assert(exist('marqueRetour', 'var') == 1);
assert(marqueRetour == 1);          % la ligne d'apres n'a pas tourne

clear marqueRetour
run('scriptQuiRend');               % appele par « run »
assert(marqueRetour == 1);

% Lance depuis une fonction, le script rend la main a la fonction, qui
% continue : c'est le sens de « programme appelant ».
assert(lanceurDeScript(true) == 42);
assert(lanceurDeScript(false) == 42);

% Un script peut porter ses propres fonctions locales. Ce qui fait un
% script, c'est d'avoir des instructions au plus haut niveau, pas d'etre
% depourvu de fonctions : un fichier qui commence par du code et finit par
% des « function » reste un script, et ses locales lui appartiennent.
clear marqueLocale marqueChainee
scriptAFonctionsLocales;
assert(marqueLocale == 42);                     % la locale a recu son argument
assert(strcmp(marqueChainee, 'essai : 5'));     % et une locale en appelle une autre
% Les variables du script restent dans l'espace de l'appelant, comme
% toujours -- porter des fonctions n'y change rien.
assert(exist('marqueLocale', 'var') == 1);
% Mais les fonctions locales, elles, n'en sortent pas.
assert(exist('doubler', 'file') == 0 && exist('doubler', 'builtin') == 0);

% Ce qui ne porte pas de nombre ne se convertit pas. Convertir une
% structure, un objet ou une poignee rendait une valeur numerique sans
% donnees, dont la premiere lecture sortait du tableau — le programme
% tombait.
for aConvertir = {struct('a', 1), @sin, {1, 2}}
    refuse = false;
    try
        double(aConvertir{1});                          %#ok<VUNUS>
    catch e
        refuse = strcmp(e.identifier, 'MATLAB:invalidConversion');
    end
    assert(refuse);
end
refuse = false;
try
    int32(struct('a', 1));                              %#ok<VUNUS>
catch e
    refuse = strcmp(e.identifier, 'MATLAB:invalidConversion') && ...
             ~isempty(strfind(e.message, 'int32'));
end
assert(refuse);

% « err.stack » nomme les cadres traverses, du plus profond au plus haut,
% avec leur ligne : c'est ce que MATLAB imprime sous le message.
try
    profondEnErreur();
catch e
    assert(numel(e.stack) >= 2);
    assert(~isempty(strfind(e.stack(1).name, 'plusProfondEncore')));
    assert(e.stack(1).line > 0);
    assert(~isempty(strfind(e.stack(2).name, 'profondEnErreur')));
    assert(e.stack(2).line > e.stack(1).line - 100);
end
% Un eval ou un evalc ne deplace pas la ligne ou l'erreur se rapporte.
try
    error(evalc('disp(1)'));
catch e
    lignesDuTest = strsplit(fileread([mfilename('fullpath') '.m']), newline, ...
                            'CollapseDelimiters', false);
    assert(contains(lignesDuTest{e.stack(1).line}, 'error(evalc('));
    assert(size(e.stack, 2) == 1 && strcmp(e.stack(1).file, [mfilename('fullpath') '.m']));
end

% « (a)(b) » : une multiplication oubliee. MATLAB le refuse a l'analyse ;
% on rendait « Index in position 1 is invalid », qui ne designe rien.
refuse = false;
try
    eval('x = (1+2)(3+4);');
catch e
    refuse = strcmp(e.identifier, 'MATLAB:parseError') && ...
             ~isempty(strfind(e.message, 'missing multiplication operator'));
end
assert(refuse);
% Ce qui reste licite le reste.
assert((1 + 2) * 3 == 9);
assert(isequal(([1 2 3])', [1; 2; 3]));

% Aucune fonction native ne doit tomber sur un argument qui n'a pas la
% forme attendue. Une cellule, une structure, une poignee ou un tableau de
% chaines ne portent aucun nombre : « nelem » y compte des elements que le
% tableau de reels n'a pas, et les parcourir sortait de la memoire — le
% programme tombait, parfois plus loin, a l'affichage. Une erreur MATLAB
% est la bonne reponse ; un plantage n'en est jamais une.
%
% On ne peut pas eprouver ici les 617 fonctions — un plantage tuerait le
% test lui-meme — mais on couvre celles ou le defaut se logeait, et les
% deux familles de garde qui les protegent.
hostiles = {struct(), @sin, {1, 2}, "", [], 'abc'};
aEprouver = {'acos', 'asin', 'angle', 'conj', 'roots', 'expm', 'rot90', ...
             'fliplr', 'flipud', 'flip', 'ctranspose', 'sort', 'sortrows', ...
             'num2str', 'mat2str', 'string', 'isletter', 'isspace', 'isdigit', ...
             'fftshift', 'ifftshift', 'zeros', 'ones', 'randi', 'speye', ...
             'histcounts', 'prctile', 'quantile', 'cumtrapz', 'nchoosek'};
for k = 1:numel(aEprouver)
    for j = 1:numel(hostiles)
        try
            feval(aEprouver{k}, hostiles{j});
        catch
            % Une erreur est le comportement voulu.
        end
    end
end
% Les arguments de taille et de dimension, eux aussi.
mauvaisesTailles = {{1, 2}, struct(), @sin, NaN, Inf, -1};
for j = 1:numel(mauvaisesTailles)
    for nom = {'zeros', 'ones', 'speye', 'size', 'reshape', 'permute', 'circshift'}
        try
            feval(nom{1}, 1, mauvaisesTailles{j});
        catch
        end
    end
end
% Une dimension negative indexait avant le tableau et corrompait le tas.
for nom = {'sum', 'all', 'any', 'prod', 'cumsum', 'cumprod', 'mean'}
    coupe = false;
    try
        feval(nom{1}, [1 2 3], -1);
    catch e
        coupe = ~isempty(strfind(e.message, 'Dimension argument'));
    end
    assert(coupe);
end
% Et ce qui doit marcher marche toujours.
assert(isequal(sort({'b', 'a'}), {'a', 'b'}));
assert(isequal(size(zeros(3, 7)), [3 7]));
assert(isequal(permute(ones(2, 3), [2 1]), ones(3, 2)));
assert(isletter('a') && ~isletter('1'));
assert(~isletter(NaN));       % isalpha(INT_MIN) lisait hors de sa table

%% ------------------------------------------------------------ inputname
% Le nom de la variable passee en argument, quand c'en etait une.
maDonnee = [1 2 3];
assert(strcmp(nomRecu(maDonnee), 'maDonnee'));
assert(isempty(nomRecu([4 5 6])));
assert(isempty(nomRecu(maDonnee + 1)));

%% ------------------------------------------------ evalin efface aussi
% « evalin('caller','clear x') » doit effacer x chez l'appelant : une
% fusion des variables ecrites ne suffit pas, il faut reporter la table
% entiere.
aEffacer = 1;
aGarder = 2;
effaceChezLAppelant('aEffacer');
assert(exist('aEffacer', 'var') == 0);
assert(exist('aGarder', 'var') ~= 0);

%% --------------------------------- les arguments hostiles, deuxieme passe
% Une fonction qui parcourt « re » d'une valeur qui n'en a pas — une
% cellule, une structure, une poignee — lit hors du tableau et fait tomber
% le programme. Le passage automatique en avait ferme deux cent
% vingt-six ; en voici seize de plus, trouves par le meme moyen. Une
% erreur MATLAB est le bon comportement, jamais un plantage.
hostiles = {{1, 2}, struct(), struct('a', 1), @sin};
fonctions = {'trace', 'triu', 'tril', 'trapz', 'vander', ...
             'toeplitz', 'sub2ind', 'upsample', 'randsample', ...
             'sparse', 'xlim', 'ylim'};
for kf = 1:numel(fonctions)
    for kh = 1:numel(hostiles)
        leve = false;
        try
            switch fonctions{kf}
                case {'sub2ind', 'upsample', 'randsample'}
                    feval(fonctions{kf}, hostiles{kh}, 1);
                case 'sparse'
                    feval(fonctions{kf}, hostiles{kh}, 1, 1);
                otherwise
                    feval(fonctions{kf}, hostiles{kh});
            end
        catch
            leve = true;
        end
        assert(leve, sprintf('%s aurait du refuser l''argument %d', fonctions{kf}, kh));
    end
end
% « unique » accepte une cellule de chaines — c'est son usage courant —
% et refuse ce qui n'a pas d'elements a comparer.
assert(numel(unique({'b', 'a', 'b'})) == 2);
for hostile = {struct(), @sin}
    refuse = false;
    try
        unique(hostile{1});
    catch
        refuse = true;
    end
    assert(refuse);
end

% « transpose », comme « .' », accepte une cellule, un tableau de structures
% ou d'objets, et refuse ce qui n'a pas de forme de tableau. De meme pour
% ce qui range autrement les elements d'un tableau.
assert(isequal(size(transpose({1, 2})), [2 1]));
trois = struct('n', {1, 2, 3});
assert(isequal(size(transpose(trois)), [3 1]) && isequal(size(permute(trois, [2 1])), [3 1]));
assert(isequal([fliplr(trois).n], [3 2 1]) && isequal(size(rot90(trois)), [3 1]));
decale = circshift(trois, 1);
assert(isequal([decale.n], [3 1 2]) && isequal(size(flipud(trois)), [1 3]));
clear trois decale
for hostile = {@sin}
    refuse = false;
    try
        transpose(hostile{1});
    catch
        refuse = true;
    end
    assert(refuse);
end

% Melanger une cellule et des nombres dans une operation d'ensemble est
% refuse : le resultat aurait des elements des deux, et l'un des deux n'a
% rien a offrir a l'autre.
for nom = {'union', 'intersect', 'setdiff'}
    melange = false;
    try
        feval(nom{1}, {1, 2}, 1);
    catch
        melange = true;
    end
    assert(melange);
end
% Ce qui doit marcher marche toujours.
assert(isequal(union([1 2], [2 3]), [1 2 3]));
assert(isequal(intersect([1 2 3], [2 3 4]), [2 3]));
assert(isequal(setdiff([1 2 3], [2]), [1 3]));
assert(numel(union({'a', 'c'}, {'b'})) == 3);
assert(trace([1 2; 3 4]) == 5);
assert(isequal(triu([1 2; 3 4]), [1 2; 0 4]));

% Une structure copiee ne partage pas ses champs : ecrire dans une copie
% ne touche pas les autres. Les champs sont partages tant que personne
% n'y ecrit, ce qui economise la copie ; c'est l'ecriture qui doit
% detacher. Sans cela, « repmat({s}, 1, 3) » rendait trois cases qui
% pointaient les memes champs.
modele = struct('valeur', 0);
cases = repmat({modele}, 1, 3);
for k = 1:3
    cases{k}.valeur = 10 * k;
end
assert(isequal([cases{1}.valeur, cases{2}.valeur, cases{3}.valeur], [10 20 30]));
% Meme chose avec un indice explicite dans la chaine d'affectation.
cases = repmat({modele}, 1, 3);
for k = 1:3
    cases{k}(1).valeur = k;
end
assert(isequal([cases{1}.valeur, cases{2}.valeur, cases{3}.valeur], [1 2 3]));
% Et dans un tableau de structures.
tableau = repmat(modele, 1, 3);
for k = 1:3
    tableau(k).valeur = k * k;
end
assert(isequal([tableau.valeur], [1 4 9]));
% Une structure rangee dans un champ d'une autre est aussi une copie.
englobante.a = modele;
englobante.b = englobante.a;
englobante.a.valeur = 5;
assert(englobante.b.valeur == 0);


% EMPTY : un tableau vide a une classe et des dimensions.
assert(isempty(empty()));
assert(isa(empty(), 'double'));
assert(isequal(size(empty()), [0 0]));
assert(isequal(size(empty('double', 0, 3)), [0 3]));
assert(isa(empty('single', 0, 3), 'single'));
assert(isa(empty('cell', 2, 0), 'cell'));
assert(isequal(size(empty('cell', 2, 0)), [2 0]));
assert(isa(empty('char'), 'char'));
assert(isa(empty('logical'), 'logical'));
nomDeClasse = 'int16';
assert(isa(empty(nomDeClasse), 'int16'));
% La forme MATLAB, methode statique de la classe, marche aussi.
assert(isequal(size(double.empty), [0 0]));
assert(isequal(size(double.empty(0, 3)), [0 3]));
refuse = false;
try
    empty('double', 2, 3);
catch
    refuse = true;
end
assert(refuse);
disp('empty : ok');


% FILLMISSING : combler, et savoir ce qu'on a comble.
assert(isequal(fillmissing([1 NaN 3], 'linear'), [1 2 3]));
assert(isequal(fillmissing([1 NaN NaN 4], 'linear'), [1 2 3 4]));
assert(isequal(fillmissing([1 NaN 3], 'constant', 0), [1 0 3]));
% L'orientation est preservee.
assert(isrow(fillmissing([1 NaN 3], 'constant', 0)));
assert(iscolumn(fillmissing([1; NaN; 3], 'constant', 0)));
% Les bouts n'ont pas de voisin des deux cotes : par defaut (« extrap »)
% la methode elle-meme les comble, comme dans MATLAB. « previous » n'a
% rien a mettre avant la premiere valeur, « next » apres la derniere.
rienAvant = fillmissing([NaN 2 3], 'previous');
assert(isnan(rienAvant(1)) && isequal(rienAvant(2:3), [2 3]));
assert(isequal(fillmissing([1 NaN NaN], 'previous'), [1 1 1]));
rienApres = fillmissing([1 2 NaN], 'next');
assert(isnan(rienApres(3)) && isequal(rienApres(1:2), [1 2]));
assert(isequal(fillmissing([NaN NaN 3], 'next'), [3 3 3]));
assert(isequal(fillmissing([NaN 2 NaN], 'nearest'), [2 2 2]));
% « linear » extrapole lineairement, aux deux bouts.
assert(isequal(fillmissing([NaN 2 3 NaN], 'linear'), [1 2 3 4]));
% Les bouts peuvent suivre une autre methode, ou rester.
assert(isequal(fillmissing([NaN 2 3], 'previous', 'EndValues', 'nearest'), [2 2 3]));
lineaireBouts = fillmissing([NaN 2 3 NaN], 'linear', 'EndValues', 'previous');
assert(isnan(lineaireBouts(1)) && isequal(lineaireBouts(2:4), [2 3 3]));
manquantEnBout = fillmissing([NaN 2 3], 'linear', 'EndValues', 'none');
assert(isnan(manquantEnBout(1)));
assert(isequal(fillmissing([NaN 2 3], 'previous', 'EndValues', 0), [0 2 3]));
% Seules les positions effectivement comblees sont marquees.
[~, combleesBout] = fillmissing([NaN 2 NaN], 'previous');
assert(isequal(combleesBout, [false false true]));
% Les positions comblees sont rendues.
[rempli, ou] = fillmissing([1 NaN 3], 'linear');
assert(isequal(ou, [false true false]));
assert(isequal(rempli, [1 2 3]));
% Une matrice se comble colonne par colonne.
combleeMatrice = fillmissing([1 NaN; NaN 4; 3 6], 'linear');
assert(isequal(combleeMatrice, [1 2; 2 4; 3 6]));
% Les methodes mobiles moyennent le voisinage.
assert(isequal(fillmissing([1 NaN 3 NaN 5], 'movmean', 3), [1 2 3 4 5]));
% Rien a combler : le tableau ressort intact.
assert(isequal(fillmissing([1 2 3], 'linear'), [1 2 3]));
% Une methode inconnue est refusee.
refuseComble = false;
try
    fillmissing([1 NaN 3], 'inconnue');
catch
    refuseComble = true;
end
assert(refuseComble);
disp('fillmissing : ok');

% NORMALIZE : colonne par colonne, et toutes les methodes de MATLAB.
procheN = @(a, b) isequal(size(a), size(b)) && all(abs(a(:) - b(:)) < 1e-12 | ...
                                                 (isnan(a(:)) & isnan(b(:))));
assert(procheN(normalize([1 2 3]), [-1 0 1]));
assert(procheN(normalize([1; 2; 3]), [-1; 0; 1]));
% Une matrice : chaque colonne a sa moyenne et son ecart type.
normeMatrice = normalize([1 10; 2 20; 3 30]);
assert(procheN(normeMatrice, [-1 -1; 0 0; 1 1]));
% Le long de la dimension demandee.
assert(procheN(normalize([1 2 3; 10 20 30], 2), [-1 0 1; -1 0 1]));
% Les methodes.
assert(procheN(normalize([1 2 3], 'range'), [0 0.5 1]));
assert(procheN(normalize([1 2 3], 'range', [-1 1]), [-1 0 1]));
assert(procheN(normalize([3 4], 'norm'), [0.6 0.8]));
assert(procheN(normalize([3 -4], 'norm', 1), [3 -4] / 7));
assert(procheN(normalize([3 -4], 'norm', Inf), [0.75 -1]));
assert(procheN(normalize([2 4 6], 'center'), [-2 0 2]));
assert(procheN(normalize([1 2 10], 'center', 'median'), [-1 0 8]));
assert(procheN(normalize([2 4 6], 'center', 1), [1 3 5]));
assert(procheN(normalize([2 4 6], 'scale'), [1 2 3]));
assert(procheN(normalize([2 4 8], 'scale', 'first'), [1 2 4]));
assert(procheN(normalize([1 2 3 100], 'scale', 'mad'), [1 2 3 100]));
assert(procheN(normalize([2 4 6], 'scale', 2), [1 2 3]));
assert(procheN(normalize([1 2 3 100], 'zscore', 'robust'), [-1.5 -0.5 0.5 97.5]));
assert(procheN(normalize(1:8, 'medianiqr'), ((1:8) - 4.5) / 4));
assert(procheN(normalize([2 4 6], 'center', 'median', 'scale', 2), [-1 0 1]));
% N = (A - C) ./ S, avec C et S reduits le long de la dimension.
donneesN = [1 5; 2 7; 6 9];
[nN, cN, sN] = normalize(donneesN);
assert(isequal(size(cN), [1 2]) && isequal(size(sN), [1 2]));
assert(procheN((donneesN - cN) ./ sN, nN));
assert(procheN(cN, mean(donneesN)) && procheN(sN, std(donneesN)));
[~, cR, sR] = normalize([2 4 6], 'range', [0 2]);
assert(procheN(([2 4 6] - cR) ./ sR, [0 1 2]));
% Les NaN sont laisses de cote et restent NaN.
assert(procheN(normalize([1 NaN 3]), [-1 NaN 1] / sqrt(2)));
% Une colonne constante devient nulle plutot que NaN.
assert(isequal(normalize([5 5 5]), [0 0 0]));
assert(isequal(normalize([5 5 5], 'range', [2 3]), [2 2 2]));
% Un tableau a trois dimensions garde sa forme.
cubeN = reshape(1:24, 2, 3, 4);
cubeNormalise = normalize(cubeN, 3);
assert(isequal(size(cubeNormalise), [2 3 4]));
% Chaque vecteur le long de la troisieme dimension est traite seul.
assert(procheN(squeeze(cubeNormalise(2, 3, :)), normalize(squeeze(cubeN(2, 3, :)))));
% Les combinaisons interdites et les methodes inconnues sont refusees.
refusN = {};
for essai = {{'range', 'scale'}, {'norm', 'center'}, {'bidule'}}
    try
        normalize([1 2 3], essai{1}{:});
    catch err
        refusN{end + 1} = err.identifier;   %#ok<SAGROW>
    end
end
assert(isequal(refusN, {'MATLAB:normalize:InvalidMethodCombination', ...
                        'MATLAB:normalize:InvalidMethodCombination', ...
                        'MATLAB:normalize:InvalidMethod'}));
disp('normalize : ok');


% ISOUTLIER et compagnie : reperer, remplacer, retirer.
assert(isequal(isoutlier([1 2 3 4 100]), [false false false false true]));
% Le critere par defaut emploie la mediane, non la moyenne : une seule
% valeur tres eloignee deplace la moyenne et l'ecart type au point de se
% cacher elle-meme.
assert(~any(isoutlier([1 2 3 4 100], 'mean')), ...
       'la moyenne se laisse masquer par l''aberrante elle-meme');
assert(isequal(isoutlier([1 2 3 4 100], 'quartiles'), [false false false false true]));
% Les seuils et le centre sont rendus.
[~, seuilBas, seuilHaut, centreAberrantes] = isoutlier([1 2 3 4 100]);
assert(centreAberrantes == 3, 'le centre est la mediane');
assert(seuilBas < 1 && seuilHaut > 4 && seuilHaut < 100);
% Le facteur se regle.
assert(sum(isoutlier([1 2 3 4 100], 'median', 'ThresholdFactor', 100)) == 0);
% Une matrice est traitee colonne par colonne.
assert(isequal(isoutlier([1 2; 3 4; 100 5]), [false false; false false; true false]));
% FILLOUTLIERS garde la longueur, RMOUTLIERS la reduit.
assert(isequal(filloutliers([1 2 3 100 5], 'linear'), [1 2 3 4 5]));
assert(isequal(filloutliers([1 2 3 100 5], 'center'), [1 2 3 3 5]));
seuille = filloutliers([1 2 3 100 5], 'clip');
assert(seuille(4) < 100 && seuille(4) > 5, 'clip ramene au seuil');
assert(isequal(rmoutliers([1 2 3 100 5]), [1 2 3 5]));
assert(isequal(rmoutliers([1 2; 3 4; 100 5]), [1 2; 3 4]));
% Les manquantes ne sont pas des aberrantes : deux notions distinctes.
assert(~any(isoutlier([1 2 NaN 4])));
% Le test de Grubbs retire une valeur a la fois.
assert(isequal(find(isoutlier([1 2 3 4 5 6 7 8 9 100], 'grubbs')), 10));
disp('valeurs aberrantes : ok');

% JOIN et STRINGS.
assert(strcmp(join(["a" "b" "c"]), "a b c"));
assert(strcmp(join(["a"; "b"], "-"), "a-b"));
% Une matrice donne une chaine par ligne.
parLignes = join(["x" "y"; "z" "w"], ", ");
assert(numel(parLignes) == 2);
assert(strcmp(parLignes(1), "x, y") && strcmp(parLignes(2), "z, w"));
% JOIN est l'inverse de SPLIT.
assert(isequal(split(join(["a" "b" "c"], "-"), "-")', ["a" "b" "c"]));
% Un separateur par intervalle est accepte.
assert(strcmp(join(["a" "b" "c"], ["-" "+"]), "a-b+c"));
% Une cellule ressort en cellule.
enCellule = join({'p', 'q'}, '+');
assert(iscell(enCellule) && strcmp(enCellule{1}, 'p+q'));
% STRINGS preallouee des chaines vides, non des manquantes.
prealloue = strings(1, 3);
assert(isequal(size(prealloue), [1 3]));
assert(isequal(strlength(prealloue), [0 0 0]));
assert(~any(ismissing(prealloue)));
assert(isequal(size(strings(2)), [2 2]));
assert(isequal(size(strings()), [1 1]));
% dir comme MATLAB : « . » et « .. » en tete d'un dossier (l'idiome
% d(3:end) en depend), plusieurs etoiles, « ** » recursif (il rendait une
% liste vide), et les champs date et datenum.
racineDir = tempname();
mkdir(fullfile(racineDir, 'sous', 'profond'));
for nomDir = {'a_1_x.csv', 'a_2_y.csv', 'b.txt', 'sous/c_3_z.csv', 'sous/profond/d_4_w.csv'}
    f = fopen(fullfile(racineDir, nomDir{1}), 'w'); fprintf(f, '1'); fclose(f);
end
listeDir = dir(racineDir);
assert(isequal({listeDir(1:2).name}, {'.', '..'}) && numel(listeDir) == 6);
assert(all(isfield(listeDir, {'name', 'folder', 'date', 'bytes', 'isdir', 'datenum'})));
assert(abs(listeDir(3).datenum - now) < 1);
etoiles = dir(fullfile(racineDir, 'a_*_*.csv'));
assert(isequal({etoiles.name}, {'a_1_x.csv', 'a_2_y.csv'}));
recursif = dir(fullfile(racineDir, '**', '*.csv'));
assert(isequal({recursif.name}, {'a_1_x.csv', 'a_2_y.csv', 'c_3_z.csv', 'd_4_w.csv'}));
assert(endsWith(recursif(4).folder, fullfile('sous', 'profond')));
assert(numel(dir(fullfile(racineDir, '*.m'))) == 0);
rmdir(racineDir, 's');
% Copie sur ecriture : b = a, un argument, une cellule ou un champ ne
% recopient rien tant qu'on n'ecrit pas, et seul ce qu'on modifie se
% detache. La semantique par valeur reste entiere.
tableauCow = 1:5; copieCow = tableauCow; copieCow(2) = 0;
assert(isequal(tableauCow, 1:5) && copieCow(2) == 0);
complexeCow = [1 2 3] + 1i; autreCow = complexeCow; autreCow(2) = 5;
assert(imag(complexeCow(2)) == 1 && imag(autreCow(2)) == 0);
celluleCow = {tableauCow}; celluleCow{1}(1) = 9; assert(tableauCow(1) == 1);
structureCow.f = tableauCow; structureCow.f(1) = 9; assert(tableauCow(1) == 1);
grandCow = zeros(2e6, 1);
tic;
for k = 1:200
    lireCow = numel(grandCow(1:2)); %#ok<NASGU>
    lireCow = premierCow(grandCow); %#ok<NASGU>
end
assert(toc < 0.5, 'passer un grand tableau a une fonction ne doit pas le recopier');
clear grandCow
% char d'une chaine vide est un tableau de caracteres vide, non un double
% vide : ischar(char("")) etait faux.
assert(ischar(char("")) && isequal(size(char("")), [0 0]));
assert(ischar(char({'', ''})) && isequal(size(char({'', ''})), [2 0]));
disp('join et strings : ok');

% DISCRETIZE en categorielle : l'ordre est celui des bornes, non
% l'alphabet, et FINDGROUPS le respecte.
tranchesEssai = discretize([1 5 9 2], [0 3 6 12], 'categorical', ...
                           {'bas', 'moyen', 'haut'});
assert(isequal(cellstr(categories(tranchesEssai))', {'bas', 'moyen', 'haut'}));
assert(tranchesEssai(1) < tranchesEssai(2), 'les tranches sont ordonnees');
[groupesEssai, nomsEssai] = findgroups(tranchesEssai);
assert(isequal(cellstr(nomsEssai), {'bas', 'moyen', 'haut'}));
assert(isequal(groupesEssai, [1 2 3 1]));
% Sur une catégorielle non ordonnee, l'ordre reste celui des categories.
libre = categorical({'zeta', 'alpha', 'zeta'}, {'zeta', 'alpha'});
[gLibre, nLibre] = findgroups(libre);
assert(isequal(cellstr(nLibre), {'zeta', 'alpha'}));
assert(isequal(gLibre, [1 2 1]));
disp('ordre des categories : ok');

%% ------------------------------------------------ les validateurs
% Un validateur ne rend rien : il se tait quand tout va bien et leve une
% erreur sinon. C'est ce contrat qu'on verifie des deux cotes.
% La parenthèse des paramètres d'une fonction anonyme n'est pas une valeur :
% l'apostrophe qui la suit ouvre un texte.
f = @() 'abc';
assert(isequal(f(), 'abc'));
f = @(x) 'a':x;
assert(isequal(f('c'), 'abc'));
f = @(x) [x' 'b'];
assert(isequal(f('a'), 'ab'));

passants = {@() mustBeNumeric(3), @() mustBeNumericOrLogical(true), ...
            @() mustBeReal(3), @() mustBeFinite([1 2]), ...
            @() mustBeNonNan([1 Inf]), @() mustBeNonempty(1), ...
            @() mustBePositive(3), @() mustBeNonnegative(0), ...
            @() mustBeNegative(-3), @() mustBeNonpositive(0), ...
            @() mustBeNonzero(3), @() mustBeInteger(3), ...
            @() mustBeInteger(int8(5)), @() mustBeMember('a', {'a', 'b'}), ...
            @() mustBeGreaterThan(3, 1), @() mustBeLessThan(0, 1), ...
            @() mustBeGreaterThanOrEqual(1, 1), @() mustBeLessThanOrEqual(1, 1), ...
            @() mustBeText('abc'), @() mustBeTextScalar(''), ...
            @() mustBeNonzeroLengthText('a'), @() mustBeVector(5), ...
            @() mustBeScalarOrEmpty([]), @() mustBeA(3, 'double'), ...
            @() mustBeInRange(0.5, 0, 1)};
for k = 1:numel(passants)
    passants{k}();      % aucun ne doit lever
end

refuses = {@() mustBeNumeric('a'), @() mustBeReal(1i), @() mustBeFinite(Inf), ...
           @() mustBeNonNan(NaN), @() mustBeNonempty([]), ...
           @() mustBePositive(-1), @() mustBeNonnegative(-1), ...
           @() mustBeNegative(1), @() mustBeNonpositive(1), ...
           @() mustBeNonzero(0), @() mustBeInteger(1.5), ...
           @() mustBeMember('x', {'a'}), @() mustBeGreaterThan(0, 1), ...
           @() mustBeLessThan(2, 1), @() mustBeGreaterThanOrEqual(0, 1), ...
           @() mustBeLessThanOrEqual(2, 1), @() mustBeText(3), ...
           @() mustBeTextScalar({'a'}), @() mustBeNonzeroLengthText(''), ...
           @() mustBeVector(magic(3)), @() mustBeScalarOrEmpty([1 2]), ...
           @() mustBeA(3, 'int8'), @() mustBeInRange(2, 0, 1)};
for k = 1:numel(refuses)
    leve = false;
    try
        refuses{k}();
    catch
        leve = true;
    end
    assert(leve, sprintf('le validateur %d aurait du refuser', k));
end

% Un logique n'est pas numerique, mais MUSTBENUMERICORLOGICAL l'accepte :
% c'est toute la raison d'etre de la seconde.
leve = false;
try
    mustBeNumeric(true);
catch
    leve = true;
end
assert(leve);
mustBeNumericOrLogical(true);

% Le controle porte sur tous les elements : un seul intrus suffit.
mustBePositive([1 2 3]);
leve = false;
try
    mustBePositive([1 -2 3]);
catch
    leve = true;
end
assert(leve, 'un seul element negatif fait echouer tout le tableau');

% MUSTBEINRANGE : les bornes ouvertes ne sont pas un detail — une
% probabilite vit dans [0,1] ferme, un pas d'apprentissage dans ]0,1[.
mustBeInRange(0, 0, 1);
leve = false;
try
    mustBeInRange(0, 0, 1, 'exclusive');
catch
    leve = true;
end
assert(leve);

% MUSTBEA suit l'heritage, la ou une comparaison de CLASS ne le ferait pas.
mustBeA(int8(3), {'int8', 'int16'});
mustBeA('abc', 'char');

%% --------------------------------------------------------- ONCLEANUP
% La promesse d'ONCLEANUP est « quoi qu'il arrive, ceci sera fait ».
% Chacune des trois facons de quitter une fonction doit donc declencher
% le nettoyage : le retour normal, le « return » anticipe, et l'erreur.
global traceNettoyage
traceNettoyage = {};
nettoyageRetourNormal();
assert(isequal(traceNettoyage, {'travail', 'nettoye'}));

traceNettoyage = {};
erreurVue = false;
try
    nettoyageAvecErreur();
catch
    erreurVue = true;
end
assert(erreurVue);
assert(isequal(traceNettoyage, {'travail', 'nettoye'}));

traceNettoyage = {};
nettoyageRetourAnticipe();
assert(isequal(traceNettoyage, {'travail', 'nettoye'}));

% Plusieurs taches se defont dans l'ordre inverse : la derniere posee est
% la premiere executee, comme une pile.
traceNettoyage = {};
nettoyagePlusieurs();
assert(isequal(traceNettoyage, {'travail', 'second', 'premier'}));

% Une tache qui echoue n'empeche pas les autres : sinon la premiere qui
% rate laisserait tout le reste en plan, ce qu'ONCLEANUP existe justement
% pour eviter.
traceNettoyage = {};
try
    nettoyageQuiEchoue();
catch
end
assert(isequal(traceNettoyage, {'travail', 'avant', 'apres'}));

% Les portees imbriquees se nettoient de l'interieur vers l'exterieur.
traceNettoyage = {};
nettoyageImbrique();
assert(isequal(traceNettoyage, ...
               {'dans interne', 'interne', 'apres interne', 'exterieur'}));

% L'objet rendu se range dans une variable et dit ce qu'il est.
assert(strcmp(class(onCleanup(@() 1)), 'onCleanup'));
% Ce qui n'est pas une poignee est refuse.
refusNettoyage = false;
try
    onCleanup(42);
catch
    refusNettoyage = true;
end
assert(refusNettoyage);
% « whenever the object is destroyed (e.g., by clearing the object variable) »
% (page Clean Up When Functions Complete).
assert(strcmp(strtrim(evalc('cVie = onCleanup(@() disp(''fini'')); clear cVie')), 'fini'));
assert(strcmp(strtrim(evalc('cVie = onCleanup(@() disp(''fini'')); cVie = 1;')), 'fini'));
% Une copie retient la tache, et la boite qui porte l'objet aussi.
assert(isempty(evalc('cVie = onCleanup(@() disp(''fini'')); dVie = {cVie}; clear cVie')));
assert(strcmp(strtrim(evalc('dVie = {};')), 'fini'));
% « If the object is passed outside the function » : c'est a qui le recoit.
assert(isempty(evalc('cVie = rendNettoyage();')));
assert(strcmp(strtrim(evalc('clear cVie')), 'fini'));
% Range dans une cellule, une fonction imbriquee rendue : a la sortie aussi.
assert(strcmp(strtrim(evalc('fVie = nettoyageEtImbriquee(3);')), 'fini') && fVie() == 3);
% Un appel qui evalue dans la base ne la nettoie pas.
cVie = onCleanup(@() disp('trop tot'));
assert(isempty(evalc('evalin(''base'', ''1;''); max(3, 4);')));
clear dVie
evalc('clear cVie');
disp('onCleanup : ok');

% « The colon is equivalent to using 1:end for that dimension » : x(:) = v
% remplit un tableau vide sans l'agrandir, et 0 x 3 reste 0 x 3.
x = zeros(0, 3);
x(:) = 5;
assert(isequal(size(x), [0 3]), 'x(:) = v garde la forme d''un tableau vide');
x = zeros(1, 0);
try
    x(:) = [1 2 3];
    error('essai:rien', 'aucune erreur');
catch err
    assert(~strcmp(err.identifier, 'essai:rien') && isequal(size(x), [1 0]), ...
           'trois valeurs ne tiennent pas dans un tableau vide');
end
c = cell(1, 0);
c(:) = {4};
assert(isequal(size(c), [1 0]));
x = [];
x(:) = [1 2 3];
assert(isequal(x, [1 2 3]), 'une matrice nulle prend la taille de la valeur');
disp('x(:) = v sur un vide : ok');


%% ------------------------- une poignee appelee en instruction
% « f() » en instruction ne demande aucune sortie, comme un appel de
% fonction nommée : une fonction anonyme dont le corps est une affectation
% évaluée ailleurs la fait, au lieu d'en chercher la valeur.
assignin('base', 'compteurPoignee', 0);
incrementer = @() evalin('base', 'compteurPoignee = compteurPoignee + 1;');
incrementer();
rappels.fin = @() evalin('base', 'compteurPoignee = compteurPoignee + 10;');
rappels.fin();
assert(evalin('base', 'compteurPoignee') == 11, 'une poignee appelee sans sortie');
double2 = @(x) 2 * x;
double2(4);
assert(ans == 8, 'une poignee qui rend une valeur la pose dans ans'); %#ok<NOANS>
refusValeur = '';
try
    valeurAbsente = incrementer(); %#ok<NASGU>
catch err
    refusValeur = err.identifier;
end
assert(~isempty(refusValeur), 'demander une valeur a une poignee qui n''en rend pas');
evalin('base', 'clear compteurPoignee');
clear incrementer rappels double2
disp('poignee en instruction : ok');


%% ------------------- struct([]), getfield et setfield emboites, orderfields
% « struct([]) » est le tableau de structures vide d'où l'on part ;
% getfield et setfield descendent de champ en champ, une cellule portant
% les indices d'un niveau ; orderfields range les champs dans l'ordre
% qu'on lui donne, et rend la permutation.
vide = struct([]);
assert(isstruct(vide) && isempty(vide) && isequal(size(vide), [0 0]) && ...
       isempty(fieldnames(vide)), 'struct([]) : vide, sans champ');
vide(1).a = 3;
assert(isequal(size(vide), [1 1]) && vide.a == 3, 'on y ajoute un element');
deja = struct('x', 1);
assert(isequal(struct(deja), deja), 'struct d''une structure la rend');
refusStruct = '';
try
    struct(5);
catch err
    refusStruct = err.identifier;
end
assert(strcmp(refusStruct, 'MATLAB:invalidConversion'), 'struct(5) est refuse');
s = struct('a', struct('b', [10 20 30]));
assert(getfield(s, 'a', 'b', {2}) == 20, 'getfield descend et indexe');
assert(isequal(getfield(s, 'a'), struct('b', [10 20 30])), 'getfield d''un seul niveau');
lot = struct('v', {1, 2, 3});
assert(getfield(lot, {3}, 'v') == 3, 'getfield d''un element d''un tableau');
s = setfield(s, 'a', 'b', {2}, 99);
assert(isequal(s.a.b, [10 99 30]), 'setfield descend, indexe et repose');
s = setfield(s, 'c', 'd', 'profond');
assert(strcmp(s.c.d, 'profond'), 'setfield cree les niveaux qui manquent');
lot = setfield(lot, {2}, 'v', 20);
assert(isequal([lot.v], [1 20 3]), 'setfield d''un element d''un tableau');
desordre = struct('b', 2, 'c', 3, 'a', 1);
[range, permutation] = orderfields(desordre);
assert(isequal(fieldnames(range), {'a'; 'b'; 'c'}) && isequal(permutation, [3; 1; 2]), ...
       'orderfields : l''ordre alphabetique, et la permutation');
assert(isequal(fieldnames(orderfields(desordre, {'c', 'a', 'b'})), {'c'; 'a'; 'b'}), ...
       'orderfields selon une liste de noms');
assert(isequal(fieldnames(orderfields(desordre, [2 3 1])), {'c'; 'a'; 'b'}), ...
       'orderfields selon une permutation');
assert(isequal(fieldnames(orderfields(desordre, struct('c', 0, 'b', 0, 'a', 0))), ...
               {'c'; 'b'; 'a'}), 'orderfields selon une autre structure');
refusOrdre = '';
try
    orderfields(desordre, {'a', 'b'});
catch err
    refusOrdre = err.identifier;
end
assert(strcmp(refusOrdre, 'MATLAB:orderfields:InvalidFieldNames'), ...
       'un ordre qui oublie un champ est refuse');
clear vide deja s lot desordre range permutation
disp('struct, getfield, setfield et orderfields : ok');


%% ------------------------------------ ecrire et lire sans recopier
% « x(i) = v » s'ecrit dans la variable meme : le resultat est celui du
% chemin general, et une copie prise avant ne bouge pas.
x = zeros(1, 5);
copie = x;
x(3) = 7;
assert(isequal(x, [0 0 7 0 0]) && isequal(copie, zeros(1, 5)), 'la copie ne suit pas');
x(end + 1) = 9;
assert(isequal(size(x), [1 6]) && x(6) == 9, 'une ligne grandit en ligne');
colonne = zeros(3, 1);
colonne(5) = 1;
assert(isequal(size(colonne), [5 1]), 'une colonne grandit en colonne');
scalaire = 4;
scalaire(3) = 1;
assert(isequal(scalaire, [4 0 1]), 'un scalaire grandit en ligne');
M = magic(3);
M(2, :) = [1 2 3];
M(:, 1) = 0;
assert(isequal(M, [0 1 6; 0 2 3; 0 9 2]), 'lignes et colonnes');
entiers = int8([1 2 3]);
entiers(2) = 5;
assert(isa(entiers, 'int8') && isequal(entiers, int8([1 5 3])));
mot = 'abc';
mot(5) = 'e';
assert(double(mot(4)) == 0 && mot(5) == 'e', 'un texte grandit avec des nuls');
logiques = true(1, 3);
logiques(2) = false;
assert(islogical(logiques) && isequal(logiques, [true false true]));
reel = [1 2 3];
reel(2) = 1i;
assert(~isreal(reel) && reel(2) == 1i, 'un complexe rend le tableau complexe');
cellules = {1, 2};
autre = cellules;
cellules{2} = 'deux';
assert(strcmp(cellules{2}, 'deux') && autre{2} == 2, ...
       'une cellule s''ecrit sans toucher a sa copie');
cellules{4} = 4;
assert(numel(cellules) == 4 && isempty(cellules{3}));
enregistrement = struct('v', zeros(1, 3));
copieStructure = enregistrement;
enregistrement.v(2) = 5;
assert(isequal(enregistrement.v, [0 5 0]) && isequal(copieStructure.v, [0 0 0]), ...
       'un champ s''ecrit sans toucher a la copie de la structure');
enregistrement.v(end + 1) = 1;
assert(numel(enregistrement.v) == 4);
% Un indice qui lit la variable la lit intacte.
x = [10 20 30];
x(x(1) / 10) = x(3);
assert(isequal(x, [30 20 30]));
% Une ecriture refusee laisse la variable telle quelle.
x = [1 2 3];
try
    x([1 2]) = [4 5 6];
catch
end
assert(isequal(x, [1 2 3]), 'une ecriture refusee ne change rien');
try
    x(0) = 1;
catch
end
assert(isequal(x, [1 2 3]));
% Et le cout ne depend plus de la taille : remplir cent mille cases prend
% le temps de cent mille ecritures, non celui de cent mille copies.
grand = zeros(1, 100000);
debut = tic;
for k = 1:100000
    grand(k) = k;
end
assert(toc(debut) < 20 && grand(end) == 100000, 'remplir un tableau est lineaire');
debut = tic;
somme = 0;
for k = 1:100000
    somme = somme + grand(k);
end
assert(toc(debut) < 20 && somme == 5000050000, 'le lire aussi');
% toc(t) mesure depuis le tic qui a rendu t : un tic lance entre-temps
% (sim en lance un) ne remet pas son chronometre a zero.
debut = tic;
pause(0.2);
tic;
assert(toc(debut) >= 0.15 && toc < 0.15, 'toc(t) suit son propre tic');
try
    toc('x');
    assert(false, 'toc refuse ce que tic n''a pas rendu');
catch erreur
    assert(strcmp(erreur.identifier, 'MATLAB:toc:invalidInput'));
end
% x(1:0) garde l'orientation de x, comme dans MATLAB : une colonne donne
% 0 x 1, et se concatene a une colonne.
assert(isequal(size(colonne(1:0)), [0 1]) && isequal(size(x(1:0)), [1 0]));
assert(size([5; colonne(1:0)], 1) == 1);
% Un vide 1 x 0 indexé par un masque 1 x 0 reste 1 x 0, et se
% concatène en ligne ; un vide 0 x 1 reste 0 x 1.
videLigne = cell(1, 0);
assert(isequal(size(videLigne(true(1, 0))), [1 0]) && ...
       isequal(size(subsref(zeros(0, 1), substruct('()', {false(0, 1)}))), [0 1]));
assert(isequal([{'a', 'b'}, videLigne(true(1, 0))], {'a', 'b'}));
% Un deux-points sur une dimension vide : une source non scalaire en
% donne la taille, un scalaire non — sauf sur la matrice nulle 0 x 0.
sansLigne = zeros(0, 4);
sansLigne(:, 8) = 0;
assert(isequal(size(sansLigne), [0 8]), 'x(:,8) = 0 garde les zero lignes');
nulle = [];
nulle(:, 1) = 5;
assert(isequal(nulle, 5), 'sur [], x(:,1) = 5 fait 5');
deuxLignes = zeros(0, 3);
deuxLignes(:, 1) = [1; 2];
assert(isequal(deuxLignes, [1 0 0; 2 0 0]), 'une colonne donne ses lignes');
% Un scalaire n'a pas d'orientation : indexé, il prend la forme de
% l'indice — « a(ones(3,1)) » est une colonne, la vieille astuce de Tony.
scalaire = 7;
assert(isequal(scalaire(ones(3, 1)), [7; 7; 7]) && isequal(scalaire([1 1]), [7 7]));
assert(isequal(size(scalaire(zeros(0, 1))), [0 1]) && isequal(size(scalaire(zeros(1, 0))), [1 0]));

% LASTWARN rend le dernier avertissement, meme eteint : on le tait, on ne
% l'oublie pas.
lastwarn('');
warning('essai:un', 'premier %d', 1);
[texteAvert, idAvert] = lastwarn();
assert(strcmp(texteAvert, 'premier 1') && strcmp(idAvert, 'essai:un'));
etatAvert = warning('off', 'essai:deux');
warning('essai:deux', 'tu');
[texteAvert, idAvert] = lastwarn();
assert(strcmp(texteAvert, 'tu') && strcmp(idAvert, 'essai:deux'), ...
       'un avertissement eteint est range');
warning(etatAvert);
lastwarn('pose', 'essai:pose');
assert(strcmp(lastwarn(), 'pose'));

% CLEAR F décharge la fonction F : ses variables persistantes repartent de
% zéro. FUNC2STR d'une poignée nommée rend le nom seul, que CLEAR comprend.
dossierPersistant = tempname();
mkdir(dossierPersistant);
f = fopen(fullfile(dossierPersistant, 'compteurPersistant.m'), 'w');
fprintf(f, ['function y = compteurPersistant()\npersistent n\nif isempty(n)\n' ...
            '    n = 0;\nend\nn = n + 1;\ny = n;\n']);
fclose(f);
addpath(dossierPersistant);
compteurPersistant();
assert(compteurPersistant() == 2, 'la persistante garde sa valeur');
clear compteurPersistant
assert(compteurPersistant() == 1, 'clear f la remet a zero');
poigneeCompteur = str2func('compteurPersistant');
poigneeCompteur();
clear(func2str(poigneeCompteur));
assert(poigneeCompteur() == 1, 'clear(func2str(h)) aussi');
rmpath(dossierPersistant);
% Un dossier ajouté par un chemin relatif se range en absolu : un rehash
% fait depuis un autre dossier ne perd pas ses fonctions.
ancienRelatif = pwd();
cd(fileparts(dossierPersistant));
[~, feuilleRelative] = fileparts(dossierPersistant);
addpath(feuilleRelative);
cd(tempdir());
dossierAilleurs = tempname();
mkdir(dossierAilleurs);
cd(dossierAilleurs);
rehash;
cd(ancienRelatif);
rmdir(dossierAilleurs, 's');
assert(exist('compteurPersistant', 'file') == 2, 'le dossier relatif reste sur le chemin');
% Le chemin absolu est celui que rend pwd : sous macOS, le dossier
% temporaire passe par un lien symbolique (/var -> /private/var).
cd(dossierPersistant);
dossierAbsolu = pwd();
cd(ancienRelatif);
% (Les chemins vont en arguments : dans le message lui-même, les « \t »
% d'un chemin Windows deviendraient des tabulations.)
assert(any(strcmp(strsplit(path, pathsep), dossierAbsolu)), ...
       'et il y est en absolu : %s attendu, chemin %s', dossierAbsolu, ...
       strjoin(strsplit(path, pathsep), ' ; '));
rmpath(dossierAbsolu);
assert(~any(strcmp(strsplit(path, pathsep), dossierAbsolu)), 'rmpath le retire');

% Les fonctions d'un fichier vivent ensemble : une poignée vers l'une
% d'elles garde le fichier entier, même quand le cache du chemin l'a
% oublié ; et un fichier oublié de tous se libère — rehash ne fait plus
% grossir la mémoire.
dossierVie = tempname();
mkdir(dossierVie);
fichierVie = fopen(fullfile(dossierVie, 'vieFichierEssai.m'), 'w');
fprintf(fichierVie, ['function h = vieFichierEssai()\nh = @locale;\nend\n' ...
                     'function y = locale(x)\ny = aideLocale(x) + 1;\nend\n' ...
                     'function y = aideLocale(x)\ny = 2 * x;\nend\n']);
fclose(fichierVie);
addpath(dossierVie);
poigneeVie = vieFichierEssai();
rehash();
rmpath(dossierVie);
assert(poigneeVie(3) == 7, 'une poignee vers une fonction locale garde son fichier en vie');
addpath(dossierVie);
if exist('/proc/self/status', 'file') == 2
    memoireVie = @() str2double(regexp(fileread('/proc/self/status'), ...
                                       'VmRSS:\s*(\d+)', 'tokens', 'once'));
    % Sous AddressSanitizer, la memoire liberee passe d'abord par une
    % quarantaine (256 Mo), qui grossit la memoire residente tant qu'elle
    % n'est pas pleine. Une fuite, elle, grossit a chaque bloc : il suffit
    % donc d'un bloc sur trente ou la memoire ne bouge presque pas. Une
    % chauffe qui s'arretait au premier petit bloc de 25 tours finissait
    % parfois avant la quarantaine, et la mesure qui suivait echouait.
    stable = false;
    for blocVie = 1:30
        avantVie = memoireVie();
        for kVie = 1:150
            rehash();
            poigneeVie = vieFichierEssai();
            strjoin({'a', 'b'}, '-');
        end
        if memoireVie() - avantVie < 20000
            stable = true;
            break;
        end
    end
    assert(stable, 'les arbres des fichiers que rehash fait relire se liberent');
    assert(poigneeVie(1) == 3);
end
rmpath(dossierVie);
rmdir(dossierVie, 's');
disp('vie des fichiers : ok')

% Un extrait d'un tableau complexe dont les parties imaginaires sont
% nulles est réel, comme dans MATLAB ; le tableau, lui, reste complexe, et
% le contenu d'une cellule ou d'un champ n'est pas un extrait.
z = [1 + 2i, 3, -4];
assert(~isreal(z) && isreal(z(2)) && ~isreal(z(1)) && isreal(z(2:3)) && ~isreal(z(1:2)));
assert(isequal(z(3), -4) && max(z(2:3)) == 3, 'un extrait reel se compare en reel');
w = complex(1, 0);
assert(~isreal(w) && isreal(w(1)) && ~isreal(w()), 'w() rend w tel quel');
M = complex(eye(2));
assert(isreal(M(:, 1)) && isreal(M(2, :)) && ~isreal(M));
C = {complex(2, 0)};
S.a = complex(2, 0);
assert(~isreal(C{1}) && ~isreal(S.a), 'une cellule, un champ gardent leur complexe');

% Deux fichiers qui ont chacun une sous-fonction « compteur » à variable
% persistante : chacune garde la sienne, et « clear f » vide aussi celles
% des sous-fonctions de f.m.
dossierPersistant = tempname();
mkdir(dossierPersistant);
for nomPersistant = {'persoUn', 'persoDeux'}
    fid = fopen(fullfile(dossierPersistant, [nomPersistant{1} '.m']), 'w');
    fprintf(fid, ['function n = %s()\nn = compteur();\nend\nfunction n = compteur()\n' ...
                  'persistent k\nif isempty(k), k = 0; end\nk = k + 1;\nn = k;\nend\n'], ...
            nomPersistant{1});
    fclose(fid);
end
addpath(dossierPersistant);
assert(isequal([persoUn() persoUn() persoDeux()], [1 2 1]), ...
       'chaque fichier garde les persistantes de ses sous-fonctions');
clear persoUn
assert(persoUn() == 1 && persoDeux() == 2, 'clear f vide les sous-fonctions de f.m');
rmpath(dossierPersistant);
rmdir(dossierPersistant, 's');

%% ------------------------------------------- l'affichage de MATLAB
% Les cellules, les structures, les objets et les tableaux d'une autre
% classe que double s'affichent comme dans la fenêtre de commande de
% MATLAB : un en-tête qui dit la forme et la classe, les cases d'une
% cellule entre accolades, les noms des champs calés à droite.
celluleAffichee = {1, 'deux'; [1 2 3], {2}};
texteAffiche = evalc('celluleAffichee');
assert(~isempty(strfind(texteAffiche, 'cell array')) && ...
       ~isempty(strfind(texteAffiche, sprintf('    {[    1]}    {''deux''  }\n'))) && ...
       isempty(strfind(texteAffiche, '[1,1]')), 'une cellule, comme MATLAB');
assert(strcmp(evalc('disp({''Carrot''; ''Egg''})'), ...
              sprintf('    {''Carrot''}\n    {''Egg''   }\n')), 'disp d''une cellule');
structureAffichee = struct('a', 1, 'beta', 'x');
assert(strcmp(evalc('structureAffichee'), ...
              sprintf('structureAffichee =\n\n  struct with fields:\n\n       a: 1\n    beta: ''x''\n\n')), ...
       'une structure : l''en-tete et les noms cales a droite');
logiqueAffiche = true;
assert(strcmp(evalc('logiqueAffiche'), sprintf('logiqueAffiche =\n\n  logical\n\n   1\n\n')), ...
       'un logique dit sa classe');
carteAffichee = containers.Map({'a', 'b'}, {1, 2});
texteAffiche = evalc('carteAffichee');
assert(~isempty(strfind(texteAffiche, 'Map with properties:')) && ...
       ~isempty(strfind(texteAffiche, '        Count: 2')) && ...
       isempty(strfind(texteAffiche, '__id')), 'une carte montre ses proprietes');
elementAffiche = Simulink.BusElement;
texteAffiche = evalc('elementAffiche');
assert(~isempty(strfind(texteAffiche, 'BusElement with properties:')) && ...
       ~isempty(strfind(texteAffiche, sprintf('              Name: ''a''\n'))), ...
       'un objet : « X with properties: », les proprietes alignees');

%% ------------------------------------ nom=valeur dans un appel (R2021a)
% « f(x, Nom=valeur) » est la forme que MATLAB donne depuis R2021a aux
% arguments nom-valeur : la fonction reçoit "Nom", valeur, le nom en
% chaîne, exactement comme si on l'avait écrit ainsi. Elle ne vaut que
% dans les parenthèses d'un appel, et seulement après tous les autres
% arguments.
recoit = @(varargin) varargin;
nv = recoit(1, Tol=1e-3, Methode="lin");
assert(numel(nv) == 5 && nv{1} == 1 && isstring(nv{2}) && nv{2} == "Tol" && ...
       nv{3} == 1e-3 && nv{4} == "Methode" && nv{5} == "lin", ...
       'nom=valeur : le nom en chaine, puis la valeur');
nv = recoit(Seul = 2 + 3);
assert(isequal(nv, {"Seul", 5}), 'des espaces autour du =, une expression en valeur');
nv = recoit(1, "Avant", 2, Apres=3);
assert(isequal(nv, {1, "Avant", 2, "Apres", 3}), 'apres des paires ecrites a la virgule');
nv = recoit(a == 1);
assert(isequal(nv, {false}), '« == » reste une comparaison');
assert(isequal(nomValeurLocal(3, Gain=2), 6) && isequal(nomValeurLocal(3), 3), ...
       'une fonction a varargin, en instruction comme en expression');
s1 = struct(a=1, b="deux");
assert(isequal(fieldnames(s1), {'a'; 'b'}) && s1.a == 1, 'struct, par nom=valeur');
nv = recoit(1, Imbrique=recoit(x=1));
assert(isequal(nv{3}, {"x", 1}), 'un appel imbrique');
% ce qui se refuse : un argument ordinaire apres un nom=valeur, et
% l'indexation d'une valeur
refusNV = {'recoit(Tol=1, 2)', 'MATLAB:parseError'; ...
           'recoit(Tol=1, "Gain", 2)', 'MATLAB:parseError'; ...
           'vecteurNV = [1 2 3]; vecteurNV(a=1)', 'MATLAB:index:nameValueSyntax'; ...
           'vecteurNV = [1 2 3]; vecteurNV(a=1) = 4;', 'MATLAB:index:nameValueSyntax'; ...
           'sNV.v = [1 2 3]; sNV.v(a=1)', 'MATLAB:index:nameValueSyntax'};
for q = 1:size(refusNV, 1)
    vuNV = '';
    try
        eval(refusNV{q, 1});
    catch err
        vuNV = err.identifier;
        if q == 1
            assert(~isempty(strfind(err.message, 'after all other inputs')), ...
                   'le message de MATLAB');
        end
    end
    assert(strcmp(vuNV, refusNV{q, 2}), sprintf('nom=valeur refuse %d : %s', q, vuNV));
end
disp('nom=valeur : ok');

%% ------------------------------------------- vides dans une concatenation
% Dès qu'un opérande a des éléments, MATLAB omet les vides, quelles que
% soient leurs dimensions ; s'ils sont tous vides, leurs tailles comptent.
assert(isequal([ones(2, 1); zeros(1, 0)], [1; 1]));
assert(isequal([zeros(0, 3), 5], 5));
assert(isequal(size([zeros(1, 0), zeros(1, 0)]), [1 0]));
assert(isequal(size([zeros(1, 0); zeros(2, 0)]), [3 0]));
assert(isequal(size([zeros(1, 0); zeros(0, 3)]), [0 0]));
assert(isequal(class([int8(5), zeros(1, 0)]), 'int8'));
% Un texte vide donne sa classe : « character » avec un texte ou un nombre rend
% « character » (page « Valid Combinations of Text and Numeric Datatypes »).
% ['' ''] rendait un double.
vides = {['' ''], [''; ''], [[] ''], ['' []], ['' zeros(1, 0)], horzcat('', ''), ...
         vertcat('', ''), ['' int8([])], ['' single([])]};
assert(all(cellfun(@ischar, vides)), 'un texte vide reste un texte');
assert(isequal(size(['' '']), [0 0]));
assert(isequal(['' 65 66], 'AB') && ischar(['' 65 66]), 'le nombre devient un caractere');
assert(isequal([''; 'ab'], 'ab') && isequal(['' {}], {}));
assert(isa([single([]) single([])], 'single') && isa([int8([]) int8([])], 'int8'));
assert(isa([[] []], 'double') && isa([[] 5], 'double') && islogical([[] true]));
% « [] or '' […] these operators attempt to delete elements » (page « Sliced
% Variables ») ; « myStr(10) = '' […] works just fine in Matlab » (MATLAB
% Answers 1650625). L'ecriture levait une erreur.
efface = 'This is a fun problem!';
efface(10) = '';
assert(isequal(efface, 'This is afun problem!'), 'le dixieme caractere s''en va');
efface = 1:4;
efface([1 2]) = '';
assert(isequal(efface, [3 4]));
efface = {1, 2, 3};
efface(2) = '';
assert(isequal(efface, {1, 3}), 'les cases s''effacent');
efface{1} = '';
assert(isequal(efface, {'', 3}), 'entre accolades, le vide se range');
efface = magic(3);
efface(:, 2) = '';
assert(isequal(efface, [8 6; 3 7; 4 2]));
% Une chaine vide, elle, est un element ; et un champ recoit le vide.
efface = ["a" "b" "c"];
efface(2) = "";
assert(isequal(efface, ["a" "" "c"]), 'une chaine vide se range');
efface = struct('nom', {'x', 'y'});
efface(2).nom = '';
assert(numel(efface) == 2 && isempty(efface(2).nom), 'un champ recoit le vide');

%% ------------------------------------------- affichage des zeros exacts
% Un zéro exact s'écrit 0 parmi des décimaux, et -0 s'écrit 0.
format short
assert(~isempty(regexp(evalc('disp([1.5 0])'), '1\.5000\s+0\s*$', 'once')));
assert(strcmp(strtrim(evalc('disp(-0)')), '0'));
assert(contains(evalc('z = [1.5+2i 0]'), '0.0000 + 0.0000i'));
format
% Les nombres d'une table : cinq chiffres significatifs, comme MATLAB.
affichageTable = evalc('disp(table([0.0016297; 15.0618722713733], [-3482258.6346; 1.13], ''VariableNames'', {''a'', ''b''}))');
assert(contains(affichageTable, '0.0016297') && contains(affichageTable, '15.062'));
assert(contains(affichageTable, '-3.4823e+06') && contains(affichageTable, '1.13'));

%% ------------------------------------- capture des fonctions anonymes
% Comme MATLAB, une fonction anonyme ne capture que les variables que son
% corps cite, à leur valeur du moment. Elle capturait tout l'espace de
% travail et le recopiait à chaque appel : après un tableau d'un million
% d'éléments, deux mille appels prenaient plusieurs secondes.
grosTableau = rand(1e6, 1);
anonymeLegere = @(x) x + 1;
anonymeCitant = @(k) grosTableau(k);
tic;
for k = 1:2000
    anonymeLegere(k);
    anonymeCitant(k);
end
assert(toc < 1, 'un appel ne doit pas recopier l''espace de travail');
clear grosTableau
assert(anonymeCitant(3) > 0, 'la capture survit a la variable');
facteurCapture = 2;
doubleur = @(x) facteurCapture * x;
facteurCapture = 10;
assert(doubleur(3) == 6, 'la valeur capturee est celle de la creation');
imbriquee = @(x) @(y) facteurCapture * x + y;
assert(imbriquee(2)(1) == 21, 'une anonyme dans une anonyme capture aussi');
parametreMasque = @(facteurCapture) facteurCapture + 1;
assert(parametreMasque(1) == 2, 'un parametre masque la variable capturee');

%% ----------------------------------------- le dossier courant en memoire
% La liste des .m du dossier courant est gardee en memoire (sans elle,
% chaque appel d'une native coutait deux appels au systeme, ce qui rendait
% le bureau six fois plus lent sous Windows). Elle doit pourtant suivre
% tout ce qui change le dossier : un .m ecrit puis appele aussitot, puis
% reecrit, efface, copie ; un cd ; un fichier ecrit par une native qui ne
% previent pas.
ancienCourant = pwd();
dossierCourantA = tempname();
dossierCourantB = tempname();
mkdir(dossierCourantA);
mkdir(dossierCourantB);
cd(dossierCourantA);
assert(exist('essaiCourant') == 0, 'rien encore dans le dossier courant');
f = fopen('essaiCourant.m', 'w');
fprintf(f, 'function y = essaiCourant(x)\ny = x + 1;\nend\n');
fclose(f);
assert(essaiCourant(1) == 2, 'un .m ecrit puis appele aussitot est trouve');
assert(essaiCourant(2) == 3, 'et reste trouve d''un appel a l''autre');
f = fopen('essaiCourant.m', 'w');
fprintf(f, 'function y = essaiCourant(x)\ny = x + 100;\nend\n');
fclose(f);
assert(essaiCourant(1) == 101, 'reecrit, c''est sa nouvelle version qu''on appelle');
poigneeCourant = @essaiCourant;
assert(poigneeCourant(1) == 101, 'une poignee le trouve aussi');
% cumsum est une native : un .m du dossier courant la masque, comme dans
% MATLAB, et elle revient quand on quitte le dossier.
f = fopen('cumsum.m', 'w');
fprintf(f, 'function y = cumsum(~)\ny = -7;\nend\n');
fclose(f);
assert(cumsum([1 2]) == -7, 'un .m du dossier courant masque une native');
cd(dossierCourantB);
assert(isequal(cumsum([1 2]), [1 3]), 'hors du dossier, la native revient');
assert(exist('essaiCourant') == 0, 'apres cd, l''autre dossier n''est plus vu');
f = fopen('essaiCourant.m', 'w');
fprintf(f, 'function y = essaiCourant(x)\ny = -x;\nend\n');
fclose(f);
assert(essaiCourant(4) == -4, 'apres cd, c''est le fichier du nouveau dossier');
cd(dossierCourantA);
assert(essaiCourant(1) == 101, 'et retour : celui du premier dossier');
delete('cumsum.m');
assert(isequal(cumsum([1 2]), [1 3]), 'efface, il ne masque plus la native');
delete('essaiCourant.m');
assert(exist('essaiCourant') == 0, 'efface, il n''existe plus');
copyfile(fullfile(dossierCourantB, 'essaiCourant.m'), 'essaiCourant.m');
assert(essaiCourant(5) == -5, 'copie, il est trouve');
% dlmwrite ecrit sans prevenir : le nom, inconnu, fait relire le dossier.
dlmwrite('essaiDlmCourant.m', 5);
assert(exist('essaiDlmCourant') == 2, 'exist voit un .m ecrit sans signal');
assert(contains(evalc('essaiDlmCourant'), '5'), 'et on l''execute');
cd(ancienCourant);
rmdir(dossierCourantA, 's');
rmdir(dossierCourantB, 's');
assert(isequal(cumsum([1 2]), [1 3]), 'revenu, la native');

%% ----------------------------------------------- les dossiers private/
% Les fonctions de D/private ne sont visibles que des fichiers de D — et
% entre elles —, avant celles du chemin, comme dans MATLAB. Elles ne
% l'etaient de personne.
dossierPublic = tempname();
mkdir(fullfile(dossierPublic, 'private'));
ecrire = @(nom, texte) filewrite(nom, texte);
ecrire(fullfile(dossierPublic, 'utilisePrivee.m'), ...
       sprintf('function y = utilisePrivee(x)\ny = aidePrivee(x) + 1;\nend\n'));
ecrire(fullfile(dossierPublic, 'private', 'aidePrivee.m'), ...
       sprintf('function y = aidePrivee(x)\ny = autrePrivee(x) * 10;\nend\n'));
ecrire(fullfile(dossierPublic, 'private', 'autrePrivee.m'), ...
       sprintf('function y = autrePrivee(x)\ny = x + 2;\nend\n'));
% une privee qui porte le nom d'une native la masque, pour ce dossier seul
ecrire(fullfile(dossierPublic, 'private', 'fliplr.m'), ...
       sprintf('function y = fliplr(~)\ny = ''prive'';\nend\n'));
ecrire(fullfile(dossierPublic, 'utiliseFliplr.m'), ...
       sprintf('function y = utiliseFliplr(x)\ny = fliplr(x);\nend\n'));
ecrire(fullfile(dossierPublic, 'poigneePrivee.m'), ...
       sprintf('function h = poigneePrivee()\nh = @aidePrivee;\nend\n'));
ecrire(fullfile(dossierPublic, 'scriptPrive.m'), sprintf('resultatScriptPrive = aidePrivee(1);\n'));
addpath(dossierPublic);
assert(utilisePrivee(1) == 31, 'une fonction voit son dossier private, et une privee l''autre');
assert(strcmp(utiliseFliplr([1 2]), 'prive'), 'une privee masque la native pour son dossier');
assert(isequal(fliplr([1 2]), [2 1]), 'et pour lui seul');
h = poigneePrivee();
assert(h(1) == 30, 'une poignee prise dans le dossier reste valable dehors');
try
    aidePrivee(1);
    assert(false, 'une privee ne doit pas se voir d''ailleurs');
catch e
    assert(strcmp(e.identifier, 'MATLAB:UndefinedFunction'), e.identifier);
end
run(fullfile(dossierPublic, 'scriptPrive.m'));
assert(resultatScriptPrive == 30, 'un script du dossier voit ses privees');
rmpath(dossierPublic);
rmdir(dossierPublic, 's');

% La limite de recursion est atteinte par une erreur, jamais par un
% plantage : par une fonction qui s'appelle sans fin, par une fonction
% anonyme qui se rappelle, et par un eval qui se rappelle.
for k = 1:3
    identifiant = '';
    try
        if k == 1
            recursionSansFin(0);
        elseif k == 2
            anonymeSansFin = @(g, n) g(g, n + 1);
            anonymeSansFin(anonymeSansFin, 0);
        else
            % eval qui se rappelle n'empile pas de portee : seule la
            % mesure de la pile l'arrete.
            evalSansFin = 'eval(evalSansFin)';
            eval(evalSansFin);
        end
    catch err
        identifiant = err.identifier;
    end
    assert(strcmp(identifiant, 'MATLAB:recursionLimit'), sprintf('limite de recursion %d', k));
end
disp('recursion : ok');

% mlock : « mlock locks the currently running function in memory », ce qui
% empeche clear de remettre a zero ses variables persistantes (pages mlock,
% munlock et mislocked). Une fonction de paquet s'y nomme en entier.
dossierVerrou = tempname;
mkdir(fullfile(dossierVerrou, '+paqVerrou'));
idVerrou = fopen(fullfile(dossierVerrou, '+paqVerrou', 'compteVerrou.m'), 'w');
fprintf(idVerrou, '%s\n', 'function n = compteVerrou(garder)', 'persistent k', ...
        'if isempty(k), k = 0; end', 'if garder, mlock; end', 'n = suivant(k); k = n;', 'end', ...
        'function n = suivant(k)', 'persistent appels', 'appels = [appels k]; n = numel(appels);', ...
        'end');
fclose(idVerrou);
addpath(dossierVerrou);
paqVerrou.compteVerrou(false);
clear functions
assert(paqVerrou.compteVerrou(true) == 1 && mislocked('paqVerrou.compteVerrou'));
clear functions
clear compteVerrou
assert(paqVerrou.compteVerrou(true) == 2, 'mlock garde aussi les sous-fonctions');
munlock('paqVerrou.compteVerrou');
clear compteVerrou
assert(~mislocked('compteVerrou') && paqVerrou.compteVerrou(false) == 1);
rmpath(dossierVerrou);
rmdir(dossierVerrou, 's');
refusVerrou = '';
try
    munlock(3);
catch errVerrou
    refusVerrou = errVerrou.message;
end
assert(~isempty(refusVerrou));

% --- « [varargout{1:nargout}] = f(...) » appelé sans sortie ---------------
% nargout est « the number of function output arguments specified in the
% call » : zéro, que le relais transmet
global sortiesVues
relayerSorties();
assert(sortiesVues == 0);
[~, ~] = relayerSorties();
assert(sortiesVues == 2);
[vide{1:0}] = noterSorties();
assert(sortiesVues == 0 && iscell(vide) && isempty(vide));
% aucune case désignée : la cellule garde ce qu'elle a
pleine = {1, 2, 3};
pleine{find([0 0 0])} = numel(5); %#ok<FNDSB>
assert(isequal(pleine, {1, 2, 3}));
[pleine{1:0}] = numel(5);
assert(isequal(pleine, {1, 2, 3}));
clear global sortiesVues
disp('relais sans sortie : ok');


%% ------------------------- la puissance, la transposition et les signes
% La transposition et la puissance ont le meme rang, de gauche a droite
% (page « Operator Precedence ») : « a^b' » est (a^b)'.
A = [1 2; 3 4];
assert((1 + 1i)^2' == -2i && (1 + 1i).^2' == -2i && (1 + 1i).^2.' == 2i);
assert(isequal(A^2', [7 15; 10 22]) && isequal(A.^2', [1 9; 4 16]));
assert(isequal(A.^2.', [1 9; 4 16]) && isequal(A^(2'), [7 10; 15 22]));
assert(isequal([1 2].^[1 2]', [1; 4]) && isequal(A'^2, [7 15; 10 22]));
assert(isequal(A'.^2', [1 4; 9 16]) && isequal(-[1 2]', [-1; -2]));
assert(isequal([A^2' A], [7 15 1 2; 10 22 3 4]), 'dans des crochets');
assert(isequal({A^2', 'x'}, {[7 15; 10 22], 'x'}), 'dans des accolades');
assert(2^3^2 == 64 && -2^2 == -4 && isequal([1 -2^2'], [1 -4]));
% « .^- » vient un rang plus bas : l'exposant garde sa transposition.
assert(2^-1' == 0.5 && isequal([1 2].^-[1 2]', [1 0.5; 1 0.25]));
% Des puissances a exposant signe qui se suivent : les valeurs que MATLAB
% rend dans la question 2130776 de MATLAB Answers.
assert(2^-1^-2 == 4 && 2^-1^-2^3 == 0.125 && 2^-1^-2^3^-4 == 16);
assert(2^+3^2 == 64 && 2^--2 == 4 && 2^-+2 == 0.25);
% ... et la lecture que MathWorks y donne d'une longue chaine.
a = 1.1; b = 1.2; c = 1.3; d = 1.4; e = 1.5; f = 1.6;
assert(a^-b^-c^-d^-e^-f == (a^(-(b^(-(c^(-(d^(-e))))))))^(-f));
assert(a^+b^c^d^e^f == (a^(((b^c)^d)^e))^f);
% func2str garde le sens de chacune.
poignees = {@(x) x.^2', @(x) x.^(2'), @(x) (x^2).', @(x) x'.', @(x) x'^2, ...
            @(x) 2.^-x', @(x) 2.^-x.^-2, @(x) 2.^-x.^-2.^3, @(x) (x')^2'};
for k = 1:numel(poignees)
    relue = str2func(func2str(poignees{k}));
    assert(isequal(relue(A), poignees{k}(A)), func2str(poignees{k}));
end
assert(strcmp(func2str(@(x) (x.^2)'), '@(x)(x.^2)'''));
assert(strcmp(func2str(@(x) x'.^2), '@(x)x''.^2'));
assert(strcmp(func2str(@(x) x.^(2')), '@(x)x.^(2'')'));
% L'emboitement des signes a une limite, comme celui des parentheses.
refus = '';
try
    eval(['2' repmat('^-1', 1, 400)]);
catch err
    refus = err.message;
end
assert(contains(refus, 'Nesting is too deep'), refus);
disp('puissance et transposition : ok');

%% ------------------- « s(k).champ = v » et « [s(k).champ] = deal(...) »
s = struct('a', 1);
s(1, 2).a = 5;
s(end + 1, 1).a = 6;
assert(isequal(size(s), [2 2]) && s(1, 2).a == 5 && s(2, 1).a == 6);
s = struct('a', 1);
s(int32(3)).a = 7;
assert(isequal(size(s), [1 3]) && s(3).a == 7 && isempty(s(2).a));
s = struct([]);
s(1, 1).a = 5;
assert(isequal(size(s), [1 1]) && s.a == 5);
% L'indice n'est évalué qu'une fois, avec ou sans crochets.
compteAppels(0);
s = struct('a', {1, 2, 3});
s(compteAppels()).a = 9;
[s([compteAppels() 3]).a] = deal(5, 6);
[s(compteAppels()).a, reste] = deal(7, 8);
assert(compteAppels(-1) == 3 && isequal([s.a], [9 5 7]) && reste == 8);
[s(1, 4:5).a] = deal(10, 11);
assert(isequal([s.a], [9 5 7 10 11]));
s = struct('a', {1, 2; 3, 4});
[s(:, 2).a] = deal(0);
assert(isequal([s.a], [1 3 0 0]));
[s([true false true false]).a] = deal(-1, -2);
assert(isequal([s.a], [-1 3 -2 0]));
[s(:).a] = deal(4, 3, 2, 1);
assert(isequal([s.a], [4 3 2 1]));

% « s(2:3).a = 5 » : une valeur pour deux elements, refusee au-dela de la fin
% comme en deca ; entre crochets, une valeur par element.
s = struct('a', {1, 2});
clear neuf pasEncore
for instruction = {'s(1:2).a = 5;', 's(2:3).b = 5;', 'neuf(1:3).a = 5;', 's(3:4).b.c = 5;'}
    refuse = false;
    try
        eval(instruction{1});
    catch e
        refuse = strcmp(e.identifier, 'MATLAB:index:expected_one_output_from_expression');
    end
    assert(refuse, instruction{1});
end
assert(isequal(s, struct('a', {1, 2})) && ~exist('neuf', 'var'));
[pasEncore(':').a] = deal(1);
assert(isequal(pasEncore, struct('a', 1)));
s = struct('a', {1, 2, 3});
refuse = false;
try
    [s(":").a] = deal(0);
catch
    refuse = true;
end
assert(refuse && isequal(s, struct('a', {1, 2, 3})));
% Chaque cible lit ses indices a son tour ; une fonction n'y est appelee
% qu'une fois.
s = struct('a', 1);
[s(end + 1).a, s(end + 1).a] = deal(5, 6);
assert(isequal([s.a], [1 5 6]));
[s(end + 1:end + 2).a, s(end + 1:end + 2).a] = deal(7, 8, 9, 10);
assert(isequal([s.a], [1 5 6 7 8 9 10]));
k = 1;
[k, s(k).a] = deal(2, 50);
assert(k == 2 && isequal([s.a], [1 50 6 7 8 9 10]));
clear k
[k, s(k).a] = deal(3, 60);
assert(k == 3 && isequal([s.a], [1 50 60 7 8 9 10]));
compteAppels(0);
[k, s(compteAppels()).a] = deal(1, 70);
assert(compteAppels() == 2 && s(1).a == 70);
ops.suivant = @() compteAppels();
c = {ops.suivant};
s = struct('a', {1, 2, 3});
compteAppels(0);
[k, s(ops.suivant()).a] = deal(1, 70);
[k, s(c{1}()).a] = deal(1, 71);
assert(compteAppels(-1) == 2 && isequal([s.a], [70 71 3]));
% Une fonction sans effet se relit aussi.
s = struct('a', 1);
[s(numel(s) + 1).a, s(numel(s) + 1).a] = deal(5, 6);
assert(isequal([s.a], [1 5 6]));
k = 1;
[k, s(min(k, 3)).a] = deal(2, 50);
assert(isequal([s.a], [1 50 6]));
% Ce qu'une cible d'avant cree, un champ ou un element compris.
clear p v
[p.n, s(p.n).a] = deal(3, 60);
[p.m, s(p.m).a] = deal(1, 61);
[v(1), s(v(1)).a] = deal(2, 62);
assert(isequal([s.a], [61 62 60]));
% « : » compte toute sa dimension, au-dela de la fin aussi.
s = struct('a', {1; 2; 3});
refuse = false;
try
    s(:, 2).a = 5;
catch e
    refuse = strcmp(e.identifier, 'MATLAB:index:expected_one_output_from_expression');
end
assert(refuse && isequal(size(s), [3 1]));
s = struct('a', 1);
s(:, 2).a = 5;
assert(isequal([s.a], [1 5]));
% Le temps grandit comme le nombre d'elements, non comme son carre.
s = struct('a', num2cell(1:20000), 'b', 'x');
[s(:).a] = deal(0);
assert(all([s.a] == 0));
clear s
s(2).a = missing;
assert(isstruct(s) && ismissing(s(2).a));

disp('langage : toutes les verifications passent');

function nom = nomRecu(~)
    nom = inputname(1);
end

function effaceChezLAppelant(nom)
    evalin('caller', ['clear ' nom]);
end

% --------------------------------------------------------------- fonctions

function r = essaiEvalin()
%ESSAIEVALIN assignin ecrit dans la base, evalin l'y relit — sans sortie
%   comme avec, et depuis l'interieur d'un evalc.
    code = sprintf('assignin(''base'',''venuDeLaBase'',6);\nevalin(''base'',''venuDeLaBase'')');
    texte = evalc(code);
    assert(~isempty(strfind(texte, '6')));
    evalin('base', 'creeeParEvalin = 6;');
    r = evalin('base', 'creeeParEvalin');
end

function r = effetDeBord()
    r = true;
end

function nom = classer(x)
    if x < 0
        nom = 'negatif';
    elseif x == 0
        nom = 'nul';
    else
        nom = 'positif';
    end
end

function r = jour(n)
    switch n
        case {6, 7}
            r = 'week-end';
        case 1
            r = 'lundi';
        otherwise
            r = 'semaine';
    end
end

function y = fact(n)
    if n <= 1
        y = 1;
    else
        y = n * fact(n - 1);
    end
end

function varargout = compte(varargin)
    for k = 1:nargout
        varargout{k} = numel(varargin) * k;
    end
end

function n = combien(a, b, c)
    n = nargin;
end

function f = fabriquerCompteur(depart)
    f = @(x) x + depart;
end

function incrementer()
    global compteurGlobal
    compteurGlobal = compteurGlobal + 1;
end

function n = appels()
    persistent nombre
    if isempty(nombre)
        nombre = 0;
    end
    nombre = nombre + 1;
    n = nombre;
end

function profondEnErreur()
    plusProfondEncore();
end

function plusProfondEncore()
    error('Essai:profond', 'au fond');
end

function noterNettoyage(message)
    global traceNettoyage
    traceNettoyage{end+1} = message;
end
function r = nettoyageEtImbriquee(valeur)
    boite.c = {onCleanup(@() disp('fini'))};   %#ok<STRNU>
    r = @lire;
    function x = lire()
        x = valeur;
    end
end
function c = rendNettoyage()
    c = onCleanup(@() disp('fini'));
end
function nettoyageRetourNormal()
    c = onCleanup(@() noterNettoyage('nettoye'));   %#ok<NASGU>
    noterNettoyage('travail');
end
function nettoyageAvecErreur()
    c = onCleanup(@() noterNettoyage('nettoye'));   %#ok<NASGU>
    noterNettoyage('travail');
    error('essai:nettoyage', 'echec voulu');
end
function nettoyageRetourAnticipe()
    c = onCleanup(@() noterNettoyage('nettoye'));   %#ok<NASGU>
    noterNettoyage('travail');
    return
end
function nettoyagePlusieurs()
    a = onCleanup(@() noterNettoyage('premier'));   %#ok<NASGU>
    b = onCleanup(@() noterNettoyage('second'));    %#ok<NASGU>
    noterNettoyage('travail');
end
function nettoyageQuiEchoue()
    a = onCleanup(@() noterNettoyage('apres'));     %#ok<NASGU>
    b = onCleanup(@() error('essai:rate', 'rate')); %#ok<NASGU>
    c = onCleanup(@() noterNettoyage('avant'));     %#ok<NASGU>
    noterNettoyage('travail');
end
function nettoyageImbrique()
    c = onCleanup(@() noterNettoyage('exterieur')); %#ok<NASGU>
    nettoyageInterne();
    noterNettoyage('apres interne');
end
function nettoyageInterne()
    c = onCleanup(@() noterNettoyage('interne'));   %#ok<NASGU>
    noterNettoyage('dans interne');
end

% Un appel nom=valeur vers une fonction locale : la valeur nommee Gain,
% multipliee.
function y = nomValeurLocal(x, varargin)
    y = x;
    for k = 1:2:numel(varargin)
        if strcmpi(varargin{k}, 'Gain')
            y = y * varargin{k + 1};
        end
    end
end

function y = premierCow(x)
    y = x(1);
end

% S'appelle jusqu'a la limite de recursion.
function r = recursionSansFin(n)
    r = recursionSansFin(n + 1);
end

function varargout = relayerSorties()
    [varargout{1:nargout}] = noterSorties();
end

function varargout = noterSorties()
    global sortiesVues
    sortiesVues = nargout;
    for k = 1:nargout
        varargout{k} = k;
    end
end

function n = compteAppels(ordre)
    persistent k
    if nargin && ordre == 0
        k = 0;
    elseif ~nargin
        k = k + 1;
    end
    n = k;
end
