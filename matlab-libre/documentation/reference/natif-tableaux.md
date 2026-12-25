# Reductions et manipulations

Fonctions natives du groupe `tableaux`.

## `accumarray`

```
ACCUMARRAY  Agrège des valeurs par groupe.
    B = ACCUMARRAY(IND,DONNEES) additionne les données de même indice :
    B(k) est la somme des DONNEES(IND == k). Quand IND a plusieurs colonnes,
    chaque ligne est un indice à autant de dimensions, et B un tableau de
    taille max(IND,[],1). IND peut être une cellule de vecteurs, ses
    colonnes. Une donnée scalaire vaut pour tous : c'est un comptage.
    B = ACCUMARRAY(IND,DONNEES,TAILLE) donne sa taille à B.
    B = ACCUMARRAY(IND,DONNEES,TAILLE,F) applique F, au lieu de la somme, à
    la colonne des données de chaque groupe ; F rend un scalaire, ou une
    cellule 1x1. [] pour TAILLE ou pour F prend le défaut.
    B = ACCUMARRAY(IND,DONNEES,TAILLE,F,REMPLISSAGE) donne cette valeur aux
    éléments sans donnée, au lieu de 0.
    B = ACCUMARRAY(IND,DONNEES,TAILLE,F,REMPLISSAGE,true) rend une matrice
    creuse.

    Syntaxe
       B = accumarray(ind,donnees)
       B = accumarray(ind,donnees,taille,f,remplissage,creux)

    Exemples
       accumarray([1;2;1;3], [10;20;30;40])       % [40;20;40]
       accumarray([1 1; 2 2; 3 2; 1 1], 1)        % [2 0; 0 1; 0 1]
       groupes = [1;1;2;2;2];
       valeurs = [3;5;2;4;6];
       accumarray(groupes, valeurs, [], @mean)    % [4;4]
       accumarray(groupes, valeurs, [], @(x) {x}) % les valeurs de chaque groupe

    Voir aussi UNIQUE, HISTCOUNTS, HISTCOUNTS2, SUM, ARRAYFUN.
```

## `all`

```
ALL  Vrai si tous les éléments sont vrais.
    Mêmes formes que ANY.

    Syntaxe
       B = all(A)
       B = all(A,dim)
       B = all(A,'all')

    Exemples

       all([1 1 0])               % 0
       A = magic(3);  B = ones(3);
       if all(size(A) == size(B))
           disp('mêmes dimensions');
       end

    Voir aussi ANY, FIND.
```

## `any`

```
ANY  Vrai si un élément au moins est vrai.
    B = ANY(A) rend vrai s'il existe un élément non nul. Sur une matrice,
    travaille par colonnes.
    B = ANY(A,DIM) travaille selon la dimension DIM.
    B = ANY(A,'all') sur tout le tableau.

    Syntaxe
       B = any(A)
       B = any(A,dim)
       B = any(A,'all')

    Exemples

       any([0 0 1])               % 1
       x = [1 NaN 3];
       if any(isnan(x))
           disp('il y a un NaN');
       end
       A = magic(4);
       any(A(:) < 0)              % un négatif quelque part ?

    Voir aussi ALL, FIND, XOR.
```

## `cross`

```
CROSS  Produit vectoriel.
    CROSS(A,B) rend le produit vectoriel de deux vecteurs de trois
    éléments : perpendiculaire aux deux, de norme égale à l'aire du
    parallélogramme.

    Syntaxe
       c = cross(a,b)

    Exemples
       cross([1 0 0], [0 1 0])            % [0 0 1]
       n = cross([1 2 3], [4 5 6]);
       abs(dot(n, [1 2 3])) < 1e-12       % perpendiculaire, comme il se doit

    Voir aussi DOT, NORM, MTIMES.
```

## `cummax`

