# Entrees, sorties et formatage

Fonctions natives du groupe `es`.

## `MException`

```
MEXCEPTION  Objet d'erreur : identifiant, message, causes, pile.
    E = MEXCEPTION(ID,FORMAT,...) construit l'erreur sans la lever.
    THROW(E) la lève. E.cause est la colonne des exceptions qu'ADDCAUSE y a
    rangées ; E.stack, une structure N×1 (file, name, line), le lieu de
    l'erreur d'abord, est vide tant que l'erreur n'est pas levée.
    MEXCEPTION.LAST est la dernière erreur que rien n'a attrapée, à la ligne
    de commande ; MEXCEPTION.LAST('reset') l'oublie.

    Syntaxe
       e = MException(id,format,...)
       throw(e)

    Exemples
       e = MException('Mon:id', 'valeur %d refusée', 7);
       e.identifier
       e.message
       try
           throw(e);
       catch f
           disp(f.message);
       end

    Voir aussi ERROR, THROW, RETHROW, ADDCAUSE, GETREPORT, TRY.
```

## `MException.last`

```
MEXCEPTION.LAST  La dernière erreur que rien n'a attrapée.
    E = MEXCEPTION.LAST rend la dernière erreur revenue jusqu'à la ligne de
    commande ; une erreur prise par un TRY n'en est pas une. Si aucune
    n'est venue, E a un identifiant et un message vides.
    MEXCEPTION.LAST('reset') l'oublie.

    Syntaxe
       e = MException.last
       MException.last('reset')

    Exemples
       MException.last('reset');
       e = MException.last;
       isempty(e.message)          % 1

    Voir aussi MEXCEPTION, GETREPORT, RETHROW, LASTERR.
```

## `addCause`

```
ADDCAUSE  Ajoute une cause à une exception.
    E = ADDCAUSE(E,CAUSE) range l'exception CAUSE au bout de E.cause. Le
    rapport de E les écrit toutes, sous « Caused by: ».

    Syntaxe
       e = addCause(e,cause)
       e = e.addCause(cause)

    Exemples
       e = MException('Mon:id', 'lecture impossible');
       e = addCause(e, MException('Mon:absent', 'fichier absent'));
       numel(e.cause)              % 1
       e.cause{1}.message          % 'fichier absent'

    Voir aussi MEXCEPTION, GETREPORT, THROW.
```

## `csvread`

```
CSVREAD  Lit une matrice dans un fichier CSV.

    Syntaxe
       A = csvread(nom)

    Exemples
       f = fullfile(tempdir,'c2.csv');
       csvwrite(f, magic(3));
       isequal(csvread(f), magic(3))
       delete(f);

    Voir aussi CSVWRITE, DLMREAD, READMATRIX.
```

## `csvwrite`

```
CSVWRITE  Écrit une matrice dans un fichier CSV.
    CSVWRITE(NOM,A) est DLMWRITE avec la virgule.

    Syntaxe
       csvwrite(nom,A)

    Exemples
       f = fullfile(tempdir,'c.csv');
       csvwrite(f, [1 2; 3 4]);
       csvread(f)
       delete(f);

    Voir aussi CSVREAD, DLMWRITE, WRITEMATRIX.
```

## `disp`

```
DISP  Affiche une valeur, sans son nom.
    DISP(X) affiche X. Contrairement à l'affichage automatique, DISP
    n'écrit pas « x = » devant, et rien du tout pour un tableau vide.

    Syntaxe
       disp(X)

    Exemples

       disp('bonjour')
       disp(pi)
       x = 42;
       disp(['x vaut ' num2str(x)])

    Voir aussi FPRINTF, SPRINTF, FORMAT, DISPLAY.
```

## `display`

```
DISPLAY  Affiche une valeur comme le fait l'invite.
    DISPLAY(X) écrit « x = ... », nom compris — c'est ce qu'appelle
    MATLAB quand on tape une expression sans point-virgule.

    Syntaxe
       display(x)

    Exemples
       x = 42;
       display(x)
       disp(x)                        % sans le nom

    Voir aussi DISP, FPRINTF, FORMAT.
```

## `dlmread`

```
DLMREAD  Lit une matrice dans un fichier texte.
    DLMREAD(NOM) lit un fichier séparé par des virgules ou des blancs.
    DLMREAD(NOM,SEP) impose le séparateur.

    Syntaxe
       A = dlmread(nom)
       A = dlmread(nom,sep)

    Exemples
       f = fullfile(tempdir,'m2.csv');
       dlmwrite(f, [1 2; 3 4]);
       dlmread(f)
       delete(f);

    Voir aussi DLMWRITE, CSVREAD, READMATRIX, TEXTSCAN.
```

## `dlmwrite`

```
DLMWRITE  Écrit une matrice dans un fichier texte, avec un séparateur.
    DLMWRITE(NOM,A) écrit A séparé par des virgules.
    DLMWRITE(NOM,A,SEP) impose le séparateur.

    Syntaxe
       dlmwrite(nom,A)
       dlmwrite(nom,A,sep)

    Exemples
       f = fullfile(tempdir,'m.csv');
       dlmwrite(f, magic(3));
       B = dlmread(f);
       isequal(B, magic(3))
       delete(f);

    Voir aussi DLMREAD, CSVWRITE, WRITEMATRIX, FPRINTF.
```

## `echotcpip`

```
ECHOTCPIP  Serveur TCP/IP qui renvoie ce qu'il reçoit.
    ECHOTCPIP("on",PORT) le démarre sur le port PORT, de 1 à 65535 ;
    ECHOTCPIP("off") l'arrête. Il tourne à côté du programme et sert à
    essayer TCPCLIENT sans autre machine.

    Syntaxe
       echotcpip("on",port)
       echotcpip("off")

    Exemples
       port = randi([20000 60000]);
       echotcpip("on", port)
       t = tcpclient("localhost", port);
       writeline(t, "echo this string.");
       readline(t)                    % "echo this string."
       clear t
       echotcpip("off")

    Voir aussi TCPCLIENT, TCPSERVER, READLINE, WRITELINE.
```

