# Systeme, chemin et aide

Fonctions natives du groupe `systeme`.

## `addpath`

```
ADDPATH  Ajoute un dossier au chemin de recherche.
    ADDPATH(D) ajoute D en tête du chemin : les fonctions qui s'y trouvent
    deviennent appelables.
    ADDPATH(D,'-end') l'ajoute à la fin.

    Syntaxe
       addpath(dossier)
       addpath(dossier,'-end')

    Exemples
       d = tempdir;
       addpath(d);
       rmpath(d);

    Voir aussi RMPATH, PATH, WHICH, REHASH.
```

## `beep`

```
BEEP  Émet un signal sonore.
    BEEP ON et BEEP OFF autorisent ou interdisent le signal.

    Syntaxe
       beep
       beep on
       beep off

    Exemples
       beep off
       beep

    Voir aussi DISP, WARNING, PAUSE.
```

## `cd`

```
CD  Change de dossier.
    CD(CHEMIN) va dans le dossier donné.
    CD .. remonte d'un cran.
    P = CD rend le dossier courant sans en changer.
    AVANT = CD(CHEMIN) change de dossier et rend celui d'où l'on vient,
    ce qui évite de le noter séparément avant de se déplacer.

    Syntaxe
       cd(chemin)
       cd ..
       p = cd
       avant = cd(chemin)

    Exemples
       avant = pwd;
       cd(tempdir);
       cd(avant);

       avant = cd(tempdir);           % les deux d'un coup
       cd(avant);

    Voir aussi PWD, DIR, LS, ADDPATH.
```

## `clc`

```
CLC  Efface la fenêtre de commandes.
    CLC vide l'affichage ; les variables, elles, ne bougent pas — c'est
    CLEAR qui les efface.

    Syntaxe
       clc

    Exemples
       clc

    Voir aussi CLEAR, CLOSE, HOME, DIARY.
```

## `clear`

```
CLEAR  Efface des variables de l'espace de travail.
    CLEAR efface tout.
    CLEAR A B efface les variables nommées. Un nom de fonction décharge
    la fonction : ses variables persistantes repartent de zéro au
    prochain appel.
    CLEAR ALL efface aussi les fonctions en cache et leurs variables
    persistantes ; CLEAR FUNCTIONS, les fonctions seules.
    CLEAR CLASSES efface les variables, les fonctions et les définitions
    de classes : les valeurs par défaut des propriétés et les constantes,
    évaluées une fois par classe, se réévaluent au prochain usage.
    CLEAR NOMDECLASSE oublie la seule classe nommée, et celles qui en
    dérivent.
    Une fonction que MLOCK garde en mémoire, et ses variables
    persistantes, restent : MUNLOCK d'abord.

    Syntaxe
       clear
       clear a b
       clear nomDeFonction
       clear nomDeClasse
       clear all
       clear functions
       clear classes

    Exemples
       aEffacer = 1;
       clear aEffacer
       exist('aEffacer','var')        % 0

    Voir aussi CLC, WHO, WHOS, EXIST, MLOCK.
```

## `computer`

```
COMPUTER  Nom de la plate-forme.
    COMPUTER rend 'GLNXA64', 'MACA64', 'PCWIN64'… selon le système.
    [NOM,TAILLE,ORDRE] = COMPUTER rend aussi le plus grand nombre
    d'éléments d'un tableau, 2^48-1, et l'ordre des octets : 'L' quand
    l'octet de poids faible vient d'abord, 'B' sinon.
    COMPUTER('arch') rend l'architecture : 'glnxa64', 'maca64', 'win64'.

    Syntaxe
       nom = computer
       [nom,taille] = computer
       [nom,taille,ordre] = computer
       architecture = computer('arch')

    Exemples
       computer
       ispc || isunix || ismac
       [~, taille] = computer;
       taille == 2^48 - 1                 % 1

    Voir aussi ISPC, ISUNIX, ISMAC, VERSION.
```

## `copyfile`