```
CUMMAX  Maximum courant.
    CUMMAX(X) rend, à chaque position, le plus grand élément vu jusque-là
    suivant la première dimension qui n'est pas de longueur un — donc
    colonne par colonne sur une matrice, chacune repartant de son propre
    début. CUMMAX(X,DIM) choisit la dimension.
    CUMMAX(...,"reverse") part du dernier élément.

    Un NaN est ignoré : il n'est plus grand que rien, et seuls ceux qui
    précèdent le premier nombre restent. Avec "includenan", tout ce qui
    suit un NaN est NaN.

    Syntaxe
       y = cummax(x)
       y = cummax(x,dim)
       y = cummax(...,direction)
       y = cummax(...,nanflag)

    Exemples
       cummax([3 1 4 1 5])                    % [3 3 4 4 5]
       cummax([3 1 4 1 5], "reverse")         % [5 5 5 5 5]
       isequal(cummax([3 1; 2 4]), [3 1; 3 4])     % par colonne
       isequal(cummax([3 1; 2 4], 2), [3 3; 2 4])  % par ligne
       plafond = cummax(randn(1,10));

    Voir aussi CUMMIN, CUMSUM, MAX, MOVMEAN.
```

## `cummin`

```
CUMMIN  Minimum courant.
    CUMMIN(X) rend, à chaque position, le plus petit élément vu jusque-là.
    Mêmes formes que CUMMAX : la dimension, "reverse", "includenan".

    Syntaxe
       y = cummin(x)
       y = cummin(x,dim)
       y = cummin(...,direction)
       y = cummin(...,nanflag)

    Exemples
       cummin([3 1 4 1 5])                    % [3 1 1 1 1]

    Voir aussi CUMMAX, CUMSUM, MIN.
```

## `cumprod`

```
CUMPROD  Produit cumulé.
    CUMPROD(X) rend les produits successifs.
    CUMPROD(X,DIM) travaille selon la dimension DIM.
    CUMPROD(...,"reverse") part du dernier élément ; "omitnan" compte un NaN
    pour 1.
    Le résultat est de la classe de X (un logique donne un double) : un
    entier sature à chaque pas, un int64 ou un uint64 reste exact.

    Syntaxe
       y = cumprod(x)
       y = cumprod(x,dim)
       y = cumprod(...,direction)
       y = cumprod(...,nanflag)

    Exemples
       cumprod([1 2 3], "reverse")            % [6 6 3]
       cumprod([1 2 3 4])                     % [1 2 6 24]
       cumprod(int8([100 2 -1]))              % [100 127 -127]
       cumprod([1 2; 3 4])
       factorielles = cumprod(1:5)

    Voir aussi CUMSUM, PROD, CUMMAX, CUMMIN.
```

## `cumsum`

```
CUMSUM  Somme cumulée.
    B = CUMSUM(A) rend les sommes partielles : B(k) est la somme des k
    premiers éléments. Sur une matrice, travaille par colonnes.
    B = CUMSUM(A,DIM) selon la dimension DIM.
    B = CUMSUM(...,"reverse") cumule du dernier élément au premier.
    B = CUMSUM(...,"omitnan") compte un NaN pour 0 ; sans cela, tout ce qui
    suit un NaN est NaN.
    B est de la classe de A (un logique donne un double) : un entier
    sature à chaque pas, dans l'ordre, et un int64 ou un uint64 se cumule
    exactement, au-delà de 2^53 ; un single cumule en simple précision.

    Syntaxe
       B = cumsum(A)
       B = cumsum(A,dim)
       B = cumsum(...,direction)
       B = cumsum(...,nanflag)

    Exemples
       cumsum([1 2 3], "reverse")     % [6 5 3]
       cumsum([1 NaN 3], "omitnan")   % [1 1 4]

       cumsum([1 2 3 4])              % [1 3 6 10]
       cumsum(int8([100 100 -100]))   % [100 127 27]
       pas = 0.1;  y = sin(0:pas:pi);
       aire = cumsum(y) * pas;        % intégration rectangulaire

    Voir aussi SUM, CUMPROD, DIFF, TRAPZ.
```

## `cumtrapz`

```
CUMTRAPZ  Intégrale cumulée par trapèzes.
    CUMTRAPZ(Y) rend l'intégrale à chaque point.
    CUMTRAPZ(X,Y) le fait en fonction de X.

    Syntaxe
       q = cumtrapz(y)
       q = cumtrapz(x,y)

    Exemples
       x = linspace(0, pi, 200);
       aire = cumtrapz(x, sin(x));
       abs(aire(end) - 2) < 1e-3

    Voir aussi TRAPZ, CUMSUM, INTEGRAL.
```

## `diag`

