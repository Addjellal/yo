% La profondeur : la limite de recursion (get(0,'RecursionLimit')), la pile
% du programme, et les expressions longues de cent mille operateurs.

% --- la limite par defaut, et ce qu'elle compte --------------------------

% « Maximum recursion limit of 500 reached. Use set(0,'RecursionLimit',N) to
% change the limit. » : la valeur de depart de MATLAB.
assert(get(0, 'RecursionLimit') == 500, 'la limite de depart');
assert(get(groot, 'RecursionLimit') == 500);
racine = groot;
assert(racine.RecursionLimit == 500);
remettre = onCleanup(@() set(0, 'RecursionLimit', 500));

% Chaque appel compte : fonctions, fonctions anonymes, scripts.
set(0, 'RecursionLimit', 100);
assert(get(0, 'RecursionLimit') == 100);
enCours = numel(dbstack);   % ce script, et ce qui l'a lance
[profondeur, err] = descendre(@sansFin);
assert(strcmp(err.identifier, 'MATLAB:recursionLimit'));
assert(strncmp(err.message, ['Maximum recursion limit of 100 reached. Use ' ...
       'set(0,''RecursionLimit'',N) to change the limit.'], 84), err.message);
assert(profondeur > 90 - enCours && profondeur <= 100, 'profondeur %d', profondeur);
[profondeurAnonyme, err] = descendre(@anonymeSansFin);
assert(strcmp(err.identifier, 'MATLAB:recursionLimit'));
assert(abs(profondeurAnonyme - profondeur) <= 2, 'une anonyme compte comme une fonction');

dossier = tempname;
mkdir(dossier);
nettoyer = onCleanup(@() effacer(dossier));
fichier = fopen(fullfile(dossier, 'scriptSansFinEssai.m'), 'w');
fprintf(fichier, 'compter(1);\nscriptSansFinEssai\n');
fclose(fichier);
addpath(dossier);
fichier = fopen(fullfile(dossier, 'compter.m'), 'w');
fprintf(fichier, ['function r = compter(n)\npersistent total\n' ...
        'if isempty(total), total = 0; end\nif nargin, total = total + n; end\n' ...
        'r = total;\nend\n']);
fclose(fichier);
rehash
err = [];
try
    lancerScript();
catch err
end
assert(strcmp(err.identifier, 'MATLAB:recursionLimit'), 'un script qui se rappelle');
assert(contains(err.message, 'Maximum recursion limit of 100 reached'), err.message);
assert(compter() > 80 && compter() <= 100, 'un script compte comme une fonction');

% racine.RecursionLimit = N ecrit la meme propriete.
racine.RecursionLimit = 60;
assert(get(0, 'RecursionLimit') == 60);
assert(descendre(@sansFin) <= 60);

% Une valeur qui n'est pas un entier positif est refusee, et rien ne change.
for refusee = {0, -3, 1.5, NaN, Inf, [10 20], [], 'dix', 2 + 1i}
    refus = '';
    try
        set(0, 'RecursionLimit', refusee{1});
    catch err
        refus = err.message;
    end
    assert(contains(refus, 'RecursionLimit'), 'refuse : %s', mat2str(refusee{1}));
end
assert(get(0, 'RecursionLimit') == 60);

% --- la pile du programme --------------------------------------------------

% L'interpreteur tourne sur un fil de 64 Mo, la meme pile sous Linux,
% Windows et macOS. Un niveau coute environ 7 Ko, et 29 Ko quand l'appel est
% l'argument de trois autres : les 8 Mo du fil principal s'arretaient avant.
% Les assainisseurs ont leurs propres bornes (Pile.h) : AddressSanitizer
% grossit les cadres neuf fois, ThreadSanitizer tombe de lui-meme apres
% quelques milliers d'appels. CMake dit s'il y en a un.
assainisseur = getenv('MATLIBRE_ASSAINIR');
assaini = ~isempty(assainisseur) && ~strcmp(assainisseur, 'OFF');
set(0, 'RecursionLimit', 500);
[profondeur, err] = descendre(@imbriquee);
assert(strcmp(err.identifier, 'MATLAB:recursionLimit'));
if ~assaini
    assert(contains(err.message, 'Maximum recursion limit of 500 reached'), err.message);
    assert(profondeur > 480 - enCours, 'profondeur %d', profondeur);
    set(0, 'RecursionLimit', 2000);
    assert(compte(1500) == 1500);