```
COPYFILE  Copie un fichier.
    COPYFILE(SOURCE,CIBLE) copie ; [OK,MSG] = COPYFILE(...) rend un compte
    rendu au lieu d'une erreur.

    Syntaxe
       copyfile(source,cible)
       [ok,msg] = copyfile(source,cible)

    Exemples
       a = fullfile(tempdir, 'a.txt');
       b = fullfile(tempdir, 'b.txt');
       fid = fopen(a,'w'); fprintf(fid,'x'); fclose(fid);
       copyfile(a, b);
       isfile(b)
       delete(a); delete(b);

    Voir aussi MOVEFILE, DELETE, ISFILE.
```

## `delete`

```
DELETE  Supprime un fichier ou un objet.
    DELETE(NOM) efface le fichier ; le motif '*.txt' en efface plusieurs.
    DELETE(H) supprime un objet graphique, ou un objet « handle » : sa
    méthode delete s'exécute s'il en a une, puis aucune de ses copies ne
    vaut plus rien (ISVALID rend faux). Le supprimer de nouveau ne fait
    rien.
    La méthode delete d'un objet « handle » s'exécute aussi d'elle-même
    quand sa dernière référence disparaît : CLEAR, une autre valeur, la fin
    de la fonction. Celles des superclasses suivent. Elle n'a qu'un argument,
    l'objet, et pas de sortie ; Sealed ou Static, elle n'est appelée que par
    DELETE(H).

    Syntaxe
       delete(nom)
       delete(h)

    Exemples
       f = fullfile(tempdir, 'essai.txt');
       fid = fopen(f, 'w'); fprintf(fid, 'x'); fclose(fid);
       delete(f);
       isfile(f)                      % 0

    Voir aussi RMDIR, ISFILE, DIR, MOVEFILE, ISVALID, CLEAR.
```

## `diary`

```
DIARY  Enregistre la session dans un fichier.
    DIARY(NOM) ajoute à la fin du fichier NOM ce qui s'écrit dans la
    fenêtre de commande : les commandes tapées, sans l'invite, et leur
    affichage, avertissements et erreurs compris ; les figures n'y vont
    pas, ni ce que capture EVALC. DIARY OFF l'arrête, DIARY ON le reprend
    dans le même fichier, « diary » du dossier courant si l'on n'en a pas
    donné ; DIARY sans argument bascule de l'un à l'autre.

    get(0,'Diary') rend 'on' ou 'off', et get(0,'DiaryFile') le nom du
    fichier. Un nom relatif se lit depuis le dossier courant à chaque
    reprise. Fermer le journal avant de lire le fichier.

    Syntaxe
       diary
       diary on
       diary off
       diary(nom)

    Exemples
       f = [tempname '.txt'];
       diary(f)
       disp('ceci est enregistré')
       diary off
       isfile(f)    % 1
       delete(f)

    Voir aussi FPRINTF, EVALC, DISP.
```

## `dir`

```
DIR  Contenu d'un dossier.
    DIR rend la liste du dossier courant, sous forme d'un tableau de
    structures : champs name, folder, bytes, isdir.
    DIR(MOTIF) filtre : dir('*.m').

    Syntaxe
       s = dir
       s = dir(motif)

    Exemples
       fichiers = dir;
       isstruct(fichiers)
       fieldnames(fichiers)
       nombreM = numel(dir('*.m'));

    Voir aussi LS, PWD, EXIST, ISFOLDER, FULLFILE.
```

## `doc`

```
DOC  Documentation d'une fonction.
    DOC NOM affiche l'aide détaillée — la même que HELP, dans la
    présentation longue.

    Syntaxe
       doc nom

    Exemples
       doc fft
       doc('plot');

    Voir aussi HELP, LOOKFOR, WHICH, TYPE.
```

## `dos`

```
DOS  Exécute une commande de l'invite, sous Windows.
    [ETAT,SORTIE] = DOS(COMMANDE) rend le code de retour et la sortie.

    Syntaxe
       etat = dos(commande)
       [etat,sortie] = dos(commande)

    Exemples
       if ispc
           [etat, sortie] = dos('echo bonjour');
       end

    Voir aussi SYSTEM, UNIX, ISPC.
```

## `edit`