```
DIAG  Diagonale d'une matrice, ou matrice diagonale.
    DIAG(V), V étant un vecteur, rend la matrice carrée dont la diagonale
    est V.
    DIAG(A), A étant une matrice, rend sa diagonale en colonne.
    DIAG(X,K) travaille sur la K-ième diagonale : K>0 au-dessus, K<0
    en dessous. Le résultat est de la classe de X.

    Syntaxe
       D = diag(v)
       v = diag(A)
       X = diag(x,k)

    Exemples
       diag([1 2 3])              % matrice 3x3
       diag(magic(3))             % la diagonale, en colonne
       diag([1 1], 1)             % surdiagonale
       trace(magic(3)) == sum(diag(magic(3)))

    Voir aussi TRIL, TRIU, EYE, TRACE, SPDIAGS.
```

## `diff`

```
DIFF  Différences entre éléments voisins.
    Y = DIFF(X) rend X(2:end) - X(1:end-1) : un élément de moins que X.
    Y = DIFF(X,N) applique DIFF N fois.
    Y = DIFF(X,N,DIM) selon la dimension DIM.
    La différence est celle de MATLAB : un tableau d'entiers la donne
    dans sa classe, saturée (exacte pour un int64), un single reste single.

    Syntaxe
       Y = diff(X)
       Y = diff(X,n)
       Y = diff(X,n,dim)

    Exemples

       diff([1 4 9 16])               % [3 5 7]
       diff(uint8([5 3]))             % 0 : la classe uint8 sature
       x = 0:0.1:1;  y = x.^2;
       pente = diff(y) ./ diff(x);    % dérivée approchée
       if all(diff(x) > 0)
           disp('x est croissant');
       end

    Voir aussi CUMSUM, GRADIENT, SORT, ISSORTED.
```

## `dot`

```
DOT  Produit scalaire.
    DOT(A,B) rend la somme des produits terme à terme.

    Syntaxe
       s = dot(a,b)

    Exemples
       dot([1 2 3], [4 5 6])              % 32
       a = [1 0]; b = [0 1];
       dot(a, b) == 0                     % orthogonaux
       norm(a)^2 - dot(a,a) < 1e-12

    Voir aussi CROSS, NORM, SUM, MTIMES.
```

## `find`

```
FIND  Indices des éléments non nuls.
    I = FIND(X) rend les indices linéaires des éléments non nuls de X.
    I = FIND(X,K) rend les K premiers.
    I = FIND(X,K,'last') rend les K derniers.
    [R,C] = FIND(X) rend les indices de ligne et de colonne.
    [R,C,V] = FIND(X) rend en plus les valeurs.

    FIND s'emploie surtout sur un test : FIND(A > 3).

    Syntaxe
       k = find(X)
       k = find(X,n)
       k = find(X,n,direction)
       [row,col] = find(___)

    Exemples

       find([0 3 0 7])            % [2 4]
       A = magic(4);
       find(A > 5)                % où A dépasse 5
       A(find(A < 0)) = 0;        % ou plus simplement A(A < 0) = 0

    Voir aussi ANY, ALL, NNZ, LOGICAL.
```

## `histc`

```
HISTC  Compte les valeurs par classe, forme historique.
    HISTC(X,BORDS) compte : la dernière case reçoit les valeurs
    exactement égales au dernier bord. HISTCOUNTS lui est préférée.

    Syntaxe
       n = histc(x,bords)

    Exemples
       histc([1 2 2 3], [1 2 3])
       sum(histc([1 2 2 3], [1 2 3]))     % 4

    Voir aussi HISTCOUNTS, HIST, HISTOGRAM.
```

## `intersect`

```
INTERSECT  Éléments communs à deux ensembles.
    INTERSECT(A,B) rend les valeurs présentes dans les deux, triées et
    sans répétition.
    [C,IA,IB] = INTERSECT(A,B) rend aussi où elles se trouvent.

    Syntaxe
       c = intersect(a,b)
       [c,ia,ib] = intersect(a,b)

    Exemples
       intersect([1 2 3 4], [3 4 5])          % [3 4]
       intersect({'a','b'}, {'b','c'})
       [c,ia,ib] = intersect([5 1 3], [3 5]);

    Voir aussi UNION, SETDIFF, ISMEMBER, UNIQUE.
```

## `ismember`

