% test_parallele.m — parfor, spmd et parfeval sur un vrai pool de fils.
% Chaque vérification compare le résultat parallèle au résultat séquentiel
% exact : l'ordre d'exécution ne doit rien changer.
disp('--- parallele ---');

%% ------------------------------------------------------------- pool
p = gcp();
assert(isstruct(p));
assert(p.NumWorkers >= 1);
assert(p.Connected);
parpool(3);
q = gcp('nocreate');
assert(q.NumWorkers == 3);
delete(q);
assert(isempty(gcp('nocreate')));
parpool(4);

%% --------------------------------------------------- parfor en tranches
n = 200;
r = zeros(1, n);
parfor i = 1:n
    r(i) = i^2;
end
assert(sum(r) == 2686700);              % n(n+1)(2n+1)/6 pour n = 200
assert(isequal(r, (1:n).^2));

% Tranche sur une cellule.
c = cell(1, 5);
parfor i = 1:5
    c{i} = repmat('x', 1, i);
end
assert(numel(c{3}) == 3);
assert(strcmp(c{5}, 'xxxxx'));

% Variable temporaire, réutilisée d'une itération à l'autre.
s = zeros(1, 10);
parfor i = 1:10
    x = 0;
    for k = 1:5
        x = x + k * i;
    end
    s(i) = x;
end
assert(isequal(s, 15 * (1:10)));        % somme(1..5) = 15

%% ------------------------------------- une ligne, une colonne par tour
% « M(i, :) = ligne » ne rapportait que la première colonne, sans rien dire :
% le seul essai de cette forme avait un corps que parfor rend sur place.
lignes = -ones(4, 3);
colonnes = [];
volume = zeros(2, 4, 2);
parfor i = 1:4
    lignes(i, :) = [i, 2 * i, 3 * i];
    colonnes(:, i) = [i; -i];
    volume(:, i, :) = i * ones(2, 1, 2);