```
EDIT  Ouvre un fichier dans l'editeur.
    EDIT ouvre un script neuf, Untitled.m, qui n'est pas enregistre.
    EDIT F ouvre le fichier F : un chemin, ou le nom d'un script, d'une
    fonction ou d'une classe du dossier courant ou du chemin de recherche.
    S'il n'existe pas, le bureau demande s'il faut le creer.
    Il faut le bureau de MatLibre : dans la console seule, EDIT le dit.

    Syntaxe
       edit
       edit fichier
       edit fichier1 ... fichierN

    Exemples
       try, edit linspace, catch, end     % l'editeur s'ouvre, dans le bureau
       exist('edit')                      % 5

    Voir aussi OPENVAR, WHICH, TYPE, RUN.
```

## `exit`

```
EXIT  Quitte MatLibre ; synonyme de QUIT.

    Syntaxe
       exit

    Exemples
       % exit                              % ferme la session

    Voir aussi QUIT, CLEAR, DIARY.
```

## `fileparts`

```
FILEPARTS  Découpe un chemin.
    [DOSSIER,NOM,EXT] = FILEPARTS(CHEMIN) sépare le dossier, le nom et
    l'extension — point compris.

    Syntaxe
       [dossier,nom,ext] = fileparts(chemin)

    Exemples
       [d,n,e] = fileparts('/tmp/essai.m');
       n
       e                              % '.m'
       [~,nom] = fileparts('rapport.pdf');

    Voir aussi FULLFILE, FILESEP, EXIST, DIR.
```

## `filesep`

```
FILESEP  Séparateur de chemin du système : « / » ou « \ ».

    Syntaxe
       s = filesep

    Exemples
       filesep
       ['dossier' filesep 'fichier']  % mais FULLFILE est préférable

    Voir aussi FULLFILE, FILEPARTS, PATHSEP.
```

## `fullfile`

```
FULLFILE  Assemble un chemin avec le bon séparateur.
    FULLFILE(A,B,...) colle les morceaux avec « / » ou « \ » selon le
    système, sans jamais en doubler un, sauf au début. Un « . » au milieu
    s'efface, « .. » reste. Une cellule ou un tableau de chaînes donne un
    chemin par élément ; ceux qui ont plusieurs éléments ont la même taille.

    Syntaxe
       chemin = fullfile(a,b,...)

    Exemples
       fullfile('dossier', 'fichier.txt')
       fullfile(tempdir, 'essai.mat')
       fullfile('a', 'b', 'c.m')
       fullfile('a', {'b.m', 'c.m'})

    Voir aussi FILEPARTS, FILESEP, PATHSEP, EXIST.
```

## `getenv`

```
GETENV  Lit une variable d'environnement.
    GETENV(NOM) rend sa valeur, ou le texte vide si elle n'existe pas.

    Syntaxe
       v = getenv(nom)

    Exemples
       setenv('MATLIBRE_ESSAI', 'oui');
       getenv('MATLIBRE_ESSAI')
       isempty(getenv('VARIABLE_QUI_NEXISTE_PAS'))

    Voir aussi SETENV, ISENV, UNSETENV, SYSTEM, COMPUTER.
```

## `getpid`

```
GETPID  Numéro du processus courant.

    Syntaxe
       p = getpid

    Exemples
       p = getpid;
       p > 0

    Voir aussi SYSTEM, COMPUTER, GETENV.
```

## `graphics_toolkit`

```
GRAPHICS_TOOLKIT  Le moteur de rendu graphique employé.
    GRAPHICS_TOOLKIT rend le nom du moteur qui dessine les figures. C'est
    le nom d'Octave ; MatLibre le garde pour que les scripts qui
    l'interrogent ne s'arrêtent pas. Le rendu se fait en SVG, un format
    vectoriel qu'aucune bibliothèque externe n'est nécessaire pour
    produire.

    Syntaxe
       nom = graphics_toolkit

    Exemples
       graphics_toolkit       % 'svg'
       strcmp(graphics_toolkit(), 'svg')      % vrai

    Voir aussi FIGURE, PRINT, SAVEAS, PLOT.
```

## `help`

```
HELP  Aide d'une fonction.
    HELP NOM affiche l'aide de la fonction NOM : sa syntaxe, ce qu'elle
    fait, des exemples et les fonctions voisines.
    T = HELP(NOM) rend ce texte au lieu de l'afficher.
    HELP seul rappelle les commandes d'orientation.

    Syntaxe
       help nom
       help('nom')
       t = help('nom')

    Exemples
       help fft
       help gca
       t = help('sort');

    Voir aussi DOC, LOOKFOR, WHICH, VER, IDE.
```

