# Optimisation et equations differentielles

Fonctions natives du groupe `optimisation`.

## `deval`

```
DEVAL  Évalue la solution d'une équation différentielle entre les pas.
    DEVAL(SOL,T) interpole la solution rendue par un solveur appelé avec
    une seule sortie.

    Syntaxe
       y = deval(sol,t)

    Exemples
       sol = ode45(@(t,y) -y, [0 2], 1);
       y = deval(sol, 1);
       abs(y - exp(-1)) < 1e-4

    Voir aussi ODE45, ODE15S, INTERP1.
```

## `fminbnd`

```
FMINBND  Minimum d'une fonction sur un intervalle.
    FMINBND(F,A,B) cherche le minimum de F entre A et B, par section dorée
    et interpolation parabolique. X est juste à TolX près : 1e-4 par défaut.
    OPTIONS vient d'OPTIMSET : TolX, MaxIter (500), MaxFunEvals (500),
    Display, OutputFcn. PROBLEME est une structure à champs objective, x1,
    x2, solver et options.
    EXITFLAG vaut 1 à la tolérance voulue, 0 au bout du compte, -2 si A > B,
    -1 si OutputFcn arrête la recherche.

    Syntaxe
       x = fminbnd(f,a,b)
       x = fminbnd(f,a,b,options)
       x = fminbnd(probleme)
       [x,fval,exitflag,output] = fminbnd(...)

    Exemples
       abs(fminbnd(@(x) (x-3).^2, 0, 10) - 3) < 1e-4
       [x, f] = fminbnd(@cos, 0, 2*pi);
       abs(x - pi) < 1e-4
       fin = fminbnd(@(x) (x-3).^4, 0, 10, optimset('TolX', 1e-10));

    Voir aussi FMINSEARCH, FMINUNC, FZERO, OPTIMSET.
```

## `fminsearch`

```
FMINSEARCH  Minimum sans dérivées, par simplexe de Nelder-Mead.
    FMINSEARCH(F,X0) minimise F à partir de X0, X0 pouvant être un
    vecteur : c'est la méthode à prendre quand on n'a pas le gradient.
    X et F(X) sont justes à TolX et TolFun près : 1e-4 par défaut.
    OPTIONS vient d'OPTIMSET : TolX, TolFun, MaxIter et MaxFunEvals (200 fois
    le nombre d'inconnues), Display, OutputFcn. PROBLEME est une structure à
    champs objective, x0, solver et options.
    EXITFLAG vaut 1 aux tolérances voulues, 0 au bout du compte, -1 si
    OutputFcn arrête la recherche.

    Syntaxe
       x = fminsearch(f,x0)
       x = fminsearch(f,x0,options)
       x = fminsearch(probleme)
       [x,fval,exitflag,output] = fminsearch(...)

    Exemples
       x = fminsearch(@(v) (v(1)-1)^2 + (v(2)-2)^2, [0 0]);
       norm(x - [1 2]) < 1e-3
       rosenbrock = @(v) (1-v(1))^2 + 100*(v(2)-v(1)^2)^2;
       xr = fminsearch(rosenbrock, [-1.2 1]);
       fin = fminsearch(rosenbrock, [-1.2 1], optimset('TolX', 1e-10, 'TolFun', 1e-10));

    Voir aussi FMINBND, FMINUNC, FSOLVE, OPTIMSET.
```

## `fsolve`

```
FSOLVE  Résout un système d'équations non linéaires.
    FSOLVE(F,X0) cherche X tel que F(X) = 0, à partir de X0.
    OPTIONS vient d'OPTIMOPTIONS ou d'OPTIMSET : MaxIterations (400),
    MaxFunctionEvaluations, SpecifyObjectiveGradient — F rend alors aussi son
    jacobien —, Display, OutputFcn. PROBLEME est une structure à champs
    objective, x0, solver et options.
    EXITFLAG vaut 1 pour une solution, -2 si la recherche s'arrête ailleurs,
    0 au bout du compte, -1 si OutputFcn l'arrête. JACOBIEN est celui de F
    en X.

    Syntaxe
       x = fsolve(f,x0)
       x = fsolve(f,x0,options)
       x = fsolve(probleme)
       [x,fval,exitflag,output,jacobien] = fsolve(...)

    Exemples
       f = @(v) [v(1)^2 + v(2)^2 - 1; v(1) - v(2)];
       x = fsolve(f, [1 0]);
       norm(f(x)) < 1e-6
       [x, valeur, drapeau] = fsolve(@(x) x^2 + 1, 1);
       drapeau                                % -2 : pas de racine réelle

    Voir aussi FZERO, FMINSEARCH, MLDIVIDE, LSQNONNEG.
```

