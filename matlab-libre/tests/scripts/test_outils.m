% test_outils.m — profileur, points d'arrêt, pile d'appels.
% Les nombres vérifiés ici sont des comptages exacts : nombre d'appels,
% passages par ligne, points d'arrêt posés. Les durées, elles, ne sont
% comparées qu'entre elles (le temps propre ne peut pas dépasser le total).
disp('--- outils ---');
addpath(fullfile(fileparts(mfilename('fullpath')), 'outils'));

%% ------------------------------------------------------------- profileur
profile off
profile clear
etat = profile('status');
assert(strcmp(etat.ProfilerStatus, 'off'));

profile on
etat = profile('status');
assert(strcmp(etat.ProfilerStatus, 'on'));
valeur = profChaud(200);
profile off

info = profile('info');
t = info.FunctionTable;
assert(~isempty(t));

% Les comptages sont exacts : 200 appels à profInterne, un à profChaud.
nomTrouve = @(nom) find(strcmp(nom, {t.FunctionName}), 1);
i1 = nomTrouve('profInterne');
assert(~isempty(i1));
assert(t(i1).NumCalls == 200);
i2 = nomTrouve('profChaud');
assert(~isempty(i2));
assert(t(i2).NumCalls == 1);
i3 = nomTrouve('sqrt');
assert(~isempty(i3));
assert(t(i3).NumCalls == 200);

% Le temps propre ne dépasse jamais le temps total.
for k = 1:numel(t)
    assert(t(k).SelfTime <= t(k).TotalTime + 1e-9);
end
% Le total de profChaud englobe celui de profInterne.
assert(t(i2).TotalTime >= t(i1).TotalTime - 1e-9);

% Passages ligne à ligne : la ligne du corps de profInterne est vue 200 fois.
lignes = matlibre_profil_lignes('profInterne');
assert(~isempty(lignes));
assert(any(lignes(:, 2) == 200));

% Le profil se vide.
profile clear
info = profile('info');
assert(isempty(info.FunctionTable));

%% ----------------------------------------------------------- points d'arrêt
dbclear all
etat = dbstatus();
assert(isempty(etat));

dbstop('profChaud', 4);
etat = dbstatus();
assert(numel(etat) == 1);
assert(strcmp(etat(1).name, 'profChaud'));
assert(etat(1).line == 4);

dbstop('profInterne', 3);
assert(numel(dbstatus()) == 2);

% Poser deux fois la même ligne ne la duplique pas.
dbstop('profInterne', 3);
assert(numel(dbstatus()) == 2);

dbclear('profInterne');
etat = dbstatus();
assert(numel(etat) == 1);
assert(strcmp(etat(1).name, 'profChaud'));

dbclear all
assert(isempty(dbstatus()));

% La forme commande, celle de la fiche : « dbstop in f at 3 » passe le
% numéro en texte, '3', qu'on prenait pour son code de caractère (51).
dbstop in profChaud at 4
etat = dbstatus();
assert(numel(etat) == 1 && etat(1).line == 4);
dbclear in profChaud at 4
assert(isempty(dbstatus()));
try
    dbstop('in', 'profChaud', 'at', 'quatre');
    assert(false, 'un numéro de ligne illisible doit être refusé');
catch e
    assert(strcmp(e.identifier, 'MATLAB:dbstop:InvalidInput'));
end

% Condition mémorisée telle quelle.
dbstop('in', 'profChaud', 'at', 4, 'if', 'k > 10');
etat = dbstatus();
assert(isequal(etat(1).expression, {'k > 10'}) && isempty(etat(1).cond));
dbclear all

% La structure de dbstatus : une colonne, un élément par fichier — « line :
% vector of breakpoint line numbers » —, puis un par condition ; dbstop la
% reprend.
dbstop in profChaud at 9
dbstop in profChaud at 4 if k > 10
dbstop if caught error essai:un
dbstop if error
etat = dbstatus;
assert(isequal(size(etat), [3 1]) && isequal(fieldnames(etat), {'name'; 'file'; 'line'; ...
       'anonymous'; 'expression'; 'cond'; 'identifier'}));
assert(isequal(etat(1).line, [4 9]) && isequal(etat(1).expression, {'k > 10', ''}) && ...
       isequal(etat(1).anonymous, [0 0]));