## `error`

```
ERROR  Lève une erreur et arrête l'exécution.
    ERROR(MESSAGE) lève une erreur portant ce message.
    ERROR(FORMAT,A,...) met le message en forme comme SPRINTF.
    ERROR(IDENTIFIANT,FORMAT,...) donne en plus un identifiant de la
    forme « composant:mnemonique », que TRY/CATCH peut examiner.
    ERROR(S), S une structure aux champs message, identifier ou stack, lève
    l'erreur qu'elle décrit, sa pile comprise.
    Avec un seul argument, le message s'écrit tel quel : « \n » et
    « %d » n'y sont pas convertis. Si tout est vide, rien n'est levé.

    Syntaxe
       error(message)
       error(format,A1,...)
       error(identifiant,format,A1,...)
       error(s)

    Exemples

       m = 2;  n = 3;
       try
           error('taille %dx%d refusée', m, n);
       catch e
           disp(e.message);
       end

       try
           error('MonModule:tailleInvalide', 'A doit être carrée');
       catch e
           if strcmp(e.identifier, 'MonModule:tailleInvalide')
               disp('c''est bien la nôtre');
           end
       end

    Voir aussi WARNING, TRY, ASSERT, MEXCEPTION, LASTERR.
```

## `fclose`

```
FCLOSE  Ferme un fichier.
    FCLOSE(FID) ferme le fichier ouvert par FOPEN.
    FCLOSE('all') ferme tous les fichiers ouverts.
    ST = FCLOSE(...) rend 0 en cas de succès, -1 sinon.

    Syntaxe
       fclose(fid)
       fclose('all')

    Exemples

       x = [1 2 3];
       fid = fopen('sortie.txt','w');
       fprintf(fid,'%d\n',x);
       fclose(fid);
       delete('sortie.txt');

    Voir aussi FOPEN, FPRINTF, FREAD.
```

## `feof`

```
FEOF  Est-on à la fin du fichier.
    FEOF(FID) rend vrai après une lecture qui a atteint la fin.

    Syntaxe
       tf = feof(fid)

    Exemples
       f = fullfile(tempdir,'e.txt');
       fid = fopen(f,'w'); fprintf(fid,'a\n'); fclose(fid);
       fid = fopen(f,'r');
       n = 0;
       while ~feof(fid)
           ligne = fgetl(fid);
           if ischar(ligne), n = n + 1; end
       end
       fclose(fid);
       delete(f);

    Voir aussi FGETL, FOPEN, FREWIND, FREAD.
```

## `ferror`

```
FERROR  État du dernier accès au fichier.
    MESSAGE = FERROR(FID) rend la description du dernier échec sur ce
    fichier, ou une chaîne vide s'il n'y en a pas eu.
    [MESSAGE,NUMERO] = FERROR(FID) rend aussi un code, nul quand tout va
    bien.
    FERROR(FID,'clear') efface l'état, ce qui permet de reprendre la
    lecture après une tentative ratée.

    Atteindre la fin du fichier n'est pas une erreur : FEOF le dit, et
    FERROR se tait.

    Syntaxe
       message = ferror(fid)
       [message,numero] = ferror(fid)
       ferror(fid,'clear')

    Exemples
       f = fullfile(tempdir,'e.txt');
       fid = fopen(f,'w'); fprintf(fid,'un\n'); fclose(fid);
       fid = fopen(f,'r');
       fgetl(fid); fgetl(fid);        % la seconde depasse la fin
       [message, numero] = ferror(fid);
       ferror(fid,'clear');
       fclose(fid);
       delete(f);
       numero == 0 || numero == -1

    Voir aussi FEOF, FOPEN, FREAD, FGETL.
```

## `fgetl`

```
FGETL  Lit une ligne d'un fichier, sans le saut de ligne.
    FGETL(FID) rend la ligne suivante, ou -1 à la fin du fichier.

    Syntaxe
       ligne = fgetl(fid)

    Exemples
       f = fullfile(tempdir,'lignes.txt');
       fid = fopen(f,'w'); fprintf(fid,'une\ndeux\n'); fclose(fid);
       fid = fopen(f,'r');
       while true
           ligne = fgetl(fid);
           if ~ischar(ligne), break; end
           disp(ligne);
       end
       fclose(fid);
       delete(f);

    Voir aussi FGETS, FEOF, FOPEN, FILEREAD, TEXTSCAN.
```

## `fgets`

```
FGETS  Lit une ligne d'un fichier, saut de ligne compris.

    Syntaxe
       ligne = fgets(fid)

    Exemples
       f = fullfile(tempdir,'l.txt');
       fid = fopen(f,'w'); fprintf(fid,'abc\n'); fclose(fid);
       fid = fopen(f,'r');
       ligne = fgets(fid);
       fclose(fid);
       numel(ligne)                   % 4 : le saut de ligne est là
       delete(f);

    Voir aussi FGETL, FEOF, FOPEN.
```

## `fileread`

```
FILEREAD  Lit un fichier entier dans une chaîne.
    S = FILEREAD(NOM) rend le contenu du fichier, retours à la ligne
    compris. Plus court que FOPEN, FREAD, FCLOSE quand on veut tout.
    S = FILEREAD(NOM,Encoding=E) lit le texte dans l'encodage E, comme
    FOPEN ; sans lui, en UTF-8.

    Syntaxe
       s = fileread(nom)
       s = fileread(nom,Encoding=encodage)

    Exemples

       fid = fopen('essai.m','w');
       fprintf(fid, 'a = 1;\nb = 2;\n');
       fclose(fid);
       texte = fileread('essai.m');
       lignes = strsplit(texte, newline);
       delete('essai.m');

    Voir aussi FOPEN, FGETL, READTABLE, WRITEMATRIX.
```