## `fzero`

```
FZERO  Racine d'une fonction d'une variable.
    FZERO(F,X0) cherche une racine près de X0 : l'intervalle s'élargit
    autour de X0 jusqu'à ce que F y change de signe.
    FZERO(F,[A B]) cherche entre A et B, où F doit changer de signe.
    OPTIONS vient d'OPTIMSET : TolX (eps), Display, OutputFcn. PROBLEME est
    une structure à champs objective, x0, solver et options.
    EXITFLAG vaut 1 pour une racine, -5 près d'un pôle, -6 si F ne change
    pas de signe — X est alors NaN —, -3 et -4 pour une valeur infinie ou
    complexe, -1 si OutputFcn arrête la recherche. OUTPUT compte les tours
    et les évaluations.

    Syntaxe
       x = fzero(f,x0)
       x = fzero(f,[a b])
       x = fzero(f,x0,options)
       x = fzero(probleme)
       [x,fval,exitflag,output] = fzero(...)

    Exemples
       fzero(@cos, 1)                         % pi/2
       fzero(@(x) x^2 - 2, [0 2])             % sqrt(2)
       abs(fzero(@(x) x^3 - x - 2, 1.5) - 1.5214) < 1e-3
       [x, f, drapeau, bilan] = fzero(@(x) exp(-exp(-x)) - x, [0 1]);
       bilan.funcCount                        % 7

    Voir aussi FSOLVE, FMINBND, ROOTS, FMINSEARCH, OPTIMSET.
```

## `integral`

```
INTEGRAL  Intégrale définie d'une fonction.
    INTEGRAL(F,A,B) intègre F de A à B, F étant une poignée vectorisée.

    Syntaxe
       q = integral(f,a,b)

    Exemples
       integral(@(x) sin(x), 0, pi)           % 2
       abs(integral(@(x) exp(-x.^2), -5, 5) - sqrt(pi)) < 1e-6

    Voir aussi TRAPZ, QUAD, QUADGK, INTEGRAL2, ODE45.
```

## `integral2`

```
INTEGRAL2  Intégrale double.
    INTEGRAL2(F,A,B,C,D) intègre F(x,y) sur le rectangle [A,B]x[C,D].

    La règle est celle de Gauss-Legendre à dix points, appliquée sur une
    grille de douze panneaux par côté. Les nœuds sont les racines du
    polynôme de Legendre, calculées par la méthode de Newton et non
    recopiées d'une table ; les poids s'en déduisent. Une telle règle
    intègre exactement tout polynôme de degré dix-neuf, ce qui est deux
    fois mieux qu'une règle à pas fixe du même coût.

    Le découpage en panneaux rattrape ce que la règle seule ne peut pas :
    une fonction qui varie vite sur l'intervalle entier n'est bien
    approchée par un polynôme que morceau par morceau.

    Syntaxe
       q = integral2(f,a,b,c,d)

    Exemples
       abs(integral2(@(x,y) ones(size(x)), 0, 2, 0, 3) - 6) < 1e-10
       abs(integral2(@(x,y) x.*y, 0, 1, 0, 1) - 0.25) < 1e-12
       abs(integral2(@(x,y) sin(x).*cos(y), 0, pi, 0, pi/2) - 2) < 1e-10

    Voir aussi INTEGRAL, INTEGRAL3, QUAD2D, TRAPZ.
```

## `integral3`

```
INTEGRAL3  Intégrale triple.
    INTEGRAL3(F,A,B,C,D,E,G) intègre F(x,y,z) sur le pavé
    [A,B]x[C,D]x[E,G], par la même règle de Gauss-Legendre tensorielle
    qu'INTEGRAL2, à huit points et six panneaux par côté.

    Le coût croît comme la puissance trois du nombre de points : c'est la
    malédiction de la dimension, et la raison pour laquelle une intégrale
    en dimension supérieure à trois ou quatre se calcule par méthode de
    Monte-Carlo plutôt que par règle tensorielle.

    Syntaxe
       q = integral3(f,a,b,c,d,e,g)

    Exemples
       abs(integral3(@(x,y,z) ones(size(x)), 0, 1, 0, 1, 0, 1) - 1) < 1e-10
       abs(integral3(@(x,y,z) x.*y.*z, 0, 1, 0, 1, 0, 1) - 0.125) < 1e-12
       abs(integral3(@(x,y,z) x+y+z, 0, 1, 0, 1, 0, 1) - 1.5) < 1e-10

    Voir aussi INTEGRAL, INTEGRAL2, QUAD2D.
```