assert(isequal({etat.cond}, {'', 'error', 'caught error'}) && isempty(etat(2).identifier) && ...
       isequal(etat(3).identifier, {'essai:un'}));
affiche = evalc('dbstatus');
assert(contains(affiche, 'Breakpoints for profChaud are on lines  4, 9.') && ...
       contains(affiche, sprintf('Stop if error.\n')) && ...
       contains(affiche, 'Stop if caught error essai:un.'), affiche);
assert(numel(dbstatus('profChaud')) == 1, '« the error breakpoint is not listed »');
dbclear if caught error essai:un
dbclear if error
assert(numel(dbstatus) == 1);
dbclear all
dbstop(etat);
assert(isequal(dbstatus, etat), 'dbstop(b) repose ce que dbstatus a rendu');
dbclear all
% « fichier>fonction », ou « at fonction » : ceux de la fonction locale.
dossierLocales = tempname();
mkdir(dossierLocales);
fclose(fopenEtEcrire(fullfile(dossierLocales, 'dbgLocales.m'), ...
       sprintf('function dbgLocales\nx = 1;\nend\n\nfunction suite\ny = 2;\nend\n')));
addpath(dossierLocales);
dbstop in dbgLocales
dbstop in dbgLocales>suite
dbstop in dbgLocales at suite
etat = dbstatus('dbgLocales');
assert(isequal(etat.line, [2 6]), mat2str(etat.line));
etat = dbstatus('dbgLocales>suite');
assert(isequal(etat.line, 6));
assert(isempty(dbstatus('dbgLocales>absente')));
dbclear in dbgLocales>absente
dbclear in dbgLocales>suite
etat = dbstatus;
assert(isequal(etat.line, 2));
dbstop in dbgLocales at suite
dbclear in dbgLocales at suite
dbclear in dbgLocales>dbgLocales
assert(isempty(dbstatus));
rmpath(dossierLocales);
rmdir(dossierLocales, 's');
for refus = {{'if', 'naninf'}, 'MatLibre:dbstop:condition'
             {'if', 'jamais'}, 'MATLAB:dbstop:InvalidInput'
             {'in', 'fichierQuiNExistePas'}, 'MATLAB:dbstop:InvalidInput'
             {}, 'MATLAB:minrhs'}'
    try
        dbstop(refus{1}{:});
        assert(false, 'un point d''arrêt impossible doit être refusé');
    catch e
        assert(strcmp(e.identifier, refus{2}), e.identifier);
    end
end

%% ----------------------------- un script lancé d'une fonction sait où il est
% « mfilename returns […] the name of the file in which the function call
% occurs » : le script, et non la fonction qui le lance. DBSTACK et la pile
% d'une erreur le nomment aussi, qu'il soit lancé par son nom ou par RUN.
dossierPile = tempname();
mkdir(fullfile(dossierPile, 'private'));
ecrirePile = @(nom, texte) fclose(fopenEtEcrire(fullfile(dossierPile, nom), texte));
ecrirePile('pileScript.m', sprintf(['vuNom = mfilename; vuPrive = pilePrivee;\n' ...
    'vuPile = dbstack;\nif casser\n    error(''essai:pile'', ''voulue'');\nend\n']));
ecrirePile('pileLocale.m', sprintf(['vuNom = nomLocal; vuPrive = 0;\nvuPile = dbstack;\n' ...
    'function n = nomLocal\nn = mfilename;\nend\n']));
ecrirePile(fullfile('private', 'pilePrivee.m'), sprintf('function y = pilePrivee\ny = 7;\nend\n'));
ecrirePile('pileBouge.m', sprintf('cd(ailleursPile);\n'));
addpath(dossierPile);
for parRun = [false true]
    [n, p, d] = lancerPile(parRun, false, 'pileScript');
    assert(strcmp(n, 'pileScript') && p == 7, 'mfilename et le dossier private du script');
    assert(isequal({d(1:2).name}, {'pileScript', 'test_outils>lancerPile'}) && d(1).line == 2);
    n = lancerPile(parRun, false, 'pileLocale');
    assert(strcmp(n, 'pileLocale'), n);
    try
        lancerPile(parRun, true, 'pileScript');
        assert(false);
    catch e
        assert(strcmp(e.stack(1).name, 'pileScript') && e.stack(1).line == 4);
        assert(strcmp(e.stack(2).name, 'test_outils>lancerPile'), e.stack(2).name);
    end