## `filewrite`

```
FILEWRITE  Écrire une chaîne entière dans un fichier.
    FILEWRITE(FICHIER,TEXTE) écrit le texte tel quel, sans rien ajouter,
    et remplace le contenu du fichier s'il existait. C'est la réciproque
    de FILEREAD, que MATLAB laisse à FOPEN et FPRINTF ; l'avoir sous la
    main évite d'ouvrir et de fermer à la main pour trois lignes.

    Syntaxe
       filewrite(fichier,texte)

    Exemples
       f = [tempname() '.txt'];
       filewrite(f, sprintf('une ligne\nune autre\n'));
       numel(strsplit(strtrim(fileread(f)), sprintf('\n')))   % 2
       delete(f);

    Voir aussi FILEREAD, FOPEN, FPRINTF, FCLOSE, WRITEMATRIX.
```

## `fopen`

```
FOPEN  Ouvre un fichier.
    FID = FOPEN(NOM) ouvre en lecture.
    FID = FOPEN(NOM,MODE) ouvre selon le mode : 'r' lecture, 'w' écriture
    (le fichier est vidé), 'a' ajout, 'r+' lecture et écriture, 'w+' et
    'a+' lecture et écriture d'un fichier vidé ou complété.
    FID = FOPEN(NOM,MODE,ORDRE,ENCODAGE) donne en plus l'ordre des octets
    ('n' celui de la machine, 'l' ou 'b') et l'encodage du texte : 'UTF-8',
    le défaut, 'ISO-8859-1' (ou 'latin1') ou 'US-ASCII'.
    [FID,MSG] = FOPEN(...) rend en plus le message d'erreur.
    [NOM,MODE,ORDRE,ENCODAGE] = FOPEN(FID) redit comment FID fut ouvert.

    FID vaut -1 quand l'ouverture échoue : il faut le vérifier.

    Syntaxe
       fid = fopen(nom)
       fid = fopen(nom,mode)
       fid = fopen(nom,mode,ordre,encodage)
       [fid,msg] = fopen(___)
       [nom,mode,ordre,encodage] = fopen(fid)

    Exemples

       fid = fopen('donnees.txt','w');
       fprintf(fid, 'une ligne\n');
       fclose(fid);

       fid = fopen('donnees.txt','r');
       if fid < 0
           error('fichier introuvable');
       end
       texte = fread(fid, '*char')';
       fclose(fid);
       delete('donnees.txt');

    Voir aussi FCLOSE, FGETL, FREAD, FWRITE, FPRINTF, TEXTSCAN, FILEREAD.
```

## `format`

```
FORMAT  Choisit l'affichage des nombres.
    FORMAT SHORT, le réglage de départ comme dans MATLAB, donne cinq
    chiffres significatifs ; FORMAT LONG en donne seize, ou tous ceux
    d'un single. SHORTE, LONGE, SHORTG, LONGG, BANK, RAT, HEX et + suivent
    MATLAB ; la casse et les blancs ne comptent pas. FORMAT COMPACT retire
    les lignes vides, FORMAT LOOSE les rend, et FORMAT seul revient au
    départ : short et loose.

    Syntaxe
       format short
       format long
       format compact
       format

    Exemples
       format long
       pi
       format short
       pi

    Voir aussi DISP, FPRINTF, NUM2STR, SPRINTF.
```

## `fprintf`

```
FPRINTF  Écrit du texte formaté à l'écran ou dans un fichier.
    FPRINTF(FORMAT,A,...) écrit à l'écran.
    FPRINTF(FID,FORMAT,A,...) écrit dans le fichier ouvert par FOPEN.
    N = FPRINTF(...) rend le nombre d'octets écrits dans le fichier, ou de
    caractères à l'écran.

    Le format suit les mêmes règles que SPRINTF.

    Syntaxe
       fprintf(format,A1,...,An)
       fprintf(fid,format,A1,...,An)

    Exemples

       fprintf('%s vaut %.2f\n', 'x', 3.14159);
       donnees = [1 2 3];
       fid = fopen('sortie.txt','w');
       fprintf(fid, '%d\n', donnees);
       fclose(fid);
       delete('sortie.txt');

    Voir aussi SPRINTF, FOPEN, FCLOSE, DISP.
```

## `fread`

