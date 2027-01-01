%% test_systeme : dossiers, variables d'environnement, journal
% mkdir, rmdir, setenv, isenv, unsetenv, diary : ce que disent leurs pages.
disp('--- systeme ---');

%% ------------------- mkdir et rmdir
base = tempname;
[fait, message, identifiant] = mkdir(base);
assert(islogical(fait) && fait && isempty(message) && isempty(identifiant), 'mkdir');
[fait, message, identifiant] = mkdir(base);
assert(fait && strcmp(message, 'Directory already exists.') && ...
       strcmp(identifiant, 'MATLAB:MKDIR:DirectoryExists'), 'mkdir sur un dossier qui existe');
assert(contains(evalc('mkdir(base)'), 'Warning: Directory already exists.'), ...
       'sans sortie, un avertissement');
assert(isempty(evalc('mkdir(base, ''sous'')')) && isfolder(fullfile(base, 'sous')), ...
       'mkdir(parent, dossier)');
fichier = fullfile(base, 'fichier');
fclose(fopen(fichier, 'w'));
[fait, message, identifiant] = mkdir(fichier, 'x');
assert(~fait && ~isempty(message) && ~isempty(identifiant), 'mkdir qui échoue');
assert(leve(@() mkdir(fichier, 'x')), 'sans sortie, une erreur');
[fait, message] = mkdir(base, repmat('a', 1, 300));
assert(~fait && ~isempty(message), 'un nom trop long se refuse');
[fait, message, identifiant] = rmdir(base);
assert(~fait && contains(message, 'must be empty') && ...
       strcmp(identifiant, 'MATLAB:RMDIR:DirectoryNotRemoved'), 'rmdir d''un dossier plein');
assert(leve(@() rmdir(base)), 'rmdir sans sortie');
[fait, message] = rmdir(base, 's');
assert(fait && isempty(message) && ~isfolder(base), 'rmdir(d, ''s'')');

%% ------------------- l'environnement
setenv('MATLIBRE_ESSAI_ENV', 'valeur')
assert(strcmp(getenv('MATLIBRE_ESSAI_ENV'), 'valeur') && isenv('MATLIBRE_ESSAI_ENV'), 'setenv');
assert(isequal(isenv(["MATLIBRE_ESSAI_ENV", "MATLIBRE_ABSENTE"]), [true false]), 'isenv');
assert(isequal(isenv({'MATLIBRE_ESSAI_ENV'; 'MATLIBRE_ABSENTE'}), [true; false]), 'sa forme');
unsetenv('MATLIBRE_ESSAI_ENV')
assert(~isenv('MATLIBRE_ESSAI_ENV') && isempty(getenv('MATLIBRE_ESSAI_ENV')), 'unsetenv');
unsetenv(["MATLIBRE_ESSAI_ENV", "MATLIBRE_ABSENTE"])
setenv('MATLIBRE_ESSAI_ENV', 'valeur')
setenv('MATLIBRE_ESSAI_ENV', missing)
assert(~isenv('MATLIBRE_ESSAI_ENV'), 'setenv(nom, missing)');

%% ------------------- diary
nom = [tempname '.txt'];
assert(strcmp(get(0, 'Diary'), 'off'), 'pas de journal');
diary(nom)
assert(strcmp(get(0, 'Diary'), 'on') && strcmp(get(groot, 'DiaryFile'), nom), 'diary(nom)');
disp('un')
cache = evalc('disp(''cache'')');
warning('MatLibre:essai:journal', 'averti')
diary off
disp('deux')
diary on
disp('trois')
diary
assert(strcmp(get(0, 'Diary'), 'off'), 'diary bascule');
assert(strcmp(fileread(nom), sprintf('un\nWarning: averti\ntrois\n')), 'le texte du journal');
delete(nom)
assert(leve(@() diary(fullfile(nom, 'absent.txt'))), 'un journal qu''on ne peut ouvrir');
assert(strcmp(get(0, 'Diary'), 'off'), 'reste fermé');
diary(nom)
assert(leve(@() diary(fullfile(tempname, 'absent', 'x.txt'))), 'pendant un autre journal');
disp('suite')
diary off
diary on    % reprend le même fichier
diary off
assert(strcmp(fileread(nom), sprintf('suite\n')), 'le journal en cours continue');
delete(nom)

%% ------------------- [c{1:0}] = f() : aucune cible
[aucune{1:0}] = disp('sans sortie');
assert(iscell(aucune) && isempty(aucune), 'une liste vide de cibles');
assert(isempty(relayer(@() disp('relayé'))), '[varargout{1:nargout}] sans sortie');
c = cell(1, 2);
[a, c{1:2}] = deal(1, 2, 3);
assert(a == 1 && isequal(c, {2, 3}), 'une variable et une liste de cibles');
[~, c{:}] = deal(4, 5, 6);
assert(isequal(c, {5, 6}), '« ~ » et une liste de cibles');
[a, c{1:0}] = size(ones(3, 1));
assert(isequal(a, [3 1]) && isequal(c, {5, 6}), 'une variable et une liste vide');
c{find([0 0 0])} = 7;
assert(isequal(c, {5, 6}), 'un indice vide n''écrit rien');

% fullfile : des cellules et des chaînes, et ce que dit sa page.
b = filesep;
chemin = @(varargin) strjoin(varargin, b);
assert(isequal(fullfile('a', {'b'; 'c'}), {chemin('a', 'b'); chemin('a', 'c')}), 'une cellule');
assert(isequal(fullfile('a', {'b', 'c'}, {'d', 'e'}), ...
               {chemin('a', 'b', 'd'), chemin('a', 'c', 'e')}), 'deux cellules');
assert(isequal(fullfile({'a'}, 'b', {'c', 'd'}), {chemin('a', 'b', 'c'), chemin('a', 'b', 'd')}), ...
       'une cellule d''un élément');
assert(iscell(fullfile({'a'}, 'b')) && isequal(size(fullfile('a', {})), [0 0]), 'sa taille');
r = fullfile('a', ["b", "c"]);
assert(isstring(r) && isequal(r, string({chemin('a', 'b'), chemin('a', 'c')})), 'des chaînes');
assert(isstring(fullfile("a", 'b')) && ischar(fullfile('a', 'b')), 'la classe');
assert(leve(@() fullfile({'a', 'b'}, {'a', 'b', 'c'})) && leve(@() fullfile()), 'les refus');
assert(strcmp(fullfile([b 'f1'], [b b 'f2' b b]), [b chemin('f1', 'f2') b]), ...
       'les séparateurs du milieu se réduisent, pas ceux des bouts');
assert(strcmp(fullfile([b 'f1'], ['.' b 'f2'], ['..' b 'f3' b '.']), ...
              [b chemin('f1', 'f2', '..', 'f3', '.')]), '« . » s''efface, sauf à la fin');
assert(strcmp(fullfile([b b], 's', 'u'), [b b chemin('s', 'u')]), 'le début reste');
assert(strcmp(fullfile('a', 'b', filesep), [chemin('a', 'b') b]), 'un séparateur final');
assert(strcmp(fullfile('a', '', 'b'), chemin('a', 'b')), 'un morceau vide');

disp('systeme : toutes les verifications passent');

function oui = leve(f)
oui = false;
try
    f();
catch
    oui = true;
end
end

function r = relayer(f)
transmettre(f)
r = [];
end

function varargout = transmettre(f)
[varargout{1:nargout}] = f();
end