end

% Une limite plus haute que ce que la pile porte : une erreur, et la session
% continue. L'expression la plus emboitee que l'analyseur accepte ne fait
% pas tomber le programme tout au fond.
if ~strcmp(assainisseur, 'thread')
    set(0, 'RecursionLimit', 1e9);
    emboitee = [repmat('abs(', 1, 200) 'n' repmat(')', 1, 200)];
    [profondeur, err] = descendre(@sansFin);
    assert(strcmp(err.identifier, 'MATLAB:recursionLimit'));
    assert(contains(err.message, 'Out of program stack at recursion depth'), err.message);
    assert(assaini || profondeur > 5000, 'profondeur %d', profondeur);
    err = [];
    try
        emboiter(0, round(0.95 * profondeur), emboitee);
    catch err
    end
    assert(strcmp(err.identifier, 'MATLAB:recursionLimit'));
end
set(0, 'RecursionLimit', 500);

% --- cent mille operateurs -------------------------------------------------

n = 1e5;
b = 2;
M = [1 2; 3 4];
assert(eval([repmat('1+', 1, n) '1']) == n + 1, 'une somme de 1e5 termes');
assert(eval([repmat('b+', 1, n) 'b']) == 2 * (n + 1));
assert(isequal(eval([repmat('M+', 1, n) 'M']), (n + 1) * M));
assert(isequal(eval(['M' repmat('.''', 1, n + 1)]), M.'), 'transpositions');
assert(eval([repmat('b&&', 1, n) 'b']) == true);
assert(eval([repmat('b&&', 1, n) 'false']) == false);
assert(eval([repmat('~b||', 1, n) 'b']) == true);
eval([repmat('b-', 1, n) 'b;']);
assert(ans == 2 - 2 * n, 'une instruction sans affectation'); %#ok<NOANS>
v = 1:5;
eval(['v(' repmat('0+', 1, n) 'end) = 9;']);
assert(isequal(v, [1 2 3 4 9]), 'end dans une longue somme');
f = eval(['@(x) ' repmat('x+', 1, n) 'b']);
assert(f(3) == 3 * n + 2, 'le corps d''une fonction anonyme');
texte = func2str(f);
assert(numel(texte) == 2 * n + 5 && strcmp(texte(1:9), '@(x)x+x+x') && texte(end) == 'b');

% Le calcul est le meme que par petits morceaux : de gauche a droite, avec
% les priorites de MATLAB, chaque operande une seule fois.
termes = mod((1:400) * 7919, 13) - 6;
operateurs = '+-*';
choix = operateurs(mod((1:400) * 31, 3) + 1);
texte = sprintf('%d', 5);
attendu = 0;       % la somme des termes finis
courant = 5;       % le produit en cours, et son signe
signe = 1;
for k = 1:numel(termes)
    texte = [texte choix(k) '(' sprintf('%d', termes(k)) ')']; %#ok<AGROW>
    if choix(k) == '*'
        courant = courant * termes(k);
    else
        attendu = attendu + signe * courant;
        signe = 1 - 2 * (choix(k) == '-');
        courant = termes(k);
    end
end
attendu = attendu + signe * courant;
assert(eval(texte) == attendu, 'priorites dans une longue chaine');

compter(-compter());
assert(eval([repmat('compter(1)+', 1, 99) 'compter(1)']) == sum(1:100), 'une fois chacun');
compter(-compter());
assert(eval([repmat('compter(1)>0 && ', 1, 59) 'false && ' ...
             repmat('compter(1)>0 && ', 1, 50) 'true']) == false);
assert(compter() == 59, '&& ne va pas plus loin que le premier faux');
compter(-compter());
assert(eval(['(' repmat('compter(1)<0 || ', 1, 59) 'true || ' ...
             repmat('compter(1)<0 || ', 1, 50) 'false)']) == true);
assert(compter() == 59, '|| ne va pas plus loin que le premier vrai');
compter(-compter());

% Les operateurs d'une classe : la chaine les appelle dans le meme ordre.
m = OrdreOperateursEssai('m');
o = OrdreOperateursEssai('o');
r = eval(['m' repmat('+o', 1, 40)]);
assert(strcmp(r.nom, [repmat('(', 1, 40) 'm' repmat('+o)', 1, 40)]));
r = eval(['m' repmat('''', 1, 40)]);
assert(strcmp(r.nom, ['m' repmat('''', 1, 40)]), 'ctranspose d''une classe');

% Une longue somme dans le corps d'un parfor : ses variables se classent.
total = 0;
morceau = repmat('k+', 1, 200);
fichier = fopen(fullfile(dossier, 'sommeParforEssai.m'), 'w');
fprintf(fichier, ['function [total, v] = sommeParforEssai(d)\ntotal = 0;\nv = zeros(1, 4);\n' ...
        'parfor k = 1:4\nv(k) = %sd;\ntotal = total + v(k);\nend\nend\n'], morceau);
fclose(fichier);
rehash
[total, v] = sommeParforEssai(0.5);
assert(isequal(v, 200 * (1:4) + 0.5) && total == 2002);

% Chaque ouvrier a sa limite, qui se regle dans l'ouvrier.
set(0, 'RecursionLimit', 70);
limites = zeros(1, 2);
parfor k = 1:2
    limites(k) = get(0, 'RecursionLimit');
end
assert(isequal(limites, [500 500]), 'la limite de l''hote n''est pas celle de l''ouvrier');
travail = parfeval(@() get(0, 'RecursionLimit'), 1);
assert(fetchOutputs(travail) == 500);
spmd
    set(0, 'RecursionLimit', 33);
    limiteOuvrier = get(0, 'RecursionLimit');
end
assert(limiteOuvrier{1} == 33 && get(0, 'RecursionLimit') == 70);
set(0, 'RecursionLimit', 500);

% --- le texte d'une fonction anonyme --------------------------------------

% Il garde les parentheses qui comptent : relu, il calcule la meme chose.
for essai = {@(a, b) (a + b)', '@(a,b)(a+b)'''; @(a, b) (a * b).', '@(a,b)(a*b).''';
             @(a, b) (-a)' + b, '@(a,b)(-a)''+b'; @(a, b) a' * b', '@(a,b)a''*b''';
             @(a, b) (1:3) + a, '@(a,b)(1:3)+a'; @(a, b) (1:3)' + b, '@(a,b)(1:3)''+b';
             @(a, b) 1:3 + a, '@(a,b)1:3+a'; @(a, b) a:b:9 == b, '@(a,b)a:b:9==b'}'
    assert(strcmp(func2str(essai{1}), essai{2}), '%s, non %s', func2str(essai{1}), essai{2});
    relue = str2func(essai{2});
    assert(isequal(relue(1 + 2i, 3), essai{1}(1 + 2i, 3)) || contains(essai{2}, ':'));
    assert(isequal(relue(1, 3), essai{1}(1, 3)));
end

disp('recursion : toutes les verifications passent');

% --- fonctions ---------------------------------------------------------------

% La profondeur qu'atteint F avant l'erreur, et l'erreur.
function [profondeur, err] = descendre(f)
    noterProfondeur(-1);
    err = [];
    try
        f(1);
    catch err
    end
    profondeur = noterProfondeur(0);
end

function r = noterProfondeur(n)
    persistent plusGrande
    if n < 0, plusGrande = 0; end
    if n > 0, plusGrande = max(plusGrande, n); end
    r = plusGrande;
end

% Une feuille a besoin d'un appel de plus : on note avant de descendre.
function r = sansFin(n)
    noterProfondeur(n);
    r = sansFin(n + 1);
end

function r = imbriquee(n)
    noterProfondeur(n);
    r = max([1, min([2, abs(sum([1, imbriquee(n + 1)]))])]);
end

function r = anonymeSansFin(n)
    g = @(g, n) noterProfondeur(n) + g(g, n + 1);
    r = g(g, n + 1);
end

function r = compte(n)
    if n == 0
        r = 0;
    else
        r = 1 + compte(n - 1);
    end
end

function emboiter(n, fond, texte)
    if n > fond, eval([texte ';']); end
    emboiter(n + 1, fond, texte);
end

function lancerScript()
    scriptSansFinEssai
end

function effacer(dossier)
    rmpath(dossier);
    rmdir(dossier, 's');
end
