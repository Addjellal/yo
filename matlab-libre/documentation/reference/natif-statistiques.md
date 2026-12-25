# Statistiques

Fonctions natives du groupe `statistiques`.

## `binopdf`

```
BINOPDF  Densité de la loi binomiale.
    BINOPDF(K,N,P) rend la probabilité d'obtenir K succès en N essais de
    probabilité P.

    Syntaxe
       y = binopdf(k,n,p)

    Exemples
       binopdf(0, 3, 0.5)                 % 0.1250
       abs(sum(binopdf(0:10, 10, 0.3)) - 1) < 1e-12

    Voir aussi POISSPDF, NORMPDF, NCHOOSEK.
```

## `chi2pdf`

```
CHI2PDF  Densité de la loi du khi-deux.
    CHI2PDF(X,NU) rend la densité à NU degrés de liberté.

    Syntaxe
       y = chi2pdf(x,nu)

    Exemples
       chi2pdf(1, 2) > 0
       abs(chi2pdf(0, 4)) < 1e-12

    Voir aussi NORMPDF, TPDF, EXPPDF.
```

## `corrcoef`

```
CORRCOEF  Coefficients de corrélation.
    CORRCOEF(X,Y) rend la matrice 2x2 des corrélations : hors diagonale,
    le coefficient de Pearson, entre -1 et 1.

    Syntaxe
       R = corrcoef(x,y)
       R = corrcoef(X)

    Exemples
       x = 1:100;
       R = corrcoef(x, 2*x + 1);
       abs(R(1,2) - 1) < 1e-10        % corrélation parfaite
       R2 = corrcoef(x, -x);
       abs(R2(1,2) + 1) < 1e-10

    Voir aussi COV, POLYFIT, VAR.
```

## `cov`

```
COV  Covariance.
    COV(X) rend la variance d'un vecteur, ou la matrice de covariance des
    colonnes d'une matrice.
    COV(X,Y) rend la matrice 2x2 de deux vecteurs.

    Syntaxe
       C = cov(x)
       C = cov(x,y)

    Exemples
       x = randn(1,500);  y = 2*x + randn(1,500);
       C = cov(x, y);
       size(C)                        % [2 2]
       abs(C(1,1) - var(x)) < 1e-10

    Voir aussi CORRCOEF, VAR, STD, MEAN.
```

## `expcdf`

```
EXPCDF  Répartition de la loi exponentielle.

    Syntaxe
       p = expcdf(x,mu)

    Exemples
       abs(expcdf(2, 2) - (1 - exp(-1))) < 1e-12
       expcdf(0, 1)                       % 0

    Voir aussi EXPPDF, NORMCDF.
```

## `exppdf`

```
EXPPDF  Densité de la loi exponentielle.
    EXPPDF(X,MU) rend la densité de moyenne MU.

    Syntaxe
       y = exppdf(x,mu)

    Exemples
       abs(exppdf(0, 2) - 0.5) < 1e-12
       abs(trapz(0:0.001:60, exppdf(0:0.001:60, 2)) - 1) < 1e-3

    Voir aussi EXPCDF, POISSPDF, NORMPDF.
```

## `histcounts`

```
HISTCOUNTS  Compte les valeurs par classe.
    [N,BORDS] = HISTCOUNTS(X) répartit X en classes de même largeur, dont
    les bords tombent sur des nombres ronds.
    HISTCOUNTS(X,NB) demande NB classes, HISTCOUNTS(X,BORDS) donne leurs
    bords : une valeur tombe dans la classe k si BORDS(k) <= x < BORDS(k+1),
    et la dernière classe comprend ses deux bords.
    [N,BORDS,CLASSE] = HISTCOUNTS(...) rend aussi, pour chaque élément de X,
    le rang de sa classe ; zéro s'il n'est dans aucune (un NaN).

    Les options, par paires :
       'BinWidth', L     la largeur des classes, posées sur ses multiples
       'BinLimits', [A B]  le premier et le dernier bord ; le reste de X ne
                         compte pas
       'BinMethod', M    'auto', 'scott', 'fd', 'integers' (une classe par
                         entier), 'sturges' ou 'sqrt'
       'NumBins', NB et 'BinEdges', BORDS : les formes nommées
       'Normalization', MODE : 'count' (l'effectif), 'probability',
                         'percentage', 'countdensity' (l'effectif divisé par
                         la largeur), 'cumcount', 'pdf' (une densité) ou
                         'cdf'
    De NumBins, BinWidth, BinMethod et BinEdges, le dernier donné compte.
    Les parts se rapportent au nombre d'éléments de X, NaN et valeurs hors
    des classes compris.

    Syntaxe
       n = histcounts(x)
       [n,bords] = histcounts(x)
       n = histcounts(x,nb)
       n = histcounts(x,bords)
       [n,bords,classe] = histcounts(___)
       ___ = histcounts(___,nom,valeur)

    Exemples
       histcounts([1 2 2 3], [1 2 3 4])       % [1 2 1]
       [n, bords] = histcounts([2 3 5 7 11 13 17 19 23 29], 6);
       n                                      % [2 2 2 2 1 1]
       bords(2)                               % 4.9000
       d = histcounts([1 1 2 2 2 3], [0.5 1.5 2.5 3.5], 'Normalization', 'pdf');
       abs(sum(d .* diff([0.5 1.5 2.5 3.5])) - 1) < 1e-12   % 1
       [~, ~, classe] = histcounts([1 NaN 4], 'BinWidth', 2);
       classe                                 % [1 0 2]

    Voir aussi HISTOGRAM, ACCUMARRAY, MODE, BAR.
```