## `isenv`

```
ISENV  Dit si une variable d'environnement existe.
    ISENV(NOMS) rend vrai pour chaque élément de NOMS, un texte, un tableau
    de chaînes ou une cellule de textes, qui nomme une variable
    d'environnement ; le résultat a les dimensions de NOMS.

    Syntaxe
       tf = isenv(noms)

    Exemples
       setenv('MATLIBRE_ESSAI', '42');
       isenv(["MATLIBRE_ESSAI" "VARIABLE_QUI_NEXISTE_PAS"])

    Voir aussi UNSETENV, SETENV, GETENV.
```

## `isfile`

```
ISFILE  Le chemin désigne-t-il un fichier.

    Syntaxe
       tf = isfile(chemin)

    Exemples
       isfile(tempdir)                % 0 — c'est un dossier
       f = fullfile(tempdir,'x.txt');
       fid = fopen(f,'w'); fclose(fid);
       isfile(f)                      % 1
       delete(f);

    Voir aussi ISFOLDER, EXIST, DIR.
```

## `isfolder`

```
ISFOLDER  Le chemin désigne-t-il un dossier.

    Syntaxe
       tf = isfolder(chemin)

    Exemples
       isfolder(tempdir)              % 1
       isfolder('n''existe pas')      % 0

    Voir aussi ISFILE, EXIST, MKDIR, DIR.
```

## `ismac`

```
ISMAC  Tourne-t-on sous macOS.

    Syntaxe
       tf = ismac

    Exemples
       ismac
       if ismac, disp('macOS'); end

    Voir aussi ISPC, ISUNIX, COMPUTER.
```

## `ispc`

```
ISPC  Tourne-t-on sous Windows.

    Syntaxe
       tf = ispc

    Exemples
       ispc
       if ispc, sep = '\'; else, sep = '/'; end
       isequal(sep, filesep)

    Voir aussi ISUNIX, ISMAC, COMPUTER, FILESEP.
```

## `isunix`

```
ISUNIX  Tourne-t-on sous Linux ou macOS.

    Syntaxe
       tf = isunix

    Exemples
       isunix
       ispc + isunix                  % l'un ou l'autre

    Voir aussi ISPC, ISMAC, COMPUTER.
```

## `isvalid`

```
ISVALID  L'objet existe-t-il encore.
    B = ISVALID(H) rend vrai si l'objet « handle » H n'a pas été supprimé
    par DELETE ; B a la taille de H. Lire une propriété d'un objet
    supprimé lève « Invalid or deleted object. ».

    Syntaxe
       B = isvalid(H)

    Exemples
       h = plot(1:3);
       isvalid(h)                     % 1
       delete(h)
       isvalid(h)                     % 0
       close

    Voir aussi DELETE, ISGRAPHICS, ISHANDLE.
```

## `lookfor`

```
LOOKFOR  Cherche un mot dans la première ligne d'aide des fonctions.
    LOOKFOR MOT liste les fonctions dont le résumé contient le mot : c'est
    ainsi qu'on trouve une fonction dont on ignore le nom.

    Syntaxe
       lookfor mot

    Exemples
       lookfor fourier
       lookfor('inverse');

    Voir aussi HELP, DOC, WHICH, EXIST.
```

## `ls`

```
LS  Liste les fichiers d'un dossier.
    LS affiche le dossier courant ; S = LS le rend en texte.
    LS(MOTIF) filtre.

    Syntaxe
       ls
       s = ls
       ls(motif)

    Exemples
       s = ls;
       ischar(s) || iscell(s)

    Voir aussi DIR, PWD, CD, EXIST.
```

## `matlibre_aide_structuree`

```
matlibre_aide_structuree  Aide decoupee en sections.
```

## `matlibre_dossier_prive`

```
MATLIBRE_DOSSIER_PRIVE  Dossier temporaire réservé à l'utilisateur.
    D = MATLIBRE_DOSSIER_PRIVE() crée, sous un nom neuf, un dossier que
    seul l'utilisateur peut ouvrir (droits 0700), et en rend le chemin.
    WEBREAD et WEBWRITE y posent le corps d'un envoi et la réponse ; à
    l'appelant de l'effacer. Interne à la boîte à outils.

    Syntaxe
       d = matlibre_dossier_prive()

    Exemples
       d = matlibre_dossier_prive();
       isfolder(d)    % 1
       rmdir(d)

    Voir aussi TEMPNAME, MKDIR, MATLIBRE_EXECUTER_ENTREE.
```