```
ISMEMBER  Test d'appartenance.
    TF = ISMEMBER(A,S) rend un tableau logique de la taille de A, vrai
    là où l'élément se trouve dans S.
    [TF,LOC] = ISMEMBER(A,S) rend en plus l'indice dans S, ou 0.
    ISMEMBER(A,S,'rows') travaille sur les lignes.

    Syntaxe
       tf = ismember(A,S)
       [tf,loc] = ismember(A,S)

    Exemples

       ismember(3, [1 2 3])           % 1
       ismember([1 5], [1 2 3])       % [1 0]
       x = 1:10;  aRetirer = [3 7];
       x(ismember(x, aRetirer)) = [];

    Voir aussi UNIQUE, INTERSECT, SETDIFF, ANY, CONTAINS.
```

## `kron`

```
KRON  Produit de Kronecker.
    KRON(A,B) remplace chaque élément a de A par a*B : le résultat est de
    taille (m1*m2) par (n1*n2).

    Syntaxe
       K = kron(A,B)

    Exemples
       kron(eye(2), [1 2; 3 4])
       size(kron(ones(2,3), ones(4,5)))   % [8 15]

    Voir aussi REPMAT, DIAG, MTIMES.
```

## `magic`

```
MAGIC  Carré magique d'ordre N.
    MAGIC(N) rend une matrice N par N des entiers 1 à N², dont toutes les
    lignes, colonnes et diagonales ont la même somme.

    Syntaxe
       M = magic(n)

    Exemples
       magic(3)
       sum(magic(4))              % la même somme partout
       sum(magic(4), 2)'

    Voir aussi ONES, EYE, RAND, HILB.
```

## `max`

```
MAX  Plus grand élément.
    M = MAX(A) rend le plus grand élément d'un vecteur, ou le plus grand
    de chaque colonne d'une matrice.
    [M,I] = MAX(A) rend en plus l'indice où il se trouve.
    C = MAX(A,B) compare A et B terme à terme.
    M = MAX(A,[],DIM) travaille selon la dimension DIM.

    DIM peut nommer plusieurs dimensions : MAX(A,[],[1 2]) réduit chaque
    page. MAX(A,[],"all") réduit tout le tableau.
    [M,I] = MAX(A,[],...,"linear") rend dans I des indices linéaires dans A.

    Les NaN sont ignorés ; avec "includemissing" (ou "includenan"), un seul
    suffit à rendre NaN. Pour des complexes, MAX compare les modules, puis
    les arguments ; ComparisonMethod="real" compare les parties réelles,
    "abs" les modules, même pour des réels.

    Syntaxe
       M = max(A)
       [M,I] = max(A)
       C = max(A,B)
       M = max(A,[],dim)
       M = max(A,[],vecdim)
       M = max(A,[],'all')
       M = max(...,missingflag)
       [M,I] = max(A,[],...,'linear')
       M = max(...,'ComparisonMethod',methode)

    Exemples
       max([3 1 4 1 5])      % 5
       max([1 NaN 3], [], "includenan")                  % NaN
       max([-1 2 -9], [], "ComparisonMethod", "abs")     % -9
       [m,i] = max([3 1 4]); % m = 4, i = 3
       max([1 2], [3 0])     % [3 2]

    Voir aussi MIN, SORT, BOUNDS, CUMMAX.
```

## `min`

```
MIN  Plus petit élément.
    Mêmes formes et mêmes options que MAX, pour le minimum.

    Syntaxe
       M = min(A)
       [M,I] = min(A)
       C = min(A,B)
       M = min(A,[],dim)
       M = min(A,[],vecdim)
       M = min(A,[],'all')
       M = min(...,missingflag)
       [M,I] = min(A,[],...,'linear')

    Exemples
       min([3 1 4 1 5])      % 1
       [m,i] = min([3 1 4]); % m = 1, i = 2

    Voir aussi MAX, SORT, BOUNDS.
```

## `prod`

```
PROD  Produit des éléments.
    P = PROD(A) multiplie les colonnes d'une matrice, ou les éléments
    d'un vecteur.
    P = PROD(A,DIM) multiplie selon la dimension DIM.

    Syntaxe
       P = prod(A)
       P = prod(A,dim)

    Exemples
       prod([1 2 3 4])       % 24
       prod([1 2; 3 4])      % [3 8]

    Voir aussi SUM, CUMPROD, FACTORIAL.
```

## `setdiff`