end
assert(isequal(lignes, (1:4)' * (1:3)), 'une ligne par tour : %s', mat2str(lignes));
assert(isequal(colonnes, [1:4; -(1:4)]), 'une colonne par tour');
assert(isequal(volume, repmat(1:4, 2, 1, 2)), 'une tranche a trois dimensions');

% L'exemple « A(ii) = A(ii) + 1 » de la page « Sliced Variables » : la case
% part de la valeur de l'appelant, et un tour qui ne l'écrit pas la rend
% telle quelle.
A = 10 * (1:8);
parfor i = 1:8
    A(i) = A(i) + 1;
end
assert(isequal(A, 10 * (1:8) + 1), 'une tranche lue puis ecrite');
B = magic(6);
C = {1, 'deux', [3 3 3], []};
parfor i = 1:6
    if mod(i, 2) == 0
        B(i, :) = B(i, :) * B(i, 1);
    end
end
parfor i = 1:4
    if i > 2
        C{i} = [C{i}, i];
    end
end
attendu = magic(6);
attendu(2:2:6, :) = attendu(2:2:6, :) .* attendu(2:2:6, 1);
assert(isequal(B, attendu) && isequal(C, {1, 'deux', [3 3 3 3], 4}), 'un tour sur deux');
% Lue hors de sa tranche, MATLAB la refuse ; ici la boucle tourne sur place.
D = zeros(1, 5);
parfor i = 1:5
    D(i) = numel(D) + i;
end
assert(isequal(D, 6:10), 'une tranche lue en entier');

% Une temporaire remplie case par case ; elle ne touche pas à la variable de
% même nom de l'appelant.
tampon = 'avant';
parfor i = 1:5
    tampon = zeros(1, 3);
    for j = 1:3
        tampon(j) = i * j;
    end
    D(i) = sum(tampon);
end
assert(isequal(D, 6 * (1:5)) && strcmp(tampon, 'avant'), 'une temporaire indexee');

% « A is not sliced because changing the shape of a sliced array would violate
% assumptions governing communication between the client and workers » (Sliced
% Variables). MATLAB refuse la boucle ; ici elle tourne sur place, et rend ce
% que rend « for ». L'effacement se perdait sans rien dire.
E = 1:5;
F = magic(4);
G = {1, 2, 3};
parfor i = 1:5
    if i == 5
        E(i) = [];
    end
end
parfor i = 1:4
    if i == 4
        F(:, i) = [];
    end
end
parfor i = 1:3
    G{i} = [];                          % n'efface rien : la case reste
end
attendu = magic(4);
assert(isequal(E, 1:4) && isequal(F, attendu(:, 1:3)), 'un element efface : %s', mat2str(E));
assert(isequal(G, {[], [], []}), 'une case videe');

%% ------------------------------------ une temporaire repart de rien
% « MATLAB clears any temporary variables before each iteration of a
% parfor-loop » (Temporary Variables). La variable d'une boucle interne, celle
% d'un « catch » et « ans », quand l'appelant les avait deja, gardaient la
% valeur du tour qu'avait fait avant lui le meme ouvrier. Un seul ouvrier,
% deux ou quatre : le resultat est le meme.
for ouvriers = [1 2 4]
    delete(gcp('nocreate'));
    parpool(ouvriers);
    j = 0;
    err = 'avant';
    ans = 7; %#ok<NOANS>
    tours = [3 0 2 0];
    derniers = zeros(1, 4);
    attrapees = cell(1, 4);
    reponses = zeros(1, 4);
    parfor i = 1:4
        for j = 1:tours(i)
        end
        derniers(i) = numel(j) * sum(j);
        try
            if i == 1
                error('essai:tour', 'tour %d', i);
            end
        catch err
        end
        try
            attrapees{i} = err.identifier;
        catch
            attrapees{i} = 'rien';
        end
        if i == 1
            40 + 2;
        end
        try
            reponses(i) = ans;
        catch
            reponses(i) = -1;
        end
    end
    assert(isequal(derniers, [3 0 2 0]), '%d : une boucle vide : %s', ouvriers, mat2str(derniers));
    assert(isequal(attrapees, {'essai:tour', 'rien', 'rien', 'rien'}), '%d : catch', ouvriers);
    assert(isequal(reponses, [42 -1 -1 -1]), '%d : ans : %s', ouvriers, mat2str(reponses));
    assert(isequal(j, 0) && strcmp(err, 'avant') && ans == 7, '%d : l''appelant', ouvriers);
end
% Un seul tour, et un corps qui echoue : rien ne sort de la boucle.
temporaire = 5;
partielle = zeros(1, 2);
cumul = 1;
try
    parfor i = 1:1
        temporaire = i;
        partielle(i) = temporaire;
        cumul = cumul + i;
        error('essai:arret', 'arret');
    end
catch err
    assert(strcmp(err.identifier, 'essai:arret'));
end
assert(temporaire == 5 && isequal(partielle, [0 0]) && cumul == 1, 'un corps qui echoue');

%% ------------------------------------------------------ parfor réductions
total = 0;
parfor i = 1:100
    total = total + i;
end
assert(total == 5050);

produit = 1;
parfor i = 1:10
    produit = produit * i;
end
assert(produit == 3628800);             % 10!

maxi = -Inf;
parfor i = 1:20
    maxi = max(maxi, i * 3);
end
assert(maxi == 60);

% Une concaténation ou un produit matriciel ne commutent pas : comme
% MATLAB, parfor rend le résultat de la boucle séquentielle, quel que soit
% l'ordre dans lequel les travailleurs finissent. Les pauses mêlent cet
% ordre ; sans elles, le premier travailleur prenait souvent tout, et le
% défaut ne se voyait que sous ASan (« [v, k] » rendait 2 11 3 4 8...).
liste = [];
parfor i = 1:12
    pause(0.01 * mod(i, 3));
    liste = [liste, i];
end
assert(isequal(liste, 1:12), 'concatenation en ligne : %s', mat2str(liste));
devant = 0;
parfor i = 1:12
    pause(0.01 * mod(i, 2));
    devant = [i, devant];
end
assert(isequal(devant, [12:-1:1 0]), 'concatenation devant : %s', mat2str(devant));
colonne = [];
parfor i = 1:6
    pause(0.01 * mod(i, 2));
    colonne = [colonne; i, -i];
end
assert(isequal(colonne, [(1:6)' -(1:6)']), 'concatenation en colonne');
cisaille = @(k) [1 mod(k, 2) * k; (1 - mod(k, 2)) * k 1];   % ne commutent pas
attendu = eye(2);
attenduDevant = eye(2);
for i = 1:7
    attendu = attendu * cisaille(i);
    attenduDevant = cisaille(i) * attenduDevant;
end
apres = eye(2);
avant = eye(2);
parfor i = 1:7
    pause(0.01 * mod(i, 3));
    apres = apres * cisaille(i);
    avant = cisaille(i) * avant;
end
assert(isequal(apres, attendu) && isequal(avant, attenduDevant), 'produit matriciel');

drapeau = true;
parfor i = 1:10
    drapeau = drapeau & (i > 0);
end
assert(drapeau);

% Valeur d'avant la boucle réintégrée une seule fois.
depart = 1000;
parfor i = 1:4
    depart = depart + i;
end
assert(depart == 1010);

%% ------------------------------------------------------ variables diffusées
facteur = 7;
d = zeros(1, 6);
parfor i = 1:6
    d(i) = i * facteur;
end
assert(isequal(d, (1:6) * 7));

%% ------------------------------------------------- corps non parallélisable
% Écriture indexée par autre chose que la variable de boucle : MatLibre
% retombe sur l'exécution séquentielle et rend le même résultat.
acc = zeros(1, 5);
parfor i = 1:5
    acc(6 - i) = i;
end
assert(isequal(acc, [5 4 3 2 1]));

%% ------------------------------------------------------------------ spmd
spmd
    v = labindex * 10;
    m = numlabs;
end
assert(iscell(v));
assert(numel(v) == 4);
assert(v{1} == 10);
assert(v{4} == 40);
assert(m{1} == 4);

%% -------------------------------------------------------------- parfeval
f = parfeval(@(x) x^2, 1, 7);
wait(f);
assert(fetchOutputs(f) == 49);

g = parfeval(@max, 1, [3 9 2]);
assert(fetchOutputs(g) == 9);

futurs = cell(1, 4);
for k = 1:4
    futurs{k} = parfeval(@(x) x + 1, 1, k);
end
sommes = 0;
for k = 1:4
    sommes = sommes + fetchOutputs(futurs{k});
end
assert(sommes == 14);                   % 2+3+4+5

%% ------------------------------------------------------ pararrayfun, parcellfun
assert(isequal(pararrayfun(@(x) x^2, 1:4), [1 4 9 16]));
assert(isequal(parcellfun(@numel, {'a', 'bb', 'ccc'}), [1 2 3]));

%% ----------------------------------------------------- parfor imbriqué
% Une boucle parfor à l'intérieur d'une autre s'exécute séquentiellement,
% comme dans MATLAB : seul le niveau extérieur est réparti.
grille = zeros(4, 4);
parfor i = 1:4
    ligne = zeros(1, 4);
    for j = 1:4
        ligne(j) = i * j;
    end
    grille(i, :) = ligne;
end
assert(isequal(grille, (1:4)' * (1:4)));

%% ------------------------------------- fonctions locales dans le corps
% Comme sous MATLAB, le corps d'un parfor appelle les fonctions locales
% du script ou de la fonction qui le contient. Les travailleurs, qui sont
% des interpretes neufs, ne les voyaient pas : « Unrecognized function ».
carres = zeros(1, 6);
parfor i = 1:6
    carres(i) = carreLocal(i);
end
assert(isequal(carres, (1:6) .^ 2));
spmd
    v = carreLocal(labindex);
end
assert(v{2} == 4);
dossierFonction = tempname();
mkdir(dossierFonction);
fichierFonction = fopen(fullfile(dossierFonction, 'sommeParalleleLocale.m'), 'w');
fprintf(fichierFonction, ['function s = sommeParalleleLocale(n)\n' ...
                          '    s = 0;\n    parfor k = 1:n\n        s = s + aide(k);\n    end\nend\n' ...
                          'function y = aide(k)\n    y = 2 * k;\nend\n']);
fclose(fichierFonction);
addpath(dossierFonction);
assert(sommeParalleleLocale(10) == 110);
rmpath(dossierFonction);
rmdir(dossierFonction, 's');

% Un travailleur atteint la limite de recursion par une erreur : sa pile
% est a sa mesure (un fil secondaire n'aurait que 512 Ko sous macOS).
identifiants = cell(1, 2);
parfor k = 1:2
    try
        recursionParallele(0);
        identifiants{k} = '';
    catch err
        identifiants{k} = err.identifier;
    end
end
assert(all(strcmp(identifiants, 'MATLAB:recursionLimit')), 'parfor : limite de recursion');
travail = parfeval(@recursionParallele, 1, 0);
identifiant = '';
try
    fetchOutputs(travail);
catch err
    identifiant = err.identifier;
end
assert(~isempty(identifiant), 'parfeval : la limite de recursion remonte en erreur');

%% --------------------------------------------------- nombres aléatoires
% Chaque ouvrier tire les siens, et l'appelant garde sa suite : les quatre
% ouvriers partaient de la graine 0 et rendaient 0.8147 chacun.
rng(3);
attendu = rand(1, 2);
rng(3);
premier = rand;
tirages = zeros(1, 24);
parfor i = 1:24
    pause(0.002);
    tirages(i) = rand;
end
encore = zeros(1, 24);
parfor i = 1:24
    encore(i) = rand;
end
spmd
    tire = rand;
end
futurs = cell(1, 4);
for k = 1:4
    futurs{k} = parfeval(@rand, 1);
end
tous = [premier, tirages, encore, tire{:}];
for k = 1:4
    tous(end + 1) = fetchOutputs(futurs{k});
end
assert(numel(unique(tous)) == numel(tous) && all(tous > 0 & tous < 1), 'des tirages distincts');
assert(rand == attendu(2), 'l''appelant garde sa suite');

%% ------------------------------------------- ce que les ouvriers affichent
% « all command-line output from the workers displays in the client Command
% Window » (spmd) : rien ne paraissait. L'ordre des tours n'est pas attendu.
texte = evalc(['parfor i = 1:6, fprintf(''tour %d\n'', i); end, ' ...
               'spmd, disp(labindex * 10), end']);
for i = 1:6
    assert(numel(strfind(texte, sprintf('tour %d\n', i))) == 1, 'parfor affiche : %s', texte);
end
for i = 1:4
    assert(~isempty(regexp(texte, sprintf('Worker %d:\\s+%d\\s', i, 10 * i), 'once')), ...
           'spmd affiche : %s', texte);
end
texte = evalc(['try, parfor i = 1:2, disp(''avant''); error(''essai:tour'', ''arret''); end, ' ...
               'catch err, disp(err.identifier), end']);
assert(contains(texte, 'avant') && contains(texte, 'essai:tour'), 'avant une erreur : %s', texte);

%% ----------------------------------- objets « handle » et containers.Map
% « changes that you make to handle objects on the workers during loop
% iterations are not automatically propagated back to the client » (Use
% Objects and Handles in parfor-Loops) : l'ouvrier a des objets à lui. Ils
% étaient ceux de l'appelant ; les ouvriers y écrivaient ensemble, et un
% parfor de quarante tours faisait tomber le programme.
dossierObjets = fullfile(fileparts(mfilename('fullpath')), 'parallele');
addpath(dossierObjets);
temoin = CompteurOuvrier;
objet = CompteurOuvrier;
ami = CompteurOuvrier;
objet.voisin = ami;
ami.voisin = objet;                     % un objet qui se contient
objet.temoin = temoin;
table = containers.Map({'a', 'objet'}, {1, objet});
lus = zeros(1, 40);
liens = false(1, 40);
tablesLues = zeros(1, 40);
parfor k = 1:40
    avantTour = objet.n;
    objet.incrementer();
    lus(k) = objet.n - avantTour;
    % Ce qui désignait le même objet en désigne encore un seul.
    liens(k) = ami.voisin == objet && table('objet') == objet;
    tablesLues(k) = table('a');
end
assert(all(lus == 1) && all(liens) && all(tablesLues == 1), 'parfor : les objets recus');
assert(objet.n == 0 && isvalid(objet) && temoin.n == 0, 'parfor : l''objet de l''appelant');

% Ce que la boucle rend, on l'affecte à une variable de sortie, dit la même
% page : une tranche, une réduction.
rendus = cell(1, 6);
cartes = cell(1, 6);
listeCartes = {};
parfor k = 1:6
    local = CompteurOuvrier;
    local.n = k;
    rendus{k} = local;
    cartes{k} = containers.Map({'rang', 'objet'}, {k, local});
    listeCartes = [listeCartes, {containers.Map({'rang'}, {10 * k})}];
end
for k = 1:6
    c = cartes{k};
    d = listeCartes{k};
    assert(rendus{k}.n == k && c('rang') == k && d('rang') == 10 * k, 'parfor : rendus');
    assert(c('objet') == rendus{k}, 'une iteration rend un objet et la table qui le contient');
end

% Changer une propriété ou une entrée change la copie ; et un parfor qui
% tourne sur place — un seul tour, un corps non classable — rend la même chose.
parfor k = 1:4
    objet.n = objet.n + k;
    table(sprintf('k%d', k)) = k;
end
assert(objet.n == 0 && table.Count == 2, 'parfor : une propriete et une entree');
parfor k = 1:1
    objet.incrementer();
end
inverse = zeros(1, 3);
parfor k = 1:3
    objet.incrementer();
    table('a') = 5;
    inverse(4 - k) = objet.n;
end
assert(isequal(inverse, [3 2 1]) && objet.n == 0 && table('a') == 1, 'parfor sur place');
assert(table('objet') == objet, 'l''appelant retrouve ses objets');
try
    parfor k = 1:1
        objet.incrementer();
        error('essai:arret', 'arret');
    end
catch err
    assert(strcmp(err.identifier, 'essai:arret'));
end
assert(objet.n == 0 && ami.voisin == objet, 'parfor sur place, apres une erreur');

% Dans une structure, une cellule ou une fonction anonyme aussi.
boite = {struct('dedans', objet)};
agir = @() objet.incrementer();
parfor k = 1:4
    boite{1}.dedans.incrementer();
    agir();
end
assert(objet.n == 0, 'parfor : un objet dans une cellule ou une fonction');

spmd
    objet.incrementer();
    valeurN = objet.n;
    lue = table('a');
    rendue = containers.Map({'rang'}, {labindex});
end
assert(objet.n == 0 && isequal(valeurN, {1, 1, 1, 1}) && isequal(lue, {1, 1, 1, 1}));
carte = rendue{3};
assert(carte('rang') == 3, 'spmd : une containers.Map rendue');
avant = [7 8 9];
spmd
    avant(2) = labindex;                % le reste vient de l'appelant
end
assert(isequal(avant{4}, [7 4 9]), 'spmd : une case ecrite');
% Un seul ouvrier : le Composite de l'objet ecrit se perdait, l'objet de
% l'appelant revenait par-dessus ; labindex et numlabs restaient chez lui.
delete(gcp('nocreate'));
parpool(1);
ecrit = CompteurOuvrier;
spmd
    ecrit.n = labindex;
    rang = numlabs;
end
assert(iscell(ecrit) && isequal(size(ecrit), [1 1]) && ecrit{1}.n == 1 && rang{1} == 1, ...
       'spmd a un ouvrier : un objet ecrit');
assert(~exist('labindex', 'var') && ~exist('numlabs', 'var'), 'spmd : ses variables a lui');
garde = 3;
try
    spmd
        garde = 4;
        error('essai:spmd', 'arret');
    end
catch
end
assert(isequal(garde, 3), 'spmd : un corps qui echoue ne rend rien');

% L'exemple « maps » de la page « Use Objects and Handles in parfor-Loops » :
% « false - maps{1} is no longer the same handle as m1 ». Sur place aussi, et
% une case que la boucle ne visite pas garde son objet.
m1 = containers.Map;
m2 = containers.Map;
maps = {m1, m2};
parfor k = 1:1
    macarte = maps{k};
    macarte('neuf') = k;
    maps{k} = macarte;
end
assert(maps{1}.Count == 1 && m1.Count == 0 && ~(maps{1} == m1) && maps{2} == m2, ...
       'une tranche d''objets, sur place');
delete(gcp('nocreate'));
parpool(4);

% La copie que recoit un ouvrier n'a pas les ressources de l'original : sa
% mort fermait le fichier de l'appelant. Ce que le corps cree se detruit.
fichierTenu = tempname();
tenu = FichierOuvrier(fichierTenu);
tenu.voisin = FichierOuvrier([fichierTenu 'b']);
numeros = [tenu.fid, tenu.voisin.fid];
parfor k = 1:1
    assert(tenu.fid > 0);
    fabrique = FichierOuvrier([fichierTenu 'c'], tenu);
end
parfor k = 1:4
    tenu.voisin = [];                   % la copie du voisin meurt pendant le tour
    1 + k;
end
try
    parfor k = 1:1
        tenu.voisin = [];
        error('essai:arret', 'arret');
    end
catch
end
spmd
    lu = oublierVoisin(tenu);
end
assert(isequal([fopen(numeros(1)), '|', fopen(numeros(2))], ...
               [fichierTenu, '|', fichierTenu, 'b']), ...
       'les fichiers de l''appelant restent ouverts');
tenu = FichierOuvrier(fichierTenu);
tenu.voisin = FichierOuvrier([fichierTenu 'b']);
numeros = [tenu.fid, tenu.voisin.fid];
f = parfeval(@oublierVoisin, 1, tenu);
assert(fetchOutputs(f) == 1 && ~isempty(fopen(numeros(2))), 'parfeval : de meme');
gardes = cell(1, 1);
parfor k = 1:1
    FichierOuvrier([fichierTenu 'c']);
    gardes{k} = ans.fid;
end
assert(isempty(fopen(gardes{1})), 'sur place, un objet cree par le corps se detruit');
clear tenu f
assert(isempty(fopen(numeros(1))) && isempty(fopen(numeros(2))), 'et ceux de l''appelant aussi');
delete(fichierTenu, [fichierTenu 'b'], [fichierTenu 'c']);

% Une containers.Map s'en va avec sa derniere reference, et ses valeurs avec
% elle ; celle que la boucle rend reste lisible.
morts = CompteurOuvrier;
survivante = [];
for tour = 1:3
    mortelle = CompteurOuvrier;
    mortelle.temoin = morts;
    porteuse = containers.Map({'objet'}, {mortelle});
    clear mortelle
    parfor k = 1:1
        vu = porteuse('objet');
        survivante(k).carte = porteuse;
    end
end
clear porteuse
assert(morts.n == 3, 'une table morte rend ses valeurs : %d', morts.n);
objetRendu = survivante(1).carte('objet');
assert(isvalid(objetRendu) && objetRendu.n == 0, 'une table rendue survit a la boucle');

f = parfeval(@(o) incrementerRendre(o), 2, objet);
[rendu, meme] = fetchOutputs(f);
assert(objet.n == 0 && rendu.n == 1 && ~(rendu == objet), 'parfeval : une copie');
assert(meme && rendu.voisin.voisin == rendu, 'parfeval : les liens restent');
% L'objet part tel qu'il est à l'appel, et sa table avec lui. La table
% rendue était celle de l'appelant qui portait le même numéro.
f = parfeval(@(t) t('a') + t.Count, 1, table);
objet.n = 50;
table('a') = 100;
assert(fetchOutputs(f) == 3, 'parfeval : une containers.Map recue');
f = parfeval(@() containers.Map({'z'}, {26}), 1);
carte = fetchOutputs(f);
assert(carte('z') == 26 && carte.Count == 1, 'parfeval : une containers.Map rendue');
tous = parfevalOnAll(@(o) o.n + numel(o.voisin), 1, objet);
assert(isequal(cell2mat(fetchOutputs(tous)), [51 51 51 51]), 'parfevalOnAll');
assert(temoin.n == 0, 'la mort d''une copie n''atteint pas l''appelant');
rmpath(dossierObjets);

%% -------------------------------------------- ce que l'appelant retrouve
% Une variable persistante le reste, que la boucle ou le bloc la lise,
% l'ecrive ou s'en serve comme temporaire.
delete(gcp('nocreate'));
parpool(1);
for mode = 1:5
    souvenir(mode);
    assert(isequal(souvenir(mode), [2 2]), 'persistante, mode %d', mode);
end

% L'ouvrier qui n'ecrit pas une variable garde la valeur de l'appelant.
for ouvriers = [1 3]
    delete(gcp('nocreate'));
    parpool(ouvriers);
    x = 5;
    y = 0;
    spmd
        if labindex > 1
            x = labindex;
        end
        y = x;
    end
    attendu = [{5}, num2cell(2:ouvriers)];
    assert(isequal(y, attendu) && isequal(x, attendu), 'spmd : ecrite sous condition');
end

% Une plage en colonne ne fait qu'un tour, comme pour « for » : la tranche
% que ce tour ecrit revient, objets compris.
delete(gcp('nocreate'));
parpool(1);
C = {containers.Map; containers.Map; containers.Map; containers.Map};
quatrieme = C{4};
parfor k = (1:3)'
    C(k) = {1; 2; 3};
end
assert(isequal(C(1:3), {1; 2; 3}) && C{4} == quatrieme, 'parfor sur une colonne');

% Le parametre d'une fonction anonyme n'est pas la variable du corps : e est
% une temporaire, et @(i) A(i) lit tout A.
clear e
v = zeros(1, 4);
parfor k = 1:4
    v(k) = sum(cellfun(@(e) e * 2, {1, 2}));
    try
        error('essai:arret', 'arret');
    catch e
        v(k) = v(k) + numel(e.message);
    end
end
assert(isequal(v, 11 * ones(1, 4)) && ~exist('e', 'var'), 'parfor : un parametre anonyme');
delete(gcp('nocreate'));
parpool(4);
A = 1:4;
parfor i = 1:4
    pause(0.01);
    A(i) = 10 * A(i) + sum(arrayfun(@(i) A(i), 1:4));
end
assert(isequal(A, [20 49 106 219]), 'parfor : @(i) A(i) lit hors de la tranche');

% Une boucle que MATLAB refuserait de classer ne rend rien non plus si elle
% echoue au milieu.
E = 1:5;
s = 0;
i = 42;
try
    parfor i = 1:5
        s = s + i;
        if i == 2
            E(i) = [];
        end
        if i == 3
            error('essai:arret', 'arret');
        end
    end
catch err
    assert(strcmp(err.identifier, 'essai:arret'));
end
assert(isequal(E, 1:5) && s == 0 && i == 42, 'non classable, et qui echoue');

% « system » n'attend pas la commande d'un autre fil, lancée par « system »
% ou par matlibre_executer_entree (une requête web) : la première commande
% attend un fichier que la seconde crée. Si la seconde attendait la première,
% celle-ci renoncerait au bout d'une minute et rendrait 1.
if ispc
    creer = @(nom) ['type nul > "' nom '"'];
    attendre = @(nom) ['(for /l %i in (1,1,60) do @if not exist "' nom '" ping -n 2 ' ...
                       '127.0.0.1 >nul) & if exist "' nom '" (exit 0) else (exit 1)'];
    puis = ' & ';
else
    creer = @(nom) ['touch ''' nom ''''];
    attendre = @(nom) sprintf(['n=0; while [ ! -f ''%s'' ] && [ $n -lt 600 ]; ' ...
                               'do sleep 0.1; n=$((n+1)); done; [ -f ''%s'' ]'], nom, nom);
    puis = '; ';
end
lanceurs = {@codeDe, @(commande) matlibre_executer_entree(commande, '')};
for k = 1:numel(lanceurs)
    dossierAttente = tempname;
    mkdir(dossierAttente);
    partie = fullfile(dossierAttente, 'partie');
    venue = fullfile(dossierAttente, 'venue');
    travail = parfeval(lanceurs{k}, 1, [creer(partie) puis attendre(venue)]);
    depart = tic;
    while ~isfile(partie) && toc(depart) < 60
        pause(0.01);
    end
    assert(isfile(partie), 'la premiere commande est partie');
    assert(codeDe(creer(venue)) == 0);
    assert(fetchOutputs(travail) == 0, 'la seconde commande a attendu la premiere (%d)', k);
    rmdir(dossierAttente, 's');
end

% Le tube par où passe un mot de passe ne va qu'à sa commande. Sous Windows,
% une commande de « system » lancée au même instant le recevait aussi, et le
% tenait ouvert : l'écriture à une commande qui ne lit rien ne finissait plus.
% Ici, celles de « system » attendent un fichier qui ne vient qu'après.
for k = 1:3
    dossierAttente = tempname;
    mkdir(dossierAttente);
    venue = fullfile(dossierAttente, 'venue');
    travaux = cell(1, 4);
    for m = 1:4
        travaux{m} = parfeval(@codeDe, 1, attendre(venue));
    end
    for m = 1:10
        assert(matlibre_executer_entree('exit 3', repmat('x', 1, 200000)) == 3);
    end
    assert(codeDe(creer(venue)) == 0);
    for m = 1:4
        assert(fetchOutputs(travaux{m}) == 0, 'le tube est alle a une autre commande');
    end
    rmdir(dossierAttente, 's');
end

%% ------------------------------------------------------ save simultanés
% Chaque ouvrier écrit son fichier : la date de l'en-tête et le contenu sont
% les siens.
dossierSave = tempname;
mkdir(dossierSave);
ecrits = false(1, 24);
parfor k = 1:24
    ecrits(k) = enregistrer(fullfile(dossierSave, sprintf('f%d.mat', k)), k);
end
assert(all(ecrits), 'save depuis plusieurs ouvriers');
rmdir(dossierSave, 's');

delete(gcp('nocreate'));
disp('parallele : toutes les verifications passent');

function juste = enregistrer(fichier, valeur)
    save(fichier, 'valeur');
    relu = load(fichier);
    f = fopen(fichier);
    entete = fread(f, 116, 'uint8=>char')';
    fclose(f);
    date = regexp(entete, 'Created on: \w+ \w+ +\d+ \d\d:\d\d:\d\d \d{4}', 'once');
    juste = isequal(relu.valeur, valeur) && ~isempty(date);
end

function code = codeDe(commande)
    [code, ~] = system(commande);
end

function y = carreLocal(x)
    y = x ^ 2;
end

function r = recursionParallele(n)
    r = recursionParallele(n + 1);
end

function r = souvenir(mode)
    persistent cache n
    if isempty(cache) || ~isKey(cache, sprintf('mode%d', mode))
        cache = containers.Map({sprintf('mode%d', mode)}, {0});
        n = 0;
    end
    switch mode
        case 1
            parfor k = 1:1
                v = cache.Count;
            end
        case 2
            spmd
                v = cache.Count;
            end
        case 3
            parfor k = 1:1
                n = 7;
            end
        case 4
            parfor k = 1:1
                cache = containers.Map;
            end
        case 5
            avant = n;
            parfor k = 1:2
                n = n + k;
            end
            assert(n == avant + 3, 'une persistante en reduction');
            n = avant;
    end
    n = n + 1;
    cache(sprintf('mode%d', mode)) = cache(sprintf('mode%d', mode)) + 1;
    r = [n, cache(sprintf('mode%d', mode))];
end

function r = oublierVoisin(o)
    o.voisin = [];
    r = 1;
end

function [o, meme] = incrementerRendre(o)
    table = containers.Map({'o'}, {o});
    o.incrementer();
    meme = table('o') == o && o.n == 1;
end