## `matlibre_executable`

```
matlibre_executable  Chemin de l'interpreteur en cours.
```

## `matlibre_executer_entree`

```
MATLIBRE_EXECUTER_ENTREE  Commande qui lit un texte sur son entrée.
    CODE = MATLIBRE_EXECUTER_ENTREE(COMMANDE,TEXTE) lance COMMANDE, lui
    donne TEXTE sur son entrée standard et rend son code de retour. Une
    ligne de commande se lit par ps, de tout utilisateur de la machine ;
    son entrée, non : c'est par là que WEBREAD passe un mot de passe à
    curl. Interne à la boîte à outils.

    Syntaxe
       code = matlibre_executer_entree(commande, texte)

    Exemples
       code = matlibre_executer_entree('exit 3', 'un texte que nul ne lit');
       code    % 3

    Voir aussi SYSTEM, WEBREAD, MATLIBRE_DOSSIER_PRIVE.
```

## `matlibre_fonctions`

```
matlibre_fonctions  Liste des fonctions natives et de leur groupe.
```

## `matlibre_inspecteur`

```
matlibre_inspecteur  Ouvre ou ferme l'inspecteur de donnees du bureau.
```

## `matlibre_minuterie`

```
matlibre_minuterie  Range, lance et arrete les minuteries de timer.
```

## `matlibre_persistantes`

```
matlibre_persistantes  Lit ou remet les variables persistantes d'une fonction.
```

## `matlibre_racine`

```
matlibre_racine  Dossier racine des toolboxes.
```

## `maxNumCompThreads`

```
MAXNUMCOMPTHREADS  Nombre de fils de calcul utilisés.
    N = MAXNUMCOMPTHREADS rend le nombre courant.
    MAXNUMCOMPTHREADS(N) le fixe.

    Syntaxe
       n = maxNumCompThreads
       maxNumCompThreads(n)

    Exemples
       n = maxNumCompThreads;
       n >= 1

    Voir aussi PARPOOL, NUMLABS, MEMORY.
```

## `memory`

```
MEMORY  Mémoire disponible.
    MEMORY affiche l'état ; S = MEMORY le rend en structure.

    Syntaxe
       memory
       s = memory

    Exemples
       s = memory;
       isstruct(s)

    Voir aussi WHOS, CLEAR, COMPUTER.
```

## `mexext`

```
MEXEXT  Extension des fichiers MEX de la plate-forme.

    Syntaxe
       e = mexext

    Exemples
       mexext
       ischar(mexext)

    Voir aussi COMPUTER, VERSION, MEX.
```

## `mfilename`

```
MFILENAME  Nom du fichier en cours d'exécution.
    MFILENAME rend le nom sans extension du script ou de la fonction qui
    l'appelle, et le texte vide à l'invite. Dans un script lancé par une
    fonction, c'est le nom du script.
    MFILENAME('fullpath') rend le chemin complet, sans extension.

    Syntaxe
       nom = mfilename
       chemin = mfilename('fullpath')

    Exemples
       nom = mfilename;
       ischar(nom)

    Voir aussi WHICH, INPUTNAME, DBSTACK, EXIST.
```

## `mislocked`

```
MISLOCKED  Dit si mlock garde une fonction en mémoire.
    TF = MISLOCKED(FUN) rend vrai si la fonction ou le script FUN est
    verrouillé. TF = MISLOCKED, écrit dans un fichier de code, le dit du
    fichier en cours.

    Syntaxe
       tf = mislocked(fun)
       tf = mislocked

    Exemples
       mislocked('plot')              % false

    Voir aussi MLOCK, MUNLOCK, CLEAR.
```

## `mkdir`

