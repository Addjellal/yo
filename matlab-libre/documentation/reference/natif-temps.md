# Temps et dates

Fonctions natives du groupe `temps`.

## `clock`

```
CLOCK  Date et heure courantes, en vecteur.
    CLOCK rend [année mois jour heure minute seconde].

    Syntaxe
       c = clock

    Exemples
       c = clock;
       numel(c)                       % 6
       c(1) > 2000

    Voir aussi NOW, DATE, DATESTR, ETIME, TIC.
```

## `cputime`

```
CPUTIME  Temps processeur consommé depuis le démarrage, en secondes.

    Syntaxe
       t = cputime

    Exemples
       t0 = cputime;
       y = fft(randn(1,4096));
       cputime - t0 >= 0

    Voir aussi TIC, TOC, ETIME, PROFILE.
```

## `date`

```
DATE  Date du jour, en texte.

    Syntaxe
       s = date

    Exemples
       s = date;
       ischar(s)

    Voir aussi CLOCK, NOW, DATESTR, DATENUM.
```

## `datenum`

```
DATENUM  Numéro de série d'une date.
    DATENUM(A,M,J) rend le numéro correspondant ; DATENUM(TEXTE) lit une
    date écrite. Les numéros se soustraient : la différence est en jours.

    Syntaxe
       d = datenum(a,m,j)
       d = datenum(texte)

    Exemples
       d1 = datenum(2024,1,1);
       d2 = datenum(2024,12,31);
       d2 - d1                        % 365 jours
       datenum(2024,5,1) > 0

    Voir aussi DATESTR, DATEVEC, NOW, ETIME.
```

## `datestr`

```
DATESTR  Écrit une date.
    DATESTR(D) écrit le numéro de série D — ou les vecteurs de date d'une
    matrice à 6 colonnes, ou un texte que DATENUM lit — au format 0,
    'dd-mmm-yyyy HH:MM:SS', ou au format 1, 'dd-mmm-yyyy', si toutes les
    dates tombent à minuit. Plusieurs dates donnent une matrice de
    caractères, une ligne par date. DATESTR(D,FORMAT) impose le format :
    un modèle fait de yyyy et yy (l'année), QQ (le trimestre, Q1), mmmm,
    mmm, mm et m (le mois : March, Mar, 03, M), dddd, ddd, dd et d (le
    jour : Tuesday, Tue, 05, T), HH, MM, SS et FFF (heures, minutes,
    secondes, millisecondes), AM ou PM (les heures comptées de 1 à 12) ;
    ou un numéro de format de 0 à 31, ou -1 pour le choix d'office (29 donne
    'yyyy-mm-dd', 30 'yyyymmddTHHMMSS', 31 'yyyy-mm-dd HH:MM:SS'). Les
    secondes s'arrondissent à la seconde, ou à la milliseconde avec FFF,
    la retenue passant aux minutes, aux heures et au jour.

    Syntaxe
       s = datestr(d)
       s = datestr(d,format)
       s = datestr(d,numero)

    Exemples
       datestr(datenum(2024,5,1), 'yyyy-mm-dd')
       ischar(datestr(now))
       datestr(datenum(2024,3,5,14,7,9), 'dddd dd mmmm yyyy, HH:MM PM')
       datestr([2024 3 5 0 0 0])

    Voir aussi DATENUM, DATEVEC, NOW, CLOCK.
```

## `datevec`

```
DATEVEC  Décompose une date en [année mois jour heure minute seconde].

    Syntaxe
       v = datevec(d)

    Exemples
       v = datevec(datenum(2024,5,1));
       v(1:3)                         % [2024 5 1]

    Voir aussi DATENUM, DATESTR, CLOCK.
```

## `etime`

```
ETIME  Temps écoulé entre deux vecteurs d'horloge, en secondes.

    Syntaxe
       s = etime(t2,t1)

    Exemples
       t1 = clock;
       pause(0.05);
       ecoule = etime(clock, t1);
       ecoule >= 0.04

    Voir aussi TIC, TOC, CLOCK, CPUTIME.
```

## `matlibre_addmonths`

```
matlibre_addmonths  Ajout de mois calendaires avec calage de fin de mois.
```

## `matlibre_decalage_local`

```
matlibre_decalage_local  Decalage du fuseau de la machine, en heures.
```

## `matlibre_num2ymd`

```
matlibre_num2ymd  Numero de serie -> matrice Nx6 de composantes.
```

## `matlibre_weekday`

```
matlibre_weekday  Jour de la semaine (1 = dimanche), vectorise.
```

## `matlibre_ymd2num`

```
matlibre_ymd2num  Composantes de date -> numero de serie (vectorise).
```

## `now`

```
NOW  Date et heure courantes, en numéro de série.

    Syntaxe
       d = now

    Exemples
       d = now;
       d > 700000
       datestr(now);

    Voir aussi CLOCK, DATE, DATESTR, DATENUM.
```

## `pause`

```
PAUSE  Suspend l'exécution.
    PAUSE(N) attend N secondes.
    PAUSE ON / PAUSE OFF autorise ou interdit les pauses.

    Pendant l'attente, les rappels partent : ceux des boutons d'une figure,
    des minuteries (TIMER) et des liaisons (TCPCLIENT).

    Syntaxe
       pause(n)
       pause on
       pause off

    Exemples
       tic; pause(0.05); ecoule = toc;
       ecoule >= 0.04

    Voir aussi TIC, TOC, DRAWNOW, TIMER.
```

## `tic`

```
TIC  Démarre le chronomètre.
    TIC met à zéro le chronomètre ; TOC lit le temps écoulé.
    ID = TIC rend un identifiant, à passer à TOC : c'est ce qui permet
    d'imbriquer deux mesures.

    Syntaxe
       tic
       id = tic;

    Exemples

       x = randn(1,1024);
       tic; y = fft(x); toc
       id = tic; y = fft(x); ecoule = toc(id);

    Voir aussi TOC, CPUTIME, TIMEIT, PROFILE.
```

## `toc`

```
TOC  Lit le chronomètre.
    TOC affiche le temps écoulé depuis TIC.
    T = TOC rend ce temps en secondes, sans l'afficher.
    T = TOC(ID) lit le chronomètre démarré par « ID = TIC ».

    Syntaxe
       toc
       t = toc;
       t = toc(id);

    Exemples
       tic; pause(0.5); t = toc;      % t vaut environ 0.5

    Voir aussi TIC, CPUTIME, TIMEIT.
```

## `weekday`

```
WEEKDAY  Jour de la semaine d'une date.
    [N,NOM] = WEEKDAY(D) rend le numéro — 1 pour dimanche — et son nom.

    Syntaxe
       n = weekday(d)
       [n,nom] = weekday(d)

    Exemples
       [n, nom] = weekday(datenum(2024,5,1));
       n >= 1 && n <= 7

    Voir aussi DATENUM, DATESTR, DATEVEC, NOW.
```

