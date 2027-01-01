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