```
MKDIR  Crée un dossier.
    MKDIR(D) crée le dossier D, avec ses parents au besoin ; MKDIR(P, D) le
    crée dans P. Un dossier qui existe vaut un avertissement, un échec une
    erreur. [OK,MESSAGE,IDENTIFIANT] = MKDIR(...) en rend compte à la
    place : OK est vrai si le dossier est créé ou existait déjà.

    Syntaxe
       mkdir(dossier)
       mkdir(parent,dossier)
       [ok,message,identifiant] = mkdir(dossier)

    Exemples
       d = fullfile(tempdir, 'essaiMatLibre');
       mkdir(d);
       isfolder(d)
       rmdir(d);

    Voir aussi RMDIR, ISFOLDER, DIR, DELETE.
```

## `mlock`

```
MLOCK  Garde en mémoire la fonction en cours.
    MLOCK, écrit dans un fichier de code, y verrouille la fonction qui
    s'exécute : CLEAR ne la décharge plus, et ses variables persistantes
    gardent leur valeur. MUNLOCK lève le verrou.

    Syntaxe
       mlock

    Exemples
       d = tempname; mkdir(d);
       f = fopen(fullfile(d, 'compteAide.m'), 'w');
       fprintf(f, 'function n = compteAide\n%s\n', ...
               'persistent k; mlock; if isempty(k), k = 0; end; k = k+1; n = k;');
       fclose(f); addpath(d);
       compteAide(); clear compteAide
       compteAide()                   % 2
       mislocked('compteAide')        % true
       munlock('compteAide'); clear compteAide
       compteAide()                   % 1
       munlock('compteAide'); rmpath(d);

    Voir aussi MUNLOCK, MISLOCKED, CLEAR.
```

## `more`

```
MORE  Pagination de l'affichage.
    MORE ON coupe l'affichage page par page, MORE OFF le laisse défiler.

    Syntaxe
       more on
       more off

    Exemples
       more off

    Voir aussi DIARY, DISP, FORMAT.
```

## `movefile`

```
MOVEFILE  Déplace ou renomme un fichier.

    Syntaxe
       movefile(source,cible)
       [ok,msg] = movefile(source,cible)

    Exemples
       a = fullfile(tempdir, 'a.txt');
       b = fullfile(tempdir, 'b.txt');
       fid = fopen(a,'w'); fprintf(fid,'x'); fclose(fid);
       movefile(a, b);
       isfile(a)                      % 0
       delete(b);

    Voir aussi COPYFILE, DELETE, DIR.
```

## `munlock`

```
MUNLOCK  Lève le verrou posé par mlock.
    MUNLOCK(FUN) rend à CLEAR la fonction ou le script de nom FUN.
    MUNLOCK, écrit dans un fichier de code, vise le fichier en cours.

    Syntaxe
       munlock(fun)
       munlock

    Exemples
       munlock('plot')
       mislocked('plot')              % false

    Voir aussi MLOCK, MISLOCKED, CLEAR.
```

## `openvar`

```
OPENVAR  Ouvre une variable dans l'editeur de variables.
    OPENVAR(NOM) montre la variable NOM dans un tableau dont les cases se
    changent. NOM est un texte : openvar('A'), ou openvar A. Il peut designer
    une partie de la variable : openvar('s.mesures{2}').
    Une variable qui n'existe pas est une erreur. Il faut le bureau de
    MatLibre : dans la console seule, OPENVAR le dit.

    Syntaxe
       openvar(nom)
       openvar nom

    Exemples
       aVoir = magic(4);
       try, openvar('aVoir'), catch, end  % l'editeur s'ouvre, dans le bureau
       exist('aVoir')                     % 1

    Voir aussi WHOS, EDIT, DISP.
```

## `path`

```
PATH  Chemin de recherche.
    PATH affiche le chemin ; P = PATH le rend en texte, les dossiers
    séparés par PATHSEP.
    PATH(NEWPATH) remplace le chemin par NEWPATH.
    PATH(OLDPATH,NEWFOLDER) ajoute NEWFOLDER en fin de chemin, et
    PATH(NEWFOLDER,OLDPATH) en tête ; un dossier qui y était déjà s'y
    déplace. NEWFOLDER est l'argument qui a le moins de dossiers.
    P = PATH(...) rend le nouveau chemin.

    Syntaxe
       path
       p = path
       path(newpath)
       path(oldpath,newfolder)
       path(newfolder,oldpath)
       p = path(...)

    Exemples
       p = path;
       dossiers = strsplit(p, pathsep);
       numel(dossiers) > 0
       ancien = path;
       nouveau = path(ancien, tempdir);
       path(ancien);
       strcmp(path, ancien)      % true

    Voir aussi ADDPATH, RMPATH, PATHSEP, WHICH, REHASH.
```