```
SETDIFF  Éléments de A absents de B.
    SETDIFF(A,B) rend les valeurs de A qui ne sont pas dans B, triées et
    sans répétition.

    Syntaxe
       c = setdiff(a,b)

    Exemples
       setdiff([1 2 3 4], [2 4])              % [1 3]
       setdiff({'a','b','c'}, {'b'})

    Voir aussi UNION, INTERSECT, ISMEMBER, UNIQUE.
```

## `sort`

```
SORT  Trie dans l'ordre croissant.
    B = SORT(A) trie les colonnes d'une matrice, ou les éléments d'un
    vecteur, dans l'ordre croissant.
    B = SORT(A,'descend') trie dans l'ordre décroissant.
    [B,I] = SORT(A) rend en plus la permutation : B = A(I).
    B = SORT(A,DIM) trie selon la dimension DIM.

    Les NaN sont placés en fin dans l'ordre croissant, en tête dans
    l'ordre décroissant. Un complexe est trié par module, puis par
    argument dans ]-pi, pi]. Le tri est stable. Les chaînes suivent
    l'ordre des codes de leurs caractères, colonne par colonne.

    SORT(...,'MissingPlacement',P) place les valeurs manquantes : 'auto'
    (défaut), 'first' en tête, 'last' en fin.
    SORT(...,'ComparisonMethod',M) compare selon la valeur, 'real', ou
    selon le module, 'abs' ; 'auto' prend 'real' pour des réels et 'abs'
    pour des complexes.

    Syntaxe
       B = sort(A)
       B = sort(A,direction)
       B = sort(A,dim,direction)
       B = sort(___,Name,Value)
       [B,I] = sort(___)

    Exemples

       sort([3 1 2])              % [1 2 3]
       sort([3 1 2], 'descend')   % [3 2 1]
       sort([1 NaN 3], 'descend') % [NaN 3 1]
       sort([2 NaN 1], 'MissingPlacement', 'first')    % [NaN 1 2]
       sort([1 -3 2], 'ComparisonMethod', 'abs')       % [1 2 -3]
       sort(["poire" "ananas" "Kiwi"])                 % "Kiwi" "ananas" "poire"
       cle = [30 10 20];
       tableau = ['c'; 'a'; 'b'];
       [~,i] = sort(cle);         % trier autre chose par la même clé
       tableau = tableau(i,:);

    Voir aussi SORTROWS, UNIQUE, MAX, MIN, ISSORTED.
```

## `sortrows`

```
SORTROWS  Trie les lignes d'une matrice.
    SORTROWS(A) trie sur la première colonne, puis la deuxième, etc.
    SORTROWS(A,COL) trie sur la colonne COL ; COL négative trie à
    l'envers.
    [B,I] = SORTROWS(...) rend aussi la permutation.

    Syntaxe
       B = sortrows(A)
       B = sortrows(A,col)
       [B,i] = sortrows(...)

    Exemples
       A = [3 1; 1 2; 2 3];
       sortrows(A)
       sortrows(A, 2)
       sortrows(A, -1)                % décroissant

    Voir aussi SORT, UNIQUE, ISSORTED.
```

## `sum`

```
SUM  Somme des éléments.
    S = SUM(A) somme les colonnes d'une matrice, ou les éléments d'un
    vecteur.
    S = SUM(A,DIM) somme selon la dimension DIM.
    S = SUM(...,'omitnan') ignore les NaN.
    S = SUM(...,TYPE) fixe la classe de S : 'default' (un single reste
    single, tout le reste donne un double — un entier aussi), 'double', ou
    'native' (la classe de A : un entier sature à chaque pas, dans
    l'ordre, et un int64 se somme exactement sur ses 64 bits).

    Syntaxe
       S = sum(A)
       S = sum(A,dim)
       S = sum(A,'all')
       S = sum(___,'omitnan')
       S = sum(___,'native')

    Exemples

       sum([1 2 3])          % 6
       sum([1 2; 3 4])       % [4 6]   — par colonnes
       sum([1 2; 3 4], 2)    % [3; 7]  — par lignes
       A = magic(4);
       sum(A(:))             % somme de tout
       sum(int8([100 100]), 'native')   % 127 : la classe int8 sature

    Voir aussi PROD, CUMSUM, MEAN, MAX, MIN.
```

## `trapz`