```
FREAD  Lit des octets ou des nombres dans un fichier.
    A = FREAD(FID) lit le reste du fichier, octet par octet, en une
    colonne de doubles.
    A = FREAD(FID,TAILLE) lit TAILLE valeurs : Inf (tout), N, [M N] ou
    [M Inf], rangées colonne par colonne.
    A = FREAD(FID,TAILLE,PRECISION) dit ce qu'il y a dans le fichier et ce
    qu'on en fait :

       'uint8'            des octets, rendus en doubles
       'uint8=>uint8'     des octets, rendus en uint8
       '*int16'           comme 'int16=>int16'
       '3*single'         des groupes de trois, pour SAUT
       '*char'            des caractères, dans l'encodage donné à FOPEN :
                          « é » tient deux octets en UTF-8

    A = FREAD(FID,TAILLE,PRECISION,SAUT) saute SAUT octets après chaque
    valeur, ou après chaque groupe si PRECISION en donne la taille.
    A = FREAD(FID,TAILLE,PRECISION,SAUT,ORDRE) lit les octets de poids
    fort d'abord ('b', 'ieee-be') ou de poids faible ('l', 'ieee-le').
    [A,N] = FREAD(...) rend aussi le nombre de valeurs lues.

    Syntaxe
       A = fread(fid)
       A = fread(fid,taille)
       A = fread(fid,taille,precision)
       A = fread(fid,taille,precision,saut)
       A = fread(fid,taille,precision,saut,ordre)
       [A,n] = fread(___)

    Exemples
       f = fullfile(tempdir,'b.bin');
       fid = fopen(f,'w'); fwrite(fid,1:6); fclose(fid);
       fid = fopen(f,'r');
       A = fread(fid,[2 Inf])         % [1 3 5; 2 4 6]
       frewind(fid);
       [B,n] = fread(fid,3,'*uint8'); % uint8([1;2;3]), n vaut 3
       frewind(fid);
       C = fread(fid,1,'uint16',0,'b')       % 258, soit 1*256 + 2
       fclose(fid);
       fid = fopen(f,'w'); fprintf(fid,'abc'); fclose(fid);
       fid = fopen(f,'r');
       texte = fread(fid,'*char')'    % 'abc'
       fclose(fid);
       delete(f);

    Voir aussi FWRITE, FGETL, TEXTSCAN, FILEREAD, FOPEN.
```

## `frewind`

```
FREWIND  Revient au début du fichier.

    Syntaxe
       frewind(fid)

    Exemples
       f = fullfile(tempdir,'r.txt');
       fid = fopen(f,'w'); fprintf(fid,'un\ndeux\n'); fclose(fid);
       fid = fopen(f,'r');
       premiere = fgetl(fid);
       frewind(fid);
       encore = fgetl(fid);
       fclose(fid);
       strcmp(premiere, encore)       % 1
       delete(f);

    Voir aussi FSEEK, FTELL, FOPEN, FEOF.
```

## `fscanf`

```
FSCANF  Lit des données formatées dans un fichier.
    A = FSCANF(FID,FORMAT) lit ce qui reste du fichier en appliquant le
    format, comme le fait SSCANF sur une chaîne, et rend les valeurs dans
    une colonne. Le curseur avance de ce qui a été lu : un second appel
    reprend là où le premier s'est arrêté.

    A = FSCANF(FID,FORMAT,N) s'arrête après N valeurs.
    A = FSCANF(FID,FORMAT,[L C]) range les valeurs dans une matrice de L
    lignes, colonne par colonne.
    [A,COMPTE] = FSCANF(...) rend aussi le nombre de valeurs lues.

    Syntaxe
       a = fscanf(fid,format)
       a = fscanf(fid,format,taille)

    Exemples
       f = fullfile(tempdir, 'essai_fscanf.txt');
       fid = fopen(f, 'w');  fprintf(fid, '1 2 3 4 5 6');  fclose(fid);
       fid = fopen(f, 'r');
       debut = fscanf(fid, '%d', 3);      % [1;2;3]
       suite = fscanf(fid, '%d');         % [4;5;6]
       fclose(fid);
       delete(f);

    Voir aussi SSCANF, FGETL, FREAD, FPRINTF, TEXTSCAN.
```

## `fseek`

```
FSEEK  Déplace le curseur dans le fichier.
    ETAT = FSEEK(FID,DECALAGE,ORIGINE) place le curseur à DECALAGE
    octets de ORIGINE, qui vaut 'bof' (le début), 'cof' (la position
    courante) ou 'eof' (la fin) — ou, dans le même ordre, -1, 0 et 1.
    ETAT vaut 0 si le déplacement a eu lieu, -1 sinon.

    Un décalage négatif depuis 'eof' compte à rebours : c'est ainsi qu'on
    lit la fin d'un fichier sans le parcourir, ce dont vivent les formats
    dont les métadonnées sont écrites en dernier.

    Le curseur de lecture et celui d'écriture n'en font qu'un : déplacer
    l'un déplace l'autre.

    Syntaxe
       etat = fseek(fid,decalage,origine)

    Exemples
       f = fullfile(tempdir,'s.bin');
       fid = fopen(f,'w'); fwrite(fid, uint8(1:10), 'uint8'); fclose(fid);
       fid = fopen(f,'r');
       fseek(fid, -2, 'eof');
       fin = fread(fid, Inf, 'uint8');
       fclose(fid);
       delete(f);
       isequal(fin', [9 10])          % 1 : les deux derniers octets

    Voir aussi FTELL, FREWIND, FOPEN, FREAD.
```

## `ftell`

```
FTELL  Position courante dans le fichier.
    POSITION = FTELL(FID) rend le nombre d'octets qui séparent le début
    du fichier du curseur, ou -1 si la position ne peut pas être dite.

    La position se compte en octets, non en caractères ni en lignes : un
    fichier n'a pas d'autre repère commun à la lecture et à l'écriture.
    Elle reste lisible après la fin du fichier, où elle vaut sa taille.

    Syntaxe
       position = ftell(fid)

    Exemples
       f = fullfile(tempdir,'t.bin');
       fid = fopen(f,'w'); fwrite(fid, uint8(1:10), 'uint8'); fclose(fid);
       fid = fopen(f,'r');
       debut = ftell(fid);            % 0
       fread(fid, 3, 'uint8');
       apres = ftell(fid);            % 3
       fclose(fid);
       delete(f);
       debut == 0 && apres == 3

    Voir aussi FSEEK, FREWIND, FOPEN, FREAD.
```

## `fwrite`