## `pathsep`

```
PATHSEP  Séparateur des dossiers dans le chemin de recherche.
    PATHSEP rend « : » sous Unix et « ; » sous Windows.

    Syntaxe
       s = pathsep

    Exemples
       pathsep
       dossiers = strsplit(path, pathsep);
       numel(dossiers) >= 1

    Voir aussi PATH, FILESEP, ADDPATH, FULLFILE.
```

## `pwd`

```
PWD  Dossier courant.
    PWD rend le chemin du dossier courant.

    Syntaxe
       p = pwd

    Exemples
       p = pwd;
       ischar(p)
       cd(p);                         % on y reste

    Voir aussi CD, DIR, FULLFILE, WHAT.
```

## `quit`

```
QUIT  Quitte MatLibre.
    QUIT ferme la session ; EXIT en est le synonyme.

    Syntaxe
       quit
       exit

    Exemples
       % quit                         % ferme la session

    Voir aussi EXIT, CLEAR, DIARY.
```

## `rehash`

```
REHASH  Reconstruit l'index des fonctions du chemin.
    REHASH fait relire les dossiers du chemin : un fichier qu'on vient
    d'écrire devient appelable sans redémarrer. Une classe dont le fichier
    a changé se relit ; les autres restent chargées, avec leurs valeurs
    par défaut déjà évaluées.

    Syntaxe
       rehash

    Exemples
       rehash

    Voir aussi ADDPATH, PATH, WHICH, EXIST.
```

## `rmdir`

```
RMDIR  Supprime un dossier.
    RMDIR(D) supprime le dossier s'il est vide.
    RMDIR(D,'s') le supprime avec son contenu. Un échec lève une erreur ;
    [OK,MESSAGE,IDENTIFIANT] = RMDIR(...) en rend compte à la place.

    Syntaxe
       rmdir(dossier)
       rmdir(dossier,'s')
       [ok,message,identifiant] = rmdir(dossier)

    Exemples
       d = fullfile(tempdir,'aSupprimer');
       mkdir(d);
       rmdir(d);
       isfolder(d)                    % 0

    Voir aussi MKDIR, DELETE, ISFOLDER, DIR.
```

## `rmpath`

```
RMPATH  Retire un dossier du chemin de recherche.

    Syntaxe
       rmpath(dossier)

    Exemples
       d = tempdir;
       addpath(d);
       rmpath(d);

    Voir aussi ADDPATH, PATH, WHICH.
```

## `setenv`

```
SETENV  Écrit une variable d'environnement.
    SETENV(NOM, VALEUR) la crée ou remplace sa valeur. SETENV(NOM) lui donne
    une valeur vide ; sous Windows, cela l'efface. SETENV(NOM, missing)
    l'efface partout, comme UNSETENV.

    Syntaxe
       setenv(nom,valeur)
       setenv(nom)

    Exemples
       setenv('MATLIBRE_ESSAI', '42');
       str2double(getenv('MATLIBRE_ESSAI'))

    Voir aussi GETENV, ISENV, UNSETENV, SYSTEM.
```

## `system`

```
SYSTEM  Exécute une commande du système.
    [ETAT,SORTIE] = SYSTEM(COMMANDE) rend le code de retour et la sortie.

    Syntaxe
       etat = system(commande)
       [etat,sortie] = system(commande)

    Exemples
       [etat, sortie] = system('echo bonjour');
       etat                           % 0
       strtrim(sortie)

    Voir aussi DOS, UNIX, GETENV, COMPUTER.
```

## `tempdir`

```
TEMPDIR  Dossier des fichiers temporaires du système.

    Syntaxe
       d = tempdir

    Exemples
       d = tempdir;
       isfolder(d)

    Voir aussi TEMPNAME, FULLFILE, MKDIR.
```

## `tempname`