```
TRAPZ  Intégration par la méthode des trapèzes.
    TRAPZ(Y) intègre avec un pas de 1, suivant la première dimension qui
    n'est pas de longueur un — donc colonne par colonne sur une matrice.
    TRAPZ(X,Y) intègre Y en fonction de X.
    TRAPZ(Y,DIM) et TRAPZ(X,Y,DIM) choisissent la dimension. Un second
    argument scalaire est une dimension, non une abscisse.

    La règle des trapèzes est exacte sur les fonctions affines et
    d'ordre deux ailleurs : doubler les points divise l'erreur par
    quatre.

    Syntaxe
       q = trapz(y)
       q = trapz(x,y)
       q = trapz(y,dim)
       q = trapz(x,y,dim)

    Exemples
       x = linspace(0, pi, 1000);
       abs(trapz(x, sin(x)) - 2) < 1e-4       % l'aire vaut 2
       trapz([1 1 1])                         % 2
       isequal(trapz(ones(3,4), 2), [3;3;3])  % une valeur par ligne
       isequal(trapz(ones(3,4)), [2 2 2 2])   % une valeur par colonne

    Voir aussi CUMTRAPZ, INTEGRAL, SUM, QUAD.
```

## `tril`

```
TRIL  Partie triangulaire inférieure.
    TRIL(A) met à zéro tout ce qui est au-dessus de la diagonale.
    TRIL(A,K) garde tout ce qui est sur ou sous la K-ième diagonale.

    Syntaxe
       L = tril(A)
       L = tril(A,k)

    Exemples
       tril(ones(3))
       tril(magic(4), -1)         % strictement sous la diagonale

    Voir aussi TRIU, DIAG, ISTRIL, LU.
```

## `triu`

```
TRIU  Partie triangulaire supérieure.
    TRIU(A) met à zéro tout ce qui est sous la diagonale.
    TRIU(A,K) garde tout ce qui est sur ou au-dessus de la K-ième diagonale.

    Syntaxe
       U = triu(A)
       U = triu(A,k)

    Exemples
       triu(ones(3))
       triu(magic(4), 1)          % strictement au-dessus

    Voir aussi TRIL, DIAG, ISTRIU, QR.
```

## `union`

```
UNION  Réunion de deux ensembles.
    UNION(A,B) rend toutes les valeurs des deux, triées et sans répétition.

    Syntaxe
       c = union(a,b)

    Exemples
       union([1 2], [2 3])                    % [1 2 3]
       union({'a'}, {'b','a'})

    Voir aussi INTERSECT, SETDIFF, UNIQUE, ISMEMBER.
```

## `unique`

```
UNIQUE  Valeurs distinctes, triées.
    C = UNIQUE(A) rend les valeurs distinctes de A, dans l'ordre
    croissant et sans répétition.
    [C,IA,IC] = UNIQUE(A) rend en plus les indices tels que
    C = A(IA) et A = C(IC).
    C = UNIQUE(A,'stable') garde l'ordre d'apparition.
    C = UNIQUE(A,'rows') travaille sur les lignes d'une matrice.
    [C,IA] = UNIQUE(A,'last') désigne dans IA la dernière occurrence de
    chaque valeur, et non la première.
    C = UNIQUE(T), T une table, rend ses lignes distinctes, rangées par la
    première variable, puis la suivante ; les noms des lignes ne comptent
    pas. D'une timetable, l'instant compte et range les lignes.
    'TreatMissingAsDistinct',false y tient les valeurs manquantes pour
    égales.

    L'ordre est celui de SORT : un complexe se range par module, puis
    par argument. Chaque NaN est distinct et se range en fin.

    Syntaxe
       C = unique(A)
       C = unique(A,'stable')
       C = unique(A,'rows')
       C = unique(A,'last')
       C = unique(T)
       [C,ia,ic] = unique(___)

    Exemples

       unique([3 1 3 2])              % [1 2 3]
       unique([3 1 3 2], 'stable')    % [3 1 2]
       T = table([2;1;2], [5;6;5]);
       height(unique(T))              % 2
       etiquettes = [2 1 2 3 1 2];
       [c,~,ic] = unique(etiquettes);
       comptes = accumarray(ic(:), 1);   % combien de fois chacune

    Voir aussi SORT, ISMEMBER, INTERSECT, UNION, HISTCOUNTS.
```