```
FWRITE  Écrit des octets dans un fichier.
    FWRITE(FID,A) écrit A en octets, colonne par colonne.
    FWRITE(FID,A,PRECISION) écrit dans le type donné : 'uint8', 'int16',
    'int64', 'single', 'double', 'char'... Avec 'char', un texte s'écrit
    dans l'encodage donné à FOPEN ; sans précision, un octet par caractère.
    FWRITE(FID,A,PRECISION,SAUT) saute SAUT octets avant chaque valeur.
    FWRITE(FID,A,PRECISION,SAUT,ORDRE) écrit les octets de poids fort
    d'abord ('b') ou de poids faible d'abord ('l').
    N = FWRITE(...) rend le nombre de valeurs écrites.

    Syntaxe
       fwrite(fid,A)
       fwrite(fid,A,precision)
       fwrite(fid,A,precision,saut)
       fwrite(fid,A,precision,saut,ordre)
       n = fwrite(___)

    Exemples
       f = fullfile(tempdir,'w.bin');
       fid = fopen(f,'w');
       fwrite(fid, uint8([65 66 67]));
       fwrite(fid, 258, 'uint16', 0, 'b');
       fclose(fid);
       fid = fopen(f,'r');
       fread(fid)'                    % [65 66 67 1 2]
       fclose(fid);
       delete(f);

    Voir aussi FREAD, FPRINTF, FOPEN.
```

## `getReport`

```
GETREPORT  Texte complet d'une erreur.
    T = GETREPORT(E) rend le texte que la ligne de commande écrit pour E :
    la fonction et la ligne fautives, le message, les causes et la pile.
    GETREPORT(E,'basic') n'en rend que le message.
    L'option 'hyperlinks' s'accepte : il n'y a pas de liens ici.

    Syntaxe
       t = getReport(e)
       t = getReport(e,type)
       t = getReport(e,type,'hyperlinks',liens)

    Exemples
       e = MException('Mon:id', 'raté');
       getReport(e)                % 'raté'
       try
           ones(2,3) * ones(2,3);
       catch f
           t = getReport(f, 'basic');
       end

    Voir aussi MEXCEPTION, ADDCAUSE, RETHROW, LASTERR.
```

## `input`

```
INPUT  Demande une valeur à l'utilisateur.
    INPUT(INVITE) affiche l'invite et évalue ce qui est tapé.
    INPUT(INVITE,'s') rend le texte brut, sans l'évaluer.

    Syntaxe
       x = input(invite)
       s = input(invite,'s')

    Exemples
       % x = input('Combien de points ? ');
       % nom = input('Votre nom : ', 's');
       disp('input attend une saisie : l''exemple reste en commentaire');

    Voir aussi KEYBOARD, DISP, FPRINTF, MENU.
```

## `int2str`

```
INT2STR  Arrondit et écrit en entier.
    INT2STR(X) arrondit X et rend son écriture décimale.

    Syntaxe
       s = int2str(x)

    Exemples
       int2str(3.7)                   % '4'
       int2str(-3.5)                  % '-4'
       ['il en reste ' int2str(12.4)]

    Voir aussi NUM2STR, MAT2STR, ROUND, SPRINTF.
```

## `lasterr`

```
LASTERR  Message de la dernière erreur.
    LASTERR rend le message de la dernière erreur capturée. Il est
    préférable de lire le champ « message » d'un MException.

    Syntaxe
       s = lasterr

    Exemples
       try
           error('rate');
       catch
       end
       lasterr

    Voir aussi ERROR, MEXCEPTION, RETHROW, TRY.
```

## `lastwarn`

```
LASTWARN  Le dernier avertissement : son message et son identifiant.
    [MSG,ID] = LASTWARN rend le message et l'identifiant du dernier
    avertissement émis par WARNING — y compris d'un avertissement éteint,
    qu'on a tu sans l'oublier. LASTWARN(MSG) et LASTWARN(MSG,ID) les
    remplacent, et LASTWARN('') les efface : c'est ainsi qu'un programme
    vérifie qu'un calcul a, ou n'a pas, averti.

    Syntaxe
       [msg, id] = lastwarn
       lastwarn(msg)
       lastwarn(msg, id)

    Exemples
       lastwarn('');
       warning('essai:un', 'attention %d', 3);
       [msg, id] = lastwarn()        % 'attention 3', 'essai:un'

    Voir aussi WARNING, LASTERR, ERROR.
```

## `load`

```
LOAD  Relit des variables depuis un fichier MAT ou un fichier texte.
    LOAD(FICHIER) remet les variables du fichier dans l'espace de travail.
    S = LOAD(FICHIER) les rend dans une structure, sans toucher à l'espace
    de travail.
    LOAD(FICHIER,'a','b') ne charge que les variables nommées ; les jokers
    et '-regexp' fonctionnent comme pour SAVE.
    LOAD(FICHIER,'-ascii') force la lecture en texte, LOAD(FICHIER,'-mat')
    force la lecture du format MAT.

    Les fichiers MAT de niveau 4 et de niveau 5 sont lus, compressés ou
    non, quel que soit l'ordre des octets de la machine qui les a écrits.
    Un fichier texte est lu comme une matrice : autant de colonnes que de
    nombres par ligne, les lignes vides et les commentaires % ou # sautés.

    Syntaxe
       load(fichier)
       s = load(fichier)
       load(fichier, 'a', 'b')

    Exemples
       f = [tempname() '.mat'];
       x = (1:5)';
       save(f, 'x');
       s = load(f);
       disp(s.x');               % 1 2 3 4 5
       delete(f);

    Voir aussi SAVE, WHOS, FOPEN.
```

## `mat2str`

```
MAT2STR  Écrit une matrice comme on l'aurait tapée.
    MAT2STR(A) rend un texte qui, évalué, redonne A — crochets, points-
    virgules et espaces compris.
    MAT2STR(A,N) donne N chiffres significatifs.

    Syntaxe
       s = mat2str(A)
       s = mat2str(A,n)

    Exemples
       mat2str([1 2; 3 4])            % '[1 2;3 4]'
       mat2str(pi, 4)                 % '3.142'
       A = magic(2);
       isequal(eval(mat2str(A)), A)

    Voir aussi NUM2STR, INT2STR, DISP, EVAL.
```