## `matlibre_bords_classes`

```
matlibre_bords_classes  Les bords ronds des classes d'une largeur.
```

## `mean`

```
MEAN  Moyenne arithmétique.
    MEAN(X) rend la moyenne d'un vecteur, ou la moyenne de chaque colonne
    d'une matrice.
    MEAN(X,DIM) travaille selon la dimension DIM.
    La moyenne est un double, ou un single si X en est un. MEAN(...,TYPE)
    fixe sa classe : 'double', 'default', ou 'native' pour celle de X.

    Syntaxe
       m = mean(x)
       m = mean(x,dim)
       m = mean(...,type)

    Exemples
       mean([1 2 3 4])                % 2.5000
       mean([1 2; 3 4])               % [2 3] — par colonnes
       mean([1 2; 3 4], 2)            % [1.5; 3.5]
       A = magic(4);
       mean(A(:))                     % moyenne de tout

    Voir aussi MEDIAN, MODE, STD, VAR, SUM.
```

## `median`

```
MEDIAN  Médiane : la valeur du milieu.
    MEDIAN(X) rend la médiane, insensible aux valeurs extrêmes — c'est ce
    qui la distingue de la moyenne. Elle est de la classe de X : la
    médiane d'entiers est un entier, arrondi.

    Syntaxe
       m = median(x)
       m = median(x,dim)

    Exemples
       median([1 2 3 4 100])          % 3
       mean([1 2 3 4 100])            % 22 — une valeur aberrante suffit
       median([1 2; 3 4])
       median(int8(1:4))              % 3 — un int8

    Voir aussi MEAN, MODE, PRCTILE, QUANTILE, SORT.
```

## `mode`

```
MODE  Valeur la plus fréquente.
    MODE(X) rend la valeur qui revient le plus souvent ; à égalité, la
    plus petite. Elle est de la classe de X.
    [M,F] = MODE(X) rend aussi le nombre de fois qu'elle revient.
    [M,F,C] = MODE(X) rend en plus, dans une cellule, toutes les valeurs
    également fréquentes : sans elle, on ne saurait pas qu'il y a eu
    égalité.

    Syntaxe
       m = mode(x)
       [m,f] = mode(x)
       [m,f,c] = mode(x)

    Exemples
       mode([1 2 2 3 3 3])            % 3
       mode([1 1 2 2])                % 1 — la plus petite à égalité
       [m, f] = mode([1 2 2 3]);
       m == 2 && f == 2
       [~, ~, c] = mode([1 1 2 2]);
       isequal(sort(c{1}(:))', [1 2])   % les deux etaient a egalite

    Voir aussi MEDIAN, MEAN, HISTCOUNTS, UNIQUE.
```

## `movmax`

```
MOVMAX  Maximum glissant.
    MOVMAX(X,K) rend le maximum sur une fenêtre de K points : c'est la
    dilatation du traitement d'images, en une dimension.

    Syntaxe
       y = movmax(x,k)

    Exemples
       movmax([4 8 6 -1 -2], 3)           % [8 8 8 6 -1]

    Voir aussi MOVMIN, MAX, CUMMAX.
```

## `movmean`

```
MOVMEAN  Moyenne glissante.
    MOVMEAN(X,K) rend la moyenne sur une fenêtre de K points centrée sur
    chaque élément ; aux bords, la fenêtre se raccourcit. Pour un K pair,
    la fenêtre penche du côté du passé.

    MOVMEAN(X,[NB NA]) prend NB points avant et NA points après.
    MOVMEAN(X,K,DIM) glisse le long de la dimension DIM.
    MOVMEAN(...,'omitnan') laisse les NaN de côté.
    MOVMEAN(...,'Endpoints',E) dit quoi faire aux bords : 'shrink'
    raccourcit la fenêtre, 'discard' ne rend que les fenêtres pleines,
    'fill' complète par des NaN, une valeur complète par elle.

    Syntaxe
       y = movmean(x,k)
       y = movmean(x,[nb na],dim,'omitnan')

    Exemples
       movmean([1 2 3 4 5], 3)
       movmean([4 8 6 -1 -2], 3, 'Endpoints', 'discard')
       x = sin(linspace(0,2*pi,100)) + 0.3*randn(1,100);
       lisse = movmean(x, 9);
       std(lisse) < std(x)

    Voir aussi MOVMEDIAN, MOVSUM, MOVSTD, MEAN, FILTER, CONV.
```