## `lsqnonneg`

```
LSQNONNEG  Moindres carrés à solution positive.
    LSQNONNEG(C,D) minimise ||C*x - d|| sous la contrainte x >= 0.

    Syntaxe
       x = lsqnonneg(C,d)

    Exemples
       C = [1 0; 0 1; 1 1];
       d = [1; -1; 1];
       x = lsqnonneg(C, d);
       all(x >= 0)

    Voir aussi MLDIVIDE, PINV, FMINSEARCH, FSOLVE.
```

## `ode113`

```
ODE113  Résout une équation différentielle, méthode à pas multiples.
    Utile quand la fonction est coûteuse à évaluer et la solution lisse.

    Syntaxe
       [t,y] = ode113(f,[t0 tf],y0)

    Exemples
       [t, y] = ode113(@(t,y) -y, [0 2], 1);
       abs(y(end) - exp(-2)) < 1e-3

    Voir aussi ODE45, ODE23, ODE15S.
```

## `ode15s`

```
ODE15S  Résout une équation différentielle raide.
    [T,Y] = ODE15S(F,[T0 TF],Y0) convient quand les échelles de temps sont
    très différentes — là où ODE45 avance à pas minuscules.

    Syntaxe
       [t,y] = ode15s(f,[t0 tf],y0)

    Exemples
       [t, y] = ode15s(@(t,y) -1000*(y - cos(t)), [0 1], 0);
       numel(t) > 1

    Voir aussi ODE45, ODE23S, ODESET.
```

## `ode23`

```
ODE23  Résout une équation différentielle, Runge-Kutta 2(3).
    Moins précis qu'ODE45 mais moins coûteux par pas : utile quand la
    tolérance demandée est lâche.

    Syntaxe
       [t,y] = ode23(f,[t0 tf],y0)

    Exemples
       [t, y] = ode23(@(t,y) -y, [0 2], 1);
       abs(y(end) - exp(-2)) < 1e-2

    Voir aussi ODE45, ODE113, ODE15S, ODESET.
```

## `ode23s`

```
ODE23S  Résout une équation différentielle raide, ordre 2(3).
    Solveur à un pas, utile quand la raideur est modérée et que la
    tolérance demandée est lâche.

    Syntaxe
       [t,y] = ode23s(f,[t0 tf],y0)

    Exemples
       [t, y] = ode23s(@(t,y) -50*y, [0 1], 1);
       abs(y(end)) < 1e-3

    Voir aussi ODE15S, ODE23T, ODE23TB, ODE45, ODESET.
```

## `ode23t`

```
ODE23T  Résout une équation différentielle raide, règle du trapèze.
    Sans amortissement numérique : c'est le solveur des problèmes
    conservatifs modérément raides.

    Syntaxe
       [t,y] = ode23t(f,[t0 tf],y0)

    Exemples
       [t, y] = ode23t(@(t,y) -10*y, [0 1], 1);
       abs(y(end) - exp(-10)) < 1e-2

    Voir aussi ODE15S, ODE23S, ODE23TB, ODESET.
```

## `ode23tb`

```
ODE23TB  Résout une équation différentielle raide, trapèze puis BDF2.

    Syntaxe
       [t,y] = ode23tb(f,[t0 tf],y0)

    Exemples
       [t, y] = ode23tb(@(t,y) -20*y, [0 1], 1);
       abs(y(end)) < 1e-2

    Voir aussi ODE15S, ODE23S, ODE23T, ODESET.
```

## `ode45`

```
ODE45  Résout une équation différentielle, méthode de Runge-Kutta 4(5).
    [T,Y] = ODE45(F,[T0 TF],Y0) intègre y' = f(t,y) de T0 à TF depuis Y0.
    C'est le solveur à essayer en premier ; ODE15S est pour les problèmes
    raides.

    Syntaxe
       [t,y] = ode45(f,[t0 tf],y0)
       [t,y] = ode45(f,tspan,y0,options)

    Exemples
       [t, y] = ode45(@(t,y) -2*y, [0 3], 1);
       abs(y(end) - exp(-6)) < 1e-4

       % Un oscillateur : y'' + y = 0, écrit en système d'ordre 1.
       [t, y] = ode45(@(t,v) [v(2); -v(1)], [0 2*pi], [1; 0]);
       abs(y(end,1) - 1) < 1e-3

    Voir aussi ODE23, ODE15S, ODESET, DEVAL, INTEGRAL.
```