## `matlibre_classeur_ecrire`

```
matlibre_classeur_ecrire  Ecrit des cases dans un classeur (interne).
```

## `matlibre_classeur_lire`

```
matlibre_classeur_lire  Les cases d'une feuille d'un classeur (interne).
```

## `matlibre_classeur_noms`

```
matlibre_classeur_noms  Les feuilles d'un classeur .xlsx (interne).
```

## `matlibre_classeur_plage`

```
matlibre_classeur_plage  Les bornes d'une plage de tableur (interne).
```

## `matlibre_contenu_mat`

```
matlibre_contenu_mat  Inventaire d'un fichier MAT.
```

## `matlibre_liaison_ecrire`

```
matlibre_liaison_ecrire  Ecrit des octets sur une liaison.
```

## `matlibre_liaison_etat`

```
matlibre_liaison_etat  Octets en attente et etat d'une liaison.
```

## `matlibre_liaison_fermer`

```
matlibre_liaison_fermer  Ferme une liaison.
```

## `matlibre_liaison_ligne`

```
matlibre_liaison_ligne  Lit une ligne d'une liaison.
```

## `matlibre_liaison_lire`

```
matlibre_liaison_lire  Lit des octets d'une liaison.
```

## `matlibre_liaison_rappel`

```
matlibre_liaison_rappel  Range ou rend un rappel d'une liaison.
```

## `matlibre_liaison_suivre`

```
matlibre_liaison_suivre  Regle les rappels d'une liaison.
```

## `matlibre_liaison_vider`

```
matlibre_liaison_vider  Oublie les octets en attente.
```

## `matlibre_ports_serie`

```
matlibre_ports_serie  Noms des ports serie.
```

## `matlibre_serie_broches`

```
matlibre_serie_broches  Lit ou commande les broches d'un port serie.
```

## `matlibre_serie_ouvrir`

```
matlibre_serie_ouvrir  Ouvre un port serie.
```

## `matlibre_serie_regler`

```
matlibre_serie_regler  Regle un port serie.
```

## `matlibre_tcp_ecouter`

```
matlibre_tcp_ecouter  Attend un client TCP/IP.
```

## `matlibre_tcp_ouvrir`

```
matlibre_tcp_ouvrir  Etablit une liaison TCP/IP.
```

## `num2str`

```
NUM2STR  Convertit un nombre en texte.
    S = NUM2STR(A) rend une représentation courte de A.
    S = NUM2STR(A,PRECISION) donne le nombre de chiffres significatifs.
    S = NUM2STR(A,FORMAT) emploie un format de SPRINTF.

    Syntaxe
       s = num2str(A)
       s = num2str(A,precision)
       s = num2str(A,format)

    Exemples

       num2str(pi)                % '3.1416'
       num2str(pi, 8)             % '3.1415927'
       num2str(pi, '%.2f')        % '3.14'
       x = 42;
       ['x = ' num2str(x)]

    Voir aussi STR2NUM, STR2DOUBLE, SPRINTF, MAT2STR.
```

## `printf`

```
PRINTF  Affiche du texte formaté ; synonyme hérité du C.
    PRINTF(FORMAT,...) écrit sur la sortie, comme FPRINTF sans numéro de
    fichier.

    Syntaxe
       printf(format,...)

    Exemples
       printf('%d + %d = %d\n', 2, 3, 5);
       printf('%s\n', 'texte');

    Voir aussi FPRINTF, SPRINTF, DISP.
```

## `rethrow`

```
RETHROW  Relance une erreur capturée.
    RETHROW(E) relance l'erreur telle quelle : identifiant, message, causes,
    et la pile de l'erreur d'origine, que THROW referait. C'est ce qu'on
    fait après avoir nettoyé dans un catch.
    RETHROW(S), S une structure aux champs message, identifier ou stack,
    lève l'erreur qu'elle décrit.

    Syntaxe
       rethrow(e)
       rethrow(s)

    Exemples
       try
           try
               error('Mon:id', 'raté');
           catch e
               rethrow(e);
           end
       catch f
           disp(f.identifier);
       end

    Voir aussi ERROR, MEXCEPTION, THROW, THROWASCALLER, GETREPORT, LASTERR.
```

## `save`

```
SAVE  Écrit des variables dans un fichier MAT.
    SAVE(FICHIER) écrit toutes les variables de l'espace de travail. Sans
    extension, FICHIER reçoit « .mat ».
    SAVE(FICHIER,'a','b') n'écrit que les variables nommées. Les jokers
    sont admis : SAVE(FICHIER,'x*') écrit tout ce qui commence par x.
    SAVE(FICHIER,'-regexp',MOTIF) choisit par expression régulière.
    SAVE(FICHIER,'-struct',S) écrit chaque champ de S comme une variable.
    SAVE(FICHIER,'-append') ajoute au fichier au lieu de le remplacer ; une
    variable déjà présente est remplacée.
    SAVE(FICHIER,'-ascii') écrit les nombres en texte, sans les noms ;
    '-double' y met quinze décimales au lieu de sept.

    Le format écrit est le MAT de niveau 5 que MATLAB relit depuis la
    version 5. '-v7' et '-v7.3' enveloppent chaque variable dans un flux
    zlib, comme MATLAB ; '-v4' et '-v6' écrivent sans compression.

    Un tableau de chaînes (string) est écrit en cellule de caractères : le
    niveau 5 ne connaît pas les chaînes, que MATLAB range dans un
    sous-système propriétaire.

    Syntaxe
       save(fichier)
       save(fichier, 'a', 'b')
       save(fichier, '-append')
       save(fichier, '-struct', s)

    Exemples
       a = magic(4);  b = 'texte';
       f = [tempname() '.mat'];
       save(f, 'a', 'b');
       clear a b
       load(f);
       disp(size(a));            % 4 4
       delete(f);

    Voir aussi LOAD, WHOS, CLEAR.
```