end
% « If the script itself changes folders, then run does not revert to the
% original folder ».
avantPile = pwd;
ailleursPile = tempdir;
run(fullfile(dossierPile, 'pileBouge.m'));
ensuitePile = pwd;
cd(ailleursPile);
assert(strcmp(ensuitePile, pwd), 'run laisse le dossier où le script est allé');
cd(avantPile);
rmpath(dossierPile);
rmdir(dossierPile, 's');

%% --------------------------------------------------------------- dbstack
pile = dbstack();
assert(isstruct(pile) || isempty(pile));
% Chaque cadre dit sa ligne, hors du debogueur aussi (elle valait 0).
assert(isempty(pile) || pile(1).line > 0, 'dbstack rend la ligne');
% L'exemple de la page : ce que dbstack affiche depuis une fonction locale.
dossierPile = tempname; mkdir(dossierPile);
fid = fopen(fullfile(dossierPile, 'pileEssai.m'), 'w');
fprintf(fid, ['function varargout = pileEssai(varargin)\n[varargout{1:nargout}] = ' ...
              'locale(varargin{:});\nend\n\nfunction varargout = locale(varargin)\n' ...
              '[varargout{1:nargout}] = dbstack(varargin{:});\nend\n']);
fclose(fid);
addpath(dossierPile);
lignes = strsplit(evalc('pileEssai'), newline);
assert(isequal(lignes(1:2), {'In pileEssai>locale (line 6)', 'In pileEssai (line 2)'}), ...
       'dbstack affiche la pile');
lignes = strsplit(evalc('pileEssai(1)'), newline);
assert(strcmp(lignes{1}, 'In pileEssai (line 2)'), 'dbstack(n)');
[pile, rang] = pileEssai('-completenames', 1);
assert(strcmp(pile(1).name, 'pileEssai') && pile(1).line == 2 && rang == 1 && ...
       strcmp(pile(1).file, fullfile(dossierPile, 'pileEssai.m')) && size(pile, 2) == 1, ...
       '[s, i] = dbstack(''-completenames'', n)');
rmpath(dossierPile); rmdir(dossierPile, 's');

%% -------------------------------------------------------------- mfilename
assert(strcmp(mfilename(), 'test_outils'));
assert(~isempty(strfind(mfilename('fullpath'), 'test_outils')));