## `movmedian`

```
MOVMEDIAN  Médiane glissante.
    MOVMEDIAN(X,K) rend la médiane sur une fenêtre de K points. Elle
    ignore une valeur aberrante isolée là où la moyenne la laisse
    passer : c'est le filtre à choisir contre le bruit impulsionnel.

    Elle prend les mêmes options que MOVMEAN.

    Syntaxe
       y = movmedian(x,k)

    Exemples
       movmedian([1 2 100 4 5], 3)        % [1.5 2 4 5 4.5]
       movmedian([1 NaN 3 4], 3, 'omitnan')

    Voir aussi MOVMEAN, MEDIAN, MEDFILT1.
```

## `movmin`

```
MOVMIN  Minimum glissant.
    MOVMIN(X,K) rend le minimum sur une fenêtre de K points : c'est
    l'érosion, en une dimension.

    Syntaxe
       y = movmin(x,k)

    Exemples
       movmin([4 8 6 -1 -2], 3)           % [4 4 -1 -2 -2]

    Voir aussi MOVMAX, MIN, CUMMIN.
```

## `movprod`

```
MOVPROD  Produit glissant.
    MOVPROD(X,K) rend le produit sur une fenêtre de K points.

    Syntaxe
       y = movprod(x,k)

    Exemples
       movprod([1 2 3 4], 2)              % [1 2 6 12]

    Voir aussi MOVSUM, PROD, CUMPROD.
```

## `movstd`

```
MOVSTD  Écart type glissant.
    MOVSTD(X,K) rend l'écart type sur une fenêtre de K points, normalisé
    par N-1. Il mesure l'agitation locale d'un signal.

    Syntaxe
       y = movstd(x,k)

    Exemples
       movstd([1 1 1 5 1 1], 3)

    Voir aussi MOVVAR, STD, MOVMEAN.
```

## `movsum`

```
MOVSUM  Somme glissante.
    MOVSUM(X,K) rend la somme sur une fenêtre de K points. C'est la
    convolution par une fenêtre rectangulaire, bords compris.

    Elle prend les mêmes options que MOVMEAN.

    Syntaxe
       y = movsum(x,k)

    Exemples
       movsum([4 8 6 -1 -2 -3 -1 3 4 5], 3)
       movsum(ones(1,5), 3, 'Endpoints', 0)

    Voir aussi MOVMEAN, MOVPROD, SUM, CUMSUM, CONV.
```

## `movvar`

```
MOVVAR  Variance glissante.
    MOVVAR(X,K) rend la variance sur une fenêtre de K points, normalisée
    par N-1.

    Syntaxe
       y = movvar(x,k)

    Exemples
       movvar([1 1 1 5 1 1], 3)

    Voir aussi MOVSTD, VAR, MOVMEAN.
```

## `normcdf`

```
NORMCDF  Fonction de répartition de la loi normale.
    NORMCDF(X) rend la probabilité qu'une normale centrée réduite soit
    inférieure à X.

    Syntaxe
       p = normcdf(x)
       p = normcdf(x,mu,sigma)

    Exemples
       abs(normcdf(0) - 0.5) < 1e-12
       abs(normcdf(1.96) - 0.975) < 1e-3

    Voir aussi NORMPDF, NORMINV, ERF.
```

## `norminv`

```
NORMINV  Quantiles de la loi normale.
    NORMINV(P) rend la valeur x telle que NORMCDF(x) = P.

    Syntaxe
       x = norminv(p)
       x = norminv(p,mu,sigma)

    Exemples
       abs(norminv(0.975) - 1.96) < 1e-3
       abs(norminv(normcdf(0.7)) - 0.7) < 1e-10

    Voir aussi NORMCDF, NORMPDF, PRCTILE.
```

## `normpdf`

```
NORMPDF  Densité de la loi normale.
    NORMPDF(X) est la densité de la loi normale centrée réduite.
    NORMPDF(X,MU,SIGMA) celle de la loi de moyenne MU et d'écart-type SIGMA.

    Syntaxe
       y = normpdf(x)
       y = normpdf(x,mu,sigma)

    Exemples
       abs(normpdf(0) - 1/sqrt(2*pi)) < 1e-12
       x = -4:0.1:4;
       plot(x, normpdf(x));

    Voir aussi NORMCDF, NORMINV, NORMRND, RANDN.
```

## `normrnd`

