# deboguage

Fonctions natives du groupe `deboguage`.

## `dbclear`

```
DBCLEAR  Retire des points d'arrêt.
    DBCLEAR ALL les retire tous, conditions comprises.
    DBCLEAR IN fichier retire ceux d'un fichier, DBCLEAR IN fichier AT ligne
    un seul, DBCLEAR IN fichier>fonction ceux d'une fonction locale.
    DBCLEAR IF condition retire ceux que DBSTOP IF condition a posés ; un
    identifiant, à la suite, n'en retire qu'un.

    Syntaxe
       dbclear all
       dbclear in fichier
       dbclear in fichier at ligne
       dbclear in fichier>fonction
       dbclear if error
       dbclear if error identifiant

    Exemples
       dbclear all
       dbstop if error
       dbstop if caught error
       dbclear if error
       s = dbstatus;
       s.cond                       % 'caught error'
       dbclear all

    Voir aussi DBSTOP, DBSTATUS.
```

## `dbcont`

```
DBCONT  Reprend l'exécution après un point d'arrêt.

    Syntaxe
       dbcont

    Exemples
       % À l'invite « K>> » : dbcont reprend jusqu'au prochain arrêt.
       disp('dbcont s''emploie à l''arrêt');

    Voir aussi DBSTOP, DBSTEP, DBQUIT.
```

## `dbquit`

```
DBQUIT  Abandonne le débogage et rend la main à l'invite.
    Ni le fichier arrêté ni ceux qui l'ont lancé ne vont au bout, et rien
    n'est rendu. Les points d'arrêt restent.

    Syntaxe
       dbquit

    Exemples
       % À l'invite « K>> » : dbquit abandonne l'exécution en cours.
       disp('dbquit s''emploie à l''arrêt');

    Voir aussi DBSTOP, DBCONT, DBSTEP.
```

## `dbstack`

```
DBSTACK  Pile des appels.
    DBSTACK affiche les appels en cours, du plus profond au plus haut, un
    par ligne : « In fichier>fonction (line 5) ». DBSTACK(N) laisse de côté
    les N premiers. S = DBSTACK(...) les rend dans une structure M×1, champs
    file, name et line ; [S,I] = DBSTACK(...) rend aussi le rang de l'espace
    de travail courant, toujours 1 ici, faute de dbup. Le champ file est le
    chemin entier du fichier, avec ou sans l'option '-completenames'.

    Syntaxe
       dbstack
       dbstack(n)
       dbstack(..., '-completenames')
       [s,i] = dbstack(...)

    Exemples
       s = dbstack;
       isstruct(s)

    Voir aussi DBSTOP, DBSTEP, MFILENAME, ERROR.
```

## `dbstatus`

```
DBSTATUS  Liste les points d'arrêt posés.
    DBSTATUS les affiche tous, DBSTATUS fichier ceux d'un fichier,
    DBSTATUS fichier>fonction ceux d'une fonction locale ;
    '-completenames' écrit les chemins entiers.
    S = DBSTATUS les rend dans une structure en colonne : un élément par
    fichier — name, file, line, un vecteur, et expression, les conditions —,
    puis un par condition de DBSTOP IF — cond et identifier. DBSTOP(S) les
    repose.

    Syntaxe
       dbstatus
       dbstatus fichier
       dbstatus -completenames
       s = dbstatus

    Exemples
       dbclear all
       dbstop if error
       dbstatus
       s = dbstatus;
       size(s)                      % [1 1]
       dbclear all
       numel(dbstatus)              % 0

    Voir aussi DBSTOP, DBCLEAR.
```

## `dbstep`

```
DBSTEP  Avance d'une ligne dans le débogueur.
    DBSTEP exécute la ligne courante et s'arrête à la suivante, sans
    s'arrêter aux points posés dans les fonctions qu'elle appelle ;
    DBSTEP N en exécute N.
    DBSTEP IN entre dans l'appel ; DBSTEP OUT en sort.

    Syntaxe
       dbstep
       dbstep n
       dbstep in
       dbstep out

    Exemples
       % À l'invite « K>> » d'un point d'arrêt :
       %   dbstep        % ligne suivante
       %   dbstep in     % entrer dans l'appel
       disp('dbstep s''emploie à l''arrêt');

    Voir aussi DBSTOP, DBCONT, DBQUIT, DBSTACK, KEYBOARD.
```

## `dbstop`

```
DBSTOP  Pose un point d'arrêt.
    DBSTOP IN fichier AT ligne arrête avant cette ligne ; sans ligne, avant
    la première instruction du fichier. « fichier>locale » désigne une
    fonction locale. Le fichier peut être une fonction ou un script, quel que
    soit ce qui le lance.
    DBSTOP IN fichier AT ligne IF expression n'arrête que si l'expression,
    lue dans l'espace de travail de la ligne, est vraie.
    DBSTOP IF ERROR arrête à une erreur que rien n'attrape, DBSTOP IF CAUGHT
    ERROR à une erreur née dans un TRY, DBSTOP IF WARNING à un
    avertissement ; un identifiant de message, à la suite, ne retient que
    celui-là.
    DBSTOP(B) repose les arrêts qu'a rendus B = DBSTATUS.

    Syntaxe
       dbstop in fichier
       dbstop in fichier at ligne
       dbstop in fichier at ligne if expression
       dbstop if error
       dbstop if error identifiant
       dbstop if caught error
       dbstop if warning
       dbstop(b)

    Exemples
       dbclear all
       dbstop if error
       dbstop if warning MATLAB:monAvis
       s = dbstatus;
       {s.cond}                     % {'error','warning'}
       dbclear all

    Voir aussi DBCLEAR, DBSTATUS, DBSTEP, DBCONT, DBQUIT, KEYBOARD.
```

## `keyboard`

```
KEYBOARD  Rend la main à l'utilisateur au milieu d'un programme.
    KEYBOARD suspend l'exécution et donne l'invite « K>> » : on inspecte
    et modifie les variables, puis DBCONT reprend.

    Syntaxe
       keyboard

    Exemples
       % Posé dans un script, « keyboard » ouvre l'invite « K>> ».
       disp('keyboard suspend le programme là où il est écrit');

    Voir aussi DBSTOP, DBCONT, DBQUIT, INPUT.
```

## `matlibre_profil_lignes`

```
matlibre_profil_lignes  Passages ligne a ligne d'une fonction.
```

## `profile`

```
PROFILE  Profileur : où passe le temps.
    PROFILE ON démarre la mesure, PROFILE OFF l'arrête.
    PROFILE VIEWER affiche le classement des fonctions.
    S = PROFILE('info') rend le relevé en structure.
    PROFILE CLEAR efface les mesures.

    Syntaxe
       profile on
       profile off
       profile viewer
       s = profile('info')

    Exemples
       profile on
       for k = 1:100, y = fft(randn(1,64)); end
       profile off
       s = profile('info');
       isstruct(s)
       profile clear

    Voir aussi TIC, TOC, DBSTOP, KEYBOARD.
```