```
TEMPNAME  Nom de fichier temporaire, unique.

    Syntaxe
       f = tempname

    Exemples
       f = tempname;
       isfile(f)                      % 0 — il n'existe pas encore

    Voir aussi TEMPDIR, FULLFILE, FOPEN.
```

## `type`

```
TYPE  Affiche le contenu d'un fichier.
    TYPE NOM affiche le fichier, comme « cat » d'un terminal.

    Syntaxe
       type nom

    Exemples
       f = fullfile(tempdir,'t.m');
       fid = fopen(f,'w'); fprintf(fid,'a = 1;\n'); fclose(fid);
       type(f)
       delete(f);

    Voir aussi FILEREAD, DIR, WHICH, EDIT.
```

## `unix`

```
UNIX  Exécute une commande du shell, sous Linux et macOS.
    [ETAT,SORTIE] = UNIX(COMMANDE) rend le code de retour et la sortie.

    Syntaxe
       etat = unix(commande)
       [etat,sortie] = unix(commande)

    Exemples
       if isunix
           [etat, sortie] = unix('echo bonjour');
           strtrim(sortie)
       end

    Voir aussi SYSTEM, DOS, ISUNIX, GETENV.
```

## `unsetenv`

```
UNSETENV  Efface une variable d'environnement.
    UNSETENV(NOMS) efface les variables que nomment les éléments de NOMS, un
    texte, un tableau de chaînes ou une cellule de textes. Une variable qui
    n'existe pas est ignorée.

    Syntaxe
       unsetenv(noms)

    Exemples
       setenv('MATLIBRE_ESSAI', '42');
       unsetenv('MATLIBRE_ESSAI')
       isenv('MATLIBRE_ESSAI')

    Voir aussi ISENV, SETENV, GETENV.
```

## `ver`

```
VER  Versions installées.
    VER affiche la version du noyau et des toolboxes ; S = VER les rend en
    structure.

    Syntaxe
       ver
       s = ver

    Exemples
       s = ver;
       isstruct(s)

    Voir aussi VERSION, COMPUTER, WHICH.
```

## `version`

```
VERSION  Version de MatLibre.

    Syntaxe
       v = version

    Exemples
       version
       ischar(version)

    Voir aussi VER, COMPUTER, MEXEXT.
```

## `which`

```
WHICH  Où se trouve une fonction.
    WHICH NOM affiche le chemin du fichier qui définit NOM, ou signale
    une fonction native.
    S = WHICH(NOM) rend ce chemin.
    WHICH NOM -all liste toutes les définitions visibles : c'est ainsi
    qu'on trouve un masquage.

    Syntaxe
       which nom
       s = which('nom')
       which nom -all

    Exemples
       which fft
       which butter

    Voir aussi EXIST, PATH, HELP, TYPE.
```

## `who`

```
WHO  Liste les variables de l'espace de travail.
    WHO affiche les noms ; C = WHO les rend en cellule.

    Syntaxe
       who
       c = who

    Exemples
       uneVariable = 1;
       c = who;
       any(strcmp(c, 'uneVariable'))

    Voir aussi WHOS, CLEAR, EXIST.
```

## `whos`

```
WHOS  Liste les variables avec leur taille, leur memoire et leur classe.
    WHOS decrit les variables de l'espace de travail, par ordre
    alphabetique : nom, taille, octets, classe et attributs (global,
    persistent, sparse, complex).
    WHOS VAR1 VAR2 ... ne garde que celles-la ; « * » vaut n'importe quels
    caracteres. WHOS -REGEXP EXPR1 ... garde celles qui suivent une des
    expressions regulieres.
    WHOS GLOBAL decrit l'espace global, WHOS -FILE F le contenu d'un fichier
    MAT.
    S = WHOS(...) rend une structure de champs name, size, bytes, class,
    global, sparse, complex, nesting et persistent.
    La memoire d'un objet handle n'est pas comptee.

    Syntaxe
       whos
       whos var1 ... varN
       whos -regexp expr1 ... exprN
       whos global
       whos -file fichier
       s = whos(...)

    Exemples
       uneMatrice = magic(4);
       s = whos('uneMat*');
       s.name                             % 'uneMatrice'
       s.bytes                            % 128
       isequal(s.size, [4 4])             % 1

    Voir aussi WHO, CLEAR, CLASS, SIZE, OPENVAR.
```

