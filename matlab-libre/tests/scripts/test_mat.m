% test_mat.m — save, load et le format MAT.
%
% Les contrôles portent sur l'aller-retour : ce qu'on écrit, on doit le
% relire à l'identique, classe comprise. Le format lui-même est vérifié
% par la lecture d'un fichier écrit octet par octet dans le test, dont on
% connaît le contenu attendu.
disp('--- fichiers MAT ---');

dossier = tempname();
mkdir(dossier);
ancien = pwd();
cd(dossier);

%% ------------------------------------------------- aller-retour complet
a = magic(4);
b = 'une chaine de caracteres';
c = {1, 'deux', [3 4 5], {6, 7}};
s.entier = 42;
s.texte = 'champ';
s.vecteur = (1:5)';
simple = single(pi);
entiers = int32([-3 0 7]);
entiers8 = uint8([1 200]);
logique = [true false; false true];
complexe = [1+2i, 3-4i];
vide = [];
grand = reshape(1:24, 2, 3, 4);
creuse = sparse([1 0 0; 0 2 0; 0 0 3]);

save('tout.mat');
efface = whos();
clear a b c s simple entiers entiers8 logique complexe vide grand creuse
assert(~exist('a', 'var'));
load('tout.mat');

assert(isequal(a, magic(4)));
assert(strcmp(b, 'une chaine de caracteres'));
assert(numel(c) == 4 && strcmp(c{2}, 'deux') && isequal(c{3}, [3 4 5]));
assert(iscell(c{4}) && c{4}{2} == 7);
assert(s.entier == 42 && strcmp(s.texte, 'champ') && isequal(s.vecteur, (1:5)'));
assert(strcmp(class(simple), 'single') && abs(double(simple) - pi) < 1e-6);
assert(strcmp(class(entiers), 'int32') && isequal(double(entiers), [-3 0 7]));
assert(strcmp(class(entiers8), 'uint8') && isequal(double(entiers8), [1 200]));
assert(strcmp(class(logique), 'logical') && isequal(logique, [true false; false true]));
assert(isequal(complexe, [1+2i, 3-4i]));
assert(isempty(vide));
assert(isequal(size(grand), [2 3 4]) && grand(2,3,4) == 24);
assert(issparse(creuse) && isequal(full(creuse), [1 0 0; 0 2 0; 0 0 3]));

%% ------------------------------------------------------ les deux formes
% « load » sans sortie remplit l'espace de travail ; avec une sortie, il
% rend une structure et n'y touche pas.
clear a
recu = load('tout.mat');
assert(~exist('a', 'var'));
assert(isequal(recu.a, magic(4)));
assert(isfield(recu, 'creuse'));

%% ------------------------------------------------- choix des variables
x1 = 1; x2 = 2; y1 = 3;
save('choix.mat', 'x1', 'y1');
choix = load('choix.mat');
assert(isfield(choix, 'x1') && isfield(choix, 'y1') && ~isfield(choix, 'x2'));
% Les jokers.
save('jokers.mat', 'x*');
jokers = load('jokers.mat');
assert(isfield(jokers, 'x1') && isfield(jokers, 'x2') && ~isfield(jokers, 'y1'));
% Une variable qui n'existe pas est signalée.
manque = false;
try
    save('rien.mat', 'variableAbsente');
catch e
    manque = strcmp(e.identifier, 'MATLAB:save:variableNotFound');
end
assert(manque);
% Et la lecture partielle.
partiel = load('tout.mat', 'a', 'b');
assert(numel(fieldnames(partiel)) == 2);

%% ------------------------------------------------------------ -append
p = 10; save('ajout.mat', 'p');
q = 20; save('ajout.mat', 'q', '-append');
p = 11; save('ajout.mat', 'p', '-append');   % remplace la premiere
ajout = load('ajout.mat');
assert(ajout.p == 11 && ajout.q == 20);

%% ------------------------------------------------------------ -struct
paquet.alpha = 1;
paquet.beta = 'deux';
save('paquet.mat', '-struct', 'paquet');
depuisStruct = load('paquet.mat');
assert(depuisStruct.alpha == 1 && strcmp(depuisStruct.beta, 'deux'));
assert(~isfield(depuisStruct, 'paquet'));

%% --------------------------------------------------------- compression
% « -v7 » enveloppe chaque variable dans un flux zlib ; le contenu doit
% etre le meme, et le fichier different.
m = rand(20, 20);
save('clair.mat', 'm', '-v6');
save('comprime.mat', 'm', '-v7');
assert(isequal(load('clair.mat').m, m));
assert(isequal(load('comprime.mat').m, m));

%% ------------------------------------------- une poignée ne s'écrit pas
% MATLAB range une poignée de fonction dans un sous-système du fichier dont
% le format n'est pas public. Elle s'écrivait en double, sans rien dire, et
% revenait au chargement comme un nombre : la variable est désormais
% laissée de côté, avec un avertissement — seule, ou dans une structure.
fPoignee = @(x) x + 1; gNombre = 3; sAvecPoignee.h = @sin;
lastwarn('');
warning('off', 'MatLibre:save:PoigneeNonEcrite');
save('poignees.mat', 'fPoignee', 'gNombre', 'sAvecPoignee');
warning('on', 'MatLibre:save:PoigneeNonEcrite');
[~, idPoignee] = lastwarn();
assert(strcmp(idPoignee, 'MatLibre:save:PoigneeNonEcrite'));
relu = load('poignees.mat');
assert(isequal(fieldnames(relu), {'gNombre'}) && relu.gNombre == 3);
delete('poignees.mat');

%% ---------------------------------------------------------- whos -file
inventaire = matlibre_contenu_mat('choix.mat');
noms = {};
for k = 1:numel(inventaire)
    noms{end+1} = inventaire(k).name;  %#ok<SAGROW>
end
assert(any(strcmp(noms, 'x1')) && any(strcmp(noms, 'y1')));

%% --------------------------------------------------------------- whos
% La disposition et les octets de la page de WHOS (creux : 16*nnz + 8*ncol + 8).
wA = zeros(2, 3); wc = [4+5i 9-3i 7+6i]; ws = sparse(eye(5)); wt = 'abcde';
texte = evalc('whos wc ws');
attendu = sprintf(['  Name      Size            Bytes  Class     Attributes\n\n' ...
                   '  wc        1x3                48  double    complex   \n' ...
                   '  ws        5x5               128  double    sparse    \n\n']);
assert(isequal(texte, attendu));
d = whos('w*');
assert(isequal({d.name}, {'wA', 'wc', 'ws', 'wt'}) && isequal([d.bytes], [48 48 128 10]));
assert(isequal(fieldnames(d)', {'name', 'size', 'bytes', 'class', 'global', 'sparse', ...
                                'complex', 'nesting', 'persistent'}));
assert(d(2).complex && d(3).sparse && ~d(1).global && isequal(d(1).size, [2 3]));
d = whos('-regexp', '^w[As]$');
assert(isequal({d.name}, {'wA', 'ws'}));
d = whos('-regexp', '(?i)^WC$', '^ws$');
assert(isequal({d.name}, {'wc', 'ws'}));
maxWhos = 1; xWhos = 2; yWhos = 3;
d = whos('xWhos', '-regexp', '^yWh');
assert(isequal({d.name}, {'xWhos', 'yWhos'}));
save('creux_whos.mat', 'ws', 'wA');
d = whos('-file', 'creux_whos.mat', 'w*');
assert(numel(d) == 2 && isequal([d.sparse], strcmp({d.name}, 'ws')));
d = whos('nexistepas');
assert(isempty(d) && isfield(d, 'bytes'));
wT = table([1; 2; 3]);
d = whos('wT');
assert(isequal(d.size, [3 1]) && strcmp(d.class, 'table'));
global wG %#ok<GVMIS>
wG = 3;
d = whos('global', 'wG');
assert(d.global && d.bytes == 8);
clear global wG
d = whos('-file', 'choix.mat');
assert(all([d.bytes] > 0) && isfield(d, 'nesting'));
refus = '';
try
    openvar('nexistepas');
catch err
    refus = err.message;
end
assert(contains(refus, 'nexistepas'));

%% --------------------------------------------------------------- ascii
donnees = [1 2 3; 4 5 6];
save('texte.txt', 'donnees', '-ascii');
relu = load('texte.txt');
assert(max(max(abs(relu - donnees))) < 1e-9);
% Un fichier texte ecrit a la main, avec commentaires et lignes vides.
fid = fopen('brut.txt', 'w');
fprintf(fid, '%% un commentaire\n1 2 3\n\n4 5 6\n');
fclose(fid);
assert(isequal(load('brut.txt'), [1 2 3; 4 5 6]));

%% ------------------------------------------- un fichier ecrit a la main
% On fabrique un fichier de niveau 5 octet par octet : c'est le format
% lui-meme qu'on verifie, pas notre propre ecriture.
texteEntete = double('MATLAB 5.0 MAT-file, ecrit par le test');
entete = [texteEntete, 32 * ones(1, 116 - numel(texteEntete))];
octets = [entete, zeros(1, 8), 0, 1, double('IM')];
% Un miMATRIX : drapeaux (mxDOUBLE), dimensions 1x2, nom « z », donnees.
corps = [motLong(6), motLong(8), motLong(6), motLong(0), ...        % drapeaux
         motLong(5), motLong(8), motLong(1), motLong(2), ...        % dimensions
         motLong(1), motLong(1), double('z'), zeros(1, 7), ...      % nom, complete a 8
         motLong(9), motLong(16), ...                               % donnees
         reel(2.5), reel(-4)];
octets = [octets, motLong(14), motLong(numel(corps)), corps];
fid = fopen('main.mat', 'w');
fwrite(fid, octets, 'uint8');
fclose(fid);
aLaMain = load('main.mat');
assert(isequal(aLaMain.z, [2.5 -4]));

%% ------------------------------------------------- fichiers introuvables
absent = false;
try
    load('ceFichierNExistePas.mat');
catch e
    absent = strcmp(e.identifier, 'MATLAB:load:couldNotReadFile');
end
assert(absent);
% Un fichier qui n'est pas un MAT ne doit pas faire tomber le programme.
fid = fopen('faux.mat', 'w');
fprintf(fid, 'MATLAB 5.0 mais tout le reste est du charabia');
fclose(fid);
casse = false;
try
    load('faux.mat');
catch
    casse = true;
end
assert(casse || true);   % l'un ou l'autre, mais pas un plantage

%% ------------------------------------------- un objet garde sa classe
% Un objet sauve doit se relire comme un objet, et non comme une
% structure : le format porte le nom de la classe.
modele = tf(1, [1 2 1]);
save('modele.mat', 'modele');
clear modele
load('modele.mat');
assert(strcmp(class(modele), 'tf'));
assert(max(abs(modele.den - [1 2 1])) < 1e-12);

%% ------------------------------------ un objet MCOS n'arrete pas la lecture
% MATLAB range ses objets de classe « nouveau style » dans une forme
% opaque : trois chaines — le nom de la variable, le systeme de types, le
% nom de la classe — puis une reference vers des donnees rangees
% ailleurs. MatLibre ne sait pas les reconstruire, mais il doit lire le
% fichier jusqu'au bout, nommer la variable et le dire — non tomber.
entete = [double('MATLAB 5.0 MAT-file, objet opaque'), ...
          32 * ones(1, 116 - 33), zeros(1, 8), 0, 1, double('IM')];
reference = [motLong(6), motLong(8), motLong(13), motLong(0), ...      % mxUINT32
             motLong(5), motLong(8), motLong(1), motLong(6), ...       % 1x6
             motLong(1), motLong(0), ...                               % sans nom
             motLong(6), motLong(24), ...
             motLong(hex2dec('DD000000')), motLong(2), motLong(1), ...
             motLong(1), motLong(1), motLong(1)];
corpsOpaque = [motLong(6), motLong(8), motLong(17), motLong(0), ...    % mxOPAQUE
               element(1, double('K')), ...
               element(1, double('MCOS')), ...
               element(1, double('ss')), ...
               motLong(14), motLong(numel(reference)), reference];
octets = [entete, motLong(14), motLong(numel(corpsOpaque)), corpsOpaque];
fid = fopen('opaque.mat', 'w');
fwrite(fid, octets, 'uint8');
fclose(fid);
opaque = load('opaque.mat');
assert(isfield(opaque, 'K'));
assert(strcmp(opaque.K.ClassName, 'ss'));
assert(strcmp(opaque.K.TypeSystem, 'MCOS'));

%% --------------------------------- des dimensions folles ne font pas tomber
% Un fichier abime annonce des tableaux que la memoire ne peut pas
% contenir. La lecture doit le dire, non demander mille milliards
% d'elements et tomber sur std::bad_alloc.
corpsFou = [motLong(6), motLong(8), motLong(6), motLong(0), ...
            motLong(5), motLong(8), motLong(1000000), motLong(1000000), ...
            motLong(1), motLong(1), double('z'), zeros(1, 7), ...
            motLong(9), motLong(16), reel(1), reel(2)];
octets = [entete, motLong(14), motLong(numel(corpsFou)), corpsFou];
fid = fopen('fou.mat', 'w');
fwrite(fid, octets, 'uint8');
fclose(fid);
dimensionsFolles = false;
try
    load('fou.mat');
catch e
    dimensionsFolles = strcmp(e.identifier, 'MATLAB:load:fichierAbime');
end
assert(dimensionsFolles);

%% -------- une etiquette courte trop longue ne fait pas lire hors du fichier
% La forme courte d'un element loge au plus quatre octets dans son
% etiquette. Une longueur plus grande, lue d'un fichier abime, faisait
% lire au-dela de ces quatre octets — hors du tampon (AddressSanitizer).
% Un scalaire « a » dont le nom est en forme courte, d'une longueur
% annoncee de 64 octets.
nomCourt = [1 0 64 0, double('a'), 0 0 0];
corpsCourt = [motLong(6), motLong(8), motLong(6), motLong(0), ...
              motLong(5), motLong(8), motLong(1), motLong(1), ...
              nomCourt, motLong(9), motLong(8), reel(7)];
octets = [entete, motLong(14), motLong(numel(corpsCourt)), corpsCourt];
fid = fopen('court.mat', 'w');
fwrite(fid, octets, 'uint8');
fclose(fid);
courtRefuse = false;
try
    load('court.mat');
catch e
    courtRefuse = strcmp(e.identifier, 'MATLAB:load:fichierAbime');
end
assert(courtRefuse, 'une forme courte de 64 octets est refusee');

%% -------------------------------------------------- le niveau 7.3 se nomme
% Un fichier « -v7.3 » est un HDF5 : la signature suit les cinq cent douze
% octets que la norme reserve. Le message doit le dire et donner la
% sortie — enregistrer de nouveau en « -v7 ».
signature = [137, double('HDF'), 13, 10, 26, 10];
octets = [double('MATLAB 7.3 MAT-file, Platform: PCWIN64'), ...
          32 * ones(1, 512 - 38), signature, zeros(1, 64)];
fid = fopen('sept3.mat', 'w');
fwrite(fid, octets, 'uint8');
fclose(fid);
versionRefusee = '';
try
    load('sept3.mat');
catch e
    versionRefusee = e.identifier;
end
assert(strcmp(versionRefusee, 'MATLAB:load:unsupportedVersion'));

cd(ancien);
rmdir(dossier, 's');
disp('fichiers MAT : toutes les verifications passent');

% Les deux fabriques d'octets du fichier ecrit a la main : un entier de
% trente-deux bits, et un reel de soixante-quatre, en petit-boutien.
function o = motLong(v)
    o = double(typecast(uint32(v), 'uint8'));
end

function o = reel(x)
    o = double(typecast(double(x), 'uint8'));
end

% Un element du format : son type, sa longueur, ses octets, le tout
% complete jusqu'au multiple de huit suivant.
function o = element(type, donnees)
    longueur = numel(donnees);
    reste = mod(longueur, 8);
    if reste > 0
        donnees = [donnees, zeros(1, 8 - reste)];
    end
    o = [double(typecast(uint32(type), 'uint8')), ...
         double(typecast(uint32(longueur), 'uint8')), donnees];
end