%% ------------------------------------- fiches d'aide des fonctions natives
% L'aide d'une fonction native tenait en une ligne, la ou MATLAB donne la
% syntaxe, la description, des exemples et les fonctions voisines. Les
% fiches vivent dans toolbox/aide/*.txt ; ce qui suit verifie qu'elles
% arrivent bien jusqu'a « help ».
aideFft = help('fft');
assert(~isempty(strfind(aideFft, 'Syntaxe')));
assert(~isempty(strfind(aideFft, 'Exemples')));
assert(~isempty(strfind(aideFft, 'Voir aussi')));
assert(~isempty(strfind(aideFft, 'Y = fft(X,n)')));

% « doc » ne rend pas de texte — comme sous MATLAB, il ouvre la
% documentation. A la console, il l'imprime, mise en page : titre
% souligne, sections nommees, renvois en fin de page.
sortieDoc = evalc('doc sort');
assert(~isempty(strfind(sortieDoc, 'SORT')));
assert(~isempty(strfind(sortieDoc, '====')));
assert(~isempty(strfind(sortieDoc, 'Syntaxe')));
assert(~isempty(strfind(sortieDoc, 'Exemples')));
assert(~isempty(strfind(sortieDoc, 'Voir aussi')));
assert(~isempty(strfind(sortieDoc, 'Fonction native')));
% Un nom inconnu le dit, sans lever d'erreur.
sortieInconnue = evalc('doc nomQuiNExistePas');
assert(~isempty(strfind(sortieInconnue, 'not found')));

% Une fonction sans fiche garde sa ligne d'enregistrement : rien ne
% disparait, l'aide riche s'ajoute la ou elle existe.
aideCourte = help('cumsum');
assert(~isempty(aideCourte));

% Les fiches nommees ci-dessous sont celles qu'on consulte le plus : elles
% doivent toutes porter une syntaxe et un exemple.
attendues = {'zeros', 'ones', 'size', 'sum', 'max', 'sort', 'find', ...
             'fft', 'ifft', 'plot', 'subplot', 'gca', 'gcf', 'sprintf', ...
             'strsplit', 'strcmp', 'regexp', 'inv', 'mldivide', 'norm', ...
             'error', 'fopen', 'help', 'rng', 'linspace', 'unique', ...
             'cellfun', 'interp1', 'polyfit', 'roots', 'diff', 'repmat'};
for k = 1:numel(attendues)
    fiche = help(attendues{k});
    if isempty(strfind(fiche, 'Syntaxe')) || isempty(strfind(fiche, 'Exemple'))
        fprintf('fiche incomplete : %s\n', attendues{k});
    end
    assert(~isempty(strfind(fiche, 'Syntaxe')));
    assert(~isempty(strfind(fiche, 'Exemple')));
    assert(~isempty(strfind(fiche, 'Voir aussi')));
end

%% ------------------------- verifierValeurs lit les valeurs annoncees
% L'outil compare ce qu'annoncent les commentaires d'un exemple a ce que
% rend la ligne : nombres a la precision ecrite, tableaux, textes. Une
% fiche factice porte des annonces justes et deux fausses ; seules les
% fausses doivent ressortir.
racineDepot = fileparts(fileparts(fileparts(mfilename('fullpath'))));
addpath(fullfile(racineDepot, 'outils'));
dossierFiche = tempname();
mkdir(dossierFiche);
fid = fopen(fullfile(dossierFiche, 'ficheFactice__.m'), 'w');
fprintf(fid, '%s\n', ...
    'function y = ficheFactice__(x)', ...
    '%FICHEFACTICE__ Fiche dont deux annonces sont fausses.', ...
    '%   Exemple :', ...
    '%      ficheFactice__(2)             % 4', ...
    '%      ficheFactice__(pi)            % 6.2832', ...
    '%      ficheFactice__([1 2 3])       % [2 4 6]', ...
    '%      ficheFactice__([1; 2])        % [2 4] : orientation libre', ...
    '%      ficheFactice__([1 2; 3 4])    % [2 4; 6 8]', ...
    '%      ficheFactice__([NaN Inf])     % [NaN Inf]', ...
    '%      ficheFactice__(0.25)          % 0.5000', ...
    '%      ficheFactice__([1 2 3])       % [2 4 7]', ...
    '%      ficheFactice__([1 2; 3 4])    % [2 6; 4 8]', ...
    '%', ...
    '%   Voir aussi PLUS.', ...
    '    y = 2 * x;', ...
    'end');
fclose(fid);
addpath(dossierFiche);
% Un ecart fait echouer l'outil : c'est ce qui arrete la batterie.
refuseValeurs = '';
try
    evalc('verifierValeurs(''ficheFactice__'')');
catch err
    refuseValeurs = err.identifier;
end
assert(strcmp(refuseValeurs, 'MatLibre:verifierValeurs:Ecarts'));
% Les deux annonces fausses, et elles seules, sont relevees.
journalValeurs = evalc('try, verifierValeurs(''ficheFactice__''); catch, end');
rmpath(dossierFiche);
rmdir(dossierFiche, 's');
assert(numel(strfind(journalValeurs, 'ECART')) == 2);
assert(~isempty(strfind(journalValeurs, 'annonce [2 4 7]')));
assert(~isempty(strfind(journalValeurs, 'annonce [2 6; 4 8]')));
assert(~isempty(strfind(journalValeurs, '9 valeurs comparees, 2 ecarts')));
disp('verifierValeurs : ok');

disp('outils : toutes les verifications passent');

function fid = fopenEtEcrire(fichier, texte)
fid = fopen(fichier, 'w');
fwrite(fid, texte);
end

function [vuNom, vuPrive, vuPile] = lancerPile(parRun, casser, quoi) %#ok<INUSL>
if parRun
    run(quoi);
elseif strcmp(quoi, 'pileScript')
    pileScript;
else
    pileLocale;
end
end