## `sprintf`

```
SPRINTF  Écrit du texte formaté dans une chaîne.
    S = SPRINTF(FORMAT,A,...) met en forme les valeurs selon FORMAT.

    Conversions : %d entier, %f décimal, %e exponentiel, %g le plus court
    des deux, %s chaîne, %c caractère, %x hexadécimal, %% un pourcent.
    Largeur et précision s'écrivent %8.3f ; le tiret aligne à gauche.
    Une étoile prend la largeur ou la précision dans les valeurs : %*d,
    %.*f. %2$s prend le deuxième argument, et tous les opérateurs doivent
    alors porter un numéro. %bx et %tx écrivent les bits d'un double et
    d'un simple, en hexadécimal.
    Échappements : \n retour à la ligne, \t tabulation, \\ contre-oblique,
    \x5A et \132 un caractère par son code hexadécimal ou octal.

    Le format est REPRIS autant de fois qu'il reste des valeurs : c'est ce
    qui permet d'écrire un tableau entier en un appel. Un opérateur ou un
    échappement inconnu coupe le texte.

    %s et %c écrivent un entier comme le caractère de ce code : pour ses
    chiffres, employer %d ou NUM2STR.

    Syntaxe
       str = sprintf(format,A1,...,An)

    Exemples
       sprintf('%d pommes', 3)              % '3 pommes'
       sprintf('%.3f', pi)                  % '3.142'
       sprintf('%-8s|', 'a')                % 'a       |'
       sprintf('%d %d\n', [1 2; 3 4])       % '1 3\n2 4\n' — par colonnes
       sprintf('%2$s %1$s', 'b', 'a')       % 'a b'
       sprintf('%s', [65 66 67])            % 'ABC'

    Voir aussi FPRINTF, NUM2STR, SSCANF, DISP.
```

## `sscanf`

```
SSCANF  Lit des nombres dans un texte.
    SSCANF(S,FORMAT) lit S selon le format et rend une colonne de valeurs.
    SSCANF(S,FORMAT,TAILLE) limite ce qui est lu.

    Syntaxe
       a = sscanf(s,format)
       a = sscanf(s,format,taille)

    Exemples
       sscanf('12 34 56', '%d')
       sscanf('1.5,2.5', '%f,%f')
       sscanf('x=3', 'x=%d')

    Voir aussi SPRINTF, STR2DOUBLE, TEXTSCAN, FSCANF.
```

## `str2double`

```
STR2DOUBLE  Convertit un texte en nombre.
    STR2DOUBLE(S) rend le nombre écrit dans S, et NaN si S n'en est pas
    un. Sur une cellule ou un tableau de chaînes, elle rend un tableau de
    mêmes dimensions. Une virgule sépare les milliers ; la partie
    imaginaire porte un i ou un j.

    Syntaxe
       x = str2double(s)

    Exemples
       str2double('3.14')             % 3.1400
       str2double('1e-3')             % 0.0010
       str2double('1,200.34')         % 1.2003e+03
       str2double('3.14 + 2.7i')      % 3.1400 + 2.7000i
       str2double('abc')              % NaN
       str2double({'1','2','x'})      % [1 2 NaN]

    Voir aussi STR2NUM, NUM2STR, SSCANF, ISNAN.
```

## `str2num`

```
STR2NUM  Évalue un texte comme une expression MATLAB.
    STR2NUM(S) évalue S : « '[1 2 3]' » devient un vecteur. C'est puissant
    et risqué — S est du code. Préférer STR2DOUBLE pour un simple nombre.

    Syntaxe
       a = str2num(s)

    Exemples
       str2num('[1 2 3]')
       str2num('2*pi')
       str2double('2*pi')                 % NaN : elle ne lit qu'un nombre

    Voir aussi STR2DOUBLE, EVAL, SSCANF, MAT2STR.
```

## `textscan`

```
TEXTSCAN  Lit des colonnes dans un texte ou un fichier.
    C = TEXTSCAN(FID,FORMAT) lit le fichier ouvert FID et rend une cellule
    d'une case par colonne du format.
    C = TEXTSCAN(FID,FORMAT,N) applique le format N fois au plus.
    C = TEXTSCAN(TEXTE,...) lit un texte au lieu d'un fichier.
    [C,POSITION] = TEXTSCAN(...) rend aussi l'endroit où la lecture
    s'est arrêtée.

    Le format :

       %f %f32 %n         nombre (double, single, double)
       %d %d8 %u16...     entier (int32 par défaut, uint32 pour %u)
       %x %b              entier écrit en hexadécimal ou en binaire
       %s %q              texte ; %q ôte les guillemets qui l'entourent
       %c %3c             un caractère, trois caractères, blancs compris
       %[abc] %[^abc]     les caractères de l'ensemble, ou hors de lui
       %D %{FMT}D         date ; %T une durée ; %C une catégorie
       %*s                champ lu et laissé de côté
       %5.2f              cinq caractères au plus, deux décimales
       Niveau%d           le mot « Niveau » est passé, le nombre est lu

    Options : 'Delimiter', 'HeaderLines', 'CollectOutput' (réunit les
    colonnes voisines de même type), 'CommentStyle', 'EmptyValue',
    'TreatAsEmpty', 'MultipleDelimsAsOne', 'EndOfLine', 'Whitespace',
    'ExpChars', 'ReturnOnError', 'TextType' ('char' ou 'string').

    Syntaxe
       C = textscan(fid,format)
       C = textscan(fid,format,N)
       C = textscan(texte,format)
       C = textscan(___,Name,Value)
       [C,position] = textscan(___)

    Exemples
       C = textscan('0.41 8.24 3.57','%f');
       C{1}'                          % [0.41 8.24 3.57]
       C = textscan('1,2,3,4,5,6','%f %f','Delimiter',',','CollectOutput',true);
       C{1}                           % [1 2; 3 4; 5 6]
       C = textscan('Anne 32 Bob 41','%s %d');
       C{1}{2}                        % 'Bob'
       f = fullfile(tempdir,'ages.txt');
       fid = fopen(f,'w'); fprintf(fid,'nom age\nAnne 32\nBob 41\n'); fclose(fid);
       fid = fopen(f);
       C = textscan(fid,'%s %f','HeaderLines',1);
       fclose(fid);
       C{2}'                          % [32 41]
       delete(f);

    Voir aussi FSCANF, SSCANF, READTABLE, DLMREAD, FGETL, FOPEN.
```