```
NORMRND  Tirages selon une loi normale.
    NORMRND(MU,SIGMA,M,N) rend une matrice M par N de tirages.

    Syntaxe
       x = normrnd(mu,sigma)
       x = normrnd(mu,sigma,m,n)

    Exemples
       rng(0);
       x = normrnd(10, 2, 1, 5000);
       abs(mean(x) - 10) < 0.2
       abs(std(x) - 2) < 0.2

    Voir aussi RANDN, UNIFRND, NORMPDF, RNG.
```

## `poisspdf`

```
POISSPDF  Densité de la loi de Poisson.
    POISSPDF(K,LAMBDA) rend la probabilité d'observer K événements quand
    on en attend LAMBDA.

    Syntaxe
       y = poisspdf(k,lambda)

    Exemples
       abs(poisspdf(0, 1) - exp(-1)) < 1e-12
       abs(sum(poisspdf(0:60, 3)) - 1) < 1e-10

    Voir aussi BINOPDF, EXPPDF, NORMPDF.
```

## `prctile`

```
PRCTILE  Centiles d'un échantillon.
    PRCTILE(X,P) rend le centile d'ordre P, P étant entre 0 et 100.

    Syntaxe
       y = prctile(x,p)

    Exemples
       prctile(1:100, 50)             % la médiane
       prctile(1:100, [25 75])        % les quartiles
       x = randn(1,10000);
       ecart = prctile(x,75) - prctile(x,25);

    Voir aussi QUANTILE, MEDIAN, SORT, HISTCOUNTS.
```

## `quantile`

```
QUANTILE  Quantiles d'un échantillon.
    QUANTILE(X,P) rend le quantile d'ordre P, P étant entre 0 et 1 — c'est
    PRCTILE avec une autre échelle.

    Syntaxe
       y = quantile(x,p)

    Exemples
       quantile(1:100, 0.5)
       quantile(1:100, [0.25 0.75])

    Voir aussi PRCTILE, MEDIAN, SORT.
```

## `randsample`

```
RANDSAMPLE  Tire au hasard dans une population.
    RANDSAMPLE(N,K) tire K entiers parmi 1..N, sans remise.
    RANDSAMPLE(V,K) tire K éléments de V.
    RANDSAMPLE(...,true) tire avec remise.

    Syntaxe
       y = randsample(n,k)
       y = randsample(v,k)
       y = randsample(v,k,true)

    Exemples
       rng(0);
       y = randsample(10, 3);
       numel(unique(y)) == 3              % sans remise
       randsample([10 20 30], 2);

    Voir aussi RANDPERM, RANDI, RAND, RNG.
```

## `range`

```
RANGE  Étendue : maximum moins minimum.

    Syntaxe
       r = range(x)

    Exemples
       range([3 1 4 1 5])                 % 4
       range(magic(3))                    % par colonnes

    Voir aussi MAX, MIN, STD, PRCTILE.
```

## `std`

```
STD  Écart-type.
    STD(X) rend l'écart-type estimé, normalisé par N-1.
    STD(X,1) normalise par N — l'écart-type de la population.

    Syntaxe
       s = std(x)
       s = std(x,1)
       s = std(x,w,dim)

    Exemples
       std([2 4 4 4 5 5 7 9])         % 2.1381
       std([2 4 4 4 5 5 7 9], 1)      % 2
       std(randn(1,10000)) - 1        % proche de zéro

    Voir aussi VAR, MEAN, MEDIAN, NORMALIZE.
```

## `tpdf`

```
TPDF  Densité de la loi de Student.
    TPDF(X,NU) rend la densité à NU degrés de liberté.

    Syntaxe
       y = tpdf(x,nu)

    Exemples
       tpdf(0, 10) > 0
       abs(tpdf(0, 1) - 1/pi) < 1e-12     % à 1 degré, c'est la loi de Cauchy

    Voir aussi NORMPDF, CHI2PDF, PRCTILE.
```

## `unifrnd`

```
UNIFRND  Tirages selon une loi uniforme.
    UNIFRND(A,B,M,N) tire dans [A,B].

    Syntaxe
       x = unifrnd(a,b)
       x = unifrnd(a,b,m,n)

    Exemples
       rng(0);
       x = unifrnd(-1, 1, 1, 1000);
       all(x >= -1 & x <= 1)

    Voir aussi RAND, NORMRND, RANDI, RNG.
```

## `var`

```
VAR  Variance.
    VAR(X) rend la variance estimée, normalisée par N-1.
    VAR(X,1) normalise par N.

    Syntaxe
       v = var(x)
       v = var(x,1)

    Exemples
       var([1 2 3 4])                 % 1.6667
       abs(var([1 2 3 4]) - std([1 2 3 4])^2) < 1e-12

    Voir aussi STD, MEAN, COV.
```