## `odeget`

```
ODEGET  Lit une option de solveur différentiel.

    Syntaxe
       v = odeget(options,'Nom')
       v = odeget(options,'Nom',defaut)

    Exemples
       options = odeset('RelTol', 1e-7);
       odeget(options, 'RelTol')
       odeget(options, 'AbsTol', 1e-6)

    Voir aussi ODESET, ODE45, OPTIMGET.
```

## `odeset`

```
ODESET  Options des solveurs d'équations différentielles.
    ODESET('Nom',valeur,...) construit la structure d'options :
    'RelTol', 'AbsTol', 'MaxStep'.

    Syntaxe
       options = odeset('Nom',valeur,...)

    Exemples
       options = odeset('RelTol', 1e-8, 'AbsTol', 1e-10);
       [t, y] = ode45(@(t,y) -y, [0 1], 1, options);
       abs(y(end) - exp(-1)) < 1e-7

    Voir aussi ODEGET, ODE45, ODE15S, OPTIMSET.
```

## `optimget`

```
OPTIMGET  Lit une option d'optimisation.
    OPTIMGET(OPTIONS,'Nom',DEFAUT) rend la valeur, ou le défaut si elle
    n'est pas posée.

    Syntaxe
       v = optimget(options,'Nom')
       v = optimget(options,'Nom',defaut)

    Exemples
       options = optimset('TolX', 1e-8);
       optimget(options, 'TolX')
       optimget(options, 'MaxIter', 400)

    Voir aussi OPTIMSET, ODEGET.
```

## `optimset`

```
OPTIMSET  Options des solveurs d'optimisation.
    OPTIMSET('Nom',valeur,...) construit la structure : 'TolX', 'TolFun',
    'MaxIter', 'MaxFunEvals', 'Display', 'OutputFcn'. Les noms se
    reconnaissent sans égard à la casse, et par leur début.
    OPTIMSET(ANCIENNES,'Nom',valeur,...) change une structure ;
    OPTIMSET(ANCIENNES,NOUVELLES) y pose ce que l'autre définit.
    OPTIMSET('fzero') rend les réglages par défaut d'un solveur : fzero,
    fminbnd ou fminsearch.

    Syntaxe
       options = optimset('Nom',valeur,...)
       options = optimset(anciennes,'Nom',valeur,...)
       options = optimset(anciennes,nouvelles)
       options = optimset(solveur)

    Exemples
       options = optimset('TolX', 1e-10);
       x = fminbnd(@(x) (x-3)^2, 0, 10, options);
       abs(x - 3) < 1e-6
       options = optimset(options, 'MaxIter', 100);
       optimget(options, 'TolX')

    Voir aussi OPTIMGET, FMINBND, FMINSEARCH, ODESET.
```

## `quad`

```
QUAD  Intégrale définie, forme historique.
    QUAD(F,A,B) intègre F de A à B. INTEGRAL lui est préférée dans du
    code neuf.

    Syntaxe
       q = quad(f,a,b)

    Exemples
       abs(quad(@sin, 0, pi) - 2) < 1e-6
       abs(quad(@(x) x.^2, 0, 3) - 9) < 1e-6

    Voir aussi INTEGRAL, QUADGK, TRAPZ.
```

## `quad2d`

```
QUAD2D  Intégrale double, nom historique.
    QUAD2D(F,A,B,C,D) fait ce que fait INTEGRAL2 : c'est le nom d'avant
    R2012a, gardé pour les programmes qui l'emploient encore.

    Syntaxe
       q = quad2d(f,a,b,c,d)

    Exemples
       abs(quad2d(@(x,y) x.*y, 0, 1, 0, 1) - 0.25) < 1e-12
       abs(quad2d(@(x,y) ones(size(x)), 0, 2, 0, 3) - 6) < 1e-10

    Voir aussi INTEGRAL2, INTEGRAL3, INTEGRAL.
```

## `quadgk`

```
QUADGK  Intégrale par quadrature de Gauss-Kronrod.
    QUADGK(F,A,B) convient aux intégrandes difficiles et aux bornes
    infinies.

    Syntaxe
       q = quadgk(f,a,b)

    Exemples
       abs(quadgk(@(x) exp(-x.^2), -Inf, Inf) - sqrt(pi)) < 1e-6
       abs(quadgk(@sin, 0, pi) - 2) < 1e-8

    Voir aussi INTEGRAL, QUAD, TRAPZ.
```