## `throw`

```
THROW  Lève une erreur construite avec MException.
    THROW(E) lève E ; sa pile part de cet appel. RETHROW garde celle de
    l'erreur d'origine.

    Syntaxe
       throw(e)

    Exemples
       try
           throw(MException('Mon:id','raté'));
       catch e
           disp(e.identifier);
       end

    Voir aussi MEXCEPTION, ERROR, RETHROW, THROWASCALLER.
```

## `throwAsCaller`

```
THROWASCALLER  Lève une erreur au nom de la fonction appelante.
    THROWASCALLER(E) lève E comme si elle naissait dans la fonction qui a
    appelé celle-ci : une fonction de vérification ne se montre pas dans la
    pile.

    Syntaxe
       throwAsCaller(e)

    Exemples
       try
           throwAsCaller(MException('Mon:id', 'raté'));
       catch e
           disp(e.message);
       end

    Voir aussi THROW, RETHROW, MEXCEPTION.
```

## `unzip`

```
UNZIP  Extrait une archive ZIP.
    FICHIERS = UNZIP(ARCHIVE) extrait dans le dossier courant, et rend
    les chemins des fichiers extraits. UNZIP(ARCHIVE,DOSSIER) extrait
    dans DOSSIER, créé au besoin, sous-dossiers compris.

    L'archive se lit sans commande extérieure : les entrées stockées et
    celles compressées par DEFLATE — celles de presque tous les outils,
    et celles d'un modèle .slx de Simulink — sont reconnues, et le CRC de
    chacune vérifié. Une entrée qui sortirait du dossier de destination
    (« ../x ») est refusée.

    Syntaxe
       fichiers = unzip(archive)
       fichiers = unzip(archive, dossier)

    Exemples

       dossier = tempname(); mkdir(dossier);
       fid = fopen(fullfile(dossier, 'a.txt'), 'w'); fprintf(fid, 'bonjour'); fclose(fid);
       zip(fullfile(dossier, 'paquet.zip'), {'a.txt'}, dossier);
       extraits = unzip(fullfile(dossier, 'paquet.zip'), fullfile(dossier, 'sortie'));
       fileread(extraits{1})

    Voir aussi ZIP, FILEREAD.
```

## `warning`

```
WARNING  Signale un avertissement, sans arrêter.
    WARNING(MESSAGE) affiche l'avertissement.
    WARNING(IDENTIFIANT,FORMAT,...) lui donne un identifiant.
    WARNING('off',IDENTIFIANT) éteint cet avertissement ; 'on' le rallume.
    S = WARNING('off',IDENTIFIANT) rend en plus l'état d'avant, sous
    forme d'une structure à deux champs, identifier et state.
    S = WARNING('query',IDENTIFIANT) lit cet état sans rien changer.
    WARNING(S) rétablit un état ainsi obtenu.

    Éteindre puis rallumer n'est pas la même chose que rétablir : si
    l'avertissement était déjà éteint, le rallumer change le réglage de
    l'appelant. Passer par l'état rendu évite cette erreur.

    Syntaxe
       warning(message)
       warning(identifiant,format,...)
       warning('off',identifiant)
       s = warning('off',identifiant)
       s = warning('query',identifiant)
       warning(s)

    Exemples
       warning('résultat approché');
       warning('off', 'MATLAB:singularMatrix');

       avant = warning('off', 'MATLAB:singularMatrix');
       x = [1 1; 1 1] \ [1; 1];      % sans l'avertissement
       warning(avant);               % l'état d'avant, quel qu'il fût

    Voir aussi ERROR, TRY, ASSERT, LASTWARN.
```

## `zip`

```
ZIP  Fabrique une archive ZIP.
    NOMS = ZIP(ARCHIVE,FICHIERS) range les fichiers dans l'archive, sous
    leur chemin relatif au dossier courant ; FICHIERS est un nom ou une
    cellule de noms, et un dossier y entre avec tout son contenu. NOMS
    rend les noms des entrées.
    ZIP(ARCHIVE,FICHIERS,RACINE) prend les chemins relatifs à RACINE.
    Sans extension, ARCHIVE prend « .zip ».

    L'archive s'écrit sans commande extérieure : les entrées y sont
    stockées, non compressées, et se relisent avec n'importe quel outil.

    Syntaxe
       noms = zip(archive, fichiers)
       noms = zip(archive, fichiers, racine)

    Exemples

       dossier = tempname(); mkdir(dossier);
       fid = fopen(fullfile(dossier, 'a.txt'), 'w'); fprintf(fid, 'bonjour'); fclose(fid);
       noms = zip(fullfile(dossier, 'paquet.zip'), {'a.txt'}, dossier)

    Voir aussi UNZIP, FILEREAD.
```

