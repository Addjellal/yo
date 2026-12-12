# Assertions et tests

Fonctions natives du groupe `tests`.

## `assert`

```
ASSERT  Vérifie une condition, et lève une erreur sinon.
    ASSERT(COND) lève une erreur si COND est faux.
    ASSERT(COND,MESSAGE,...) donne le message, avec le format de SPRINTF.
    ASSERT(COND,ID,MESSAGE,...) donne aussi l'identifiant.

    Syntaxe
       assert(cond)
       assert(cond,message,...)
       assert(cond,id,message,...)

    Exemples
       assert(1 + 1 == 2);
       n = 3;
       assert(n > 0, 'n doit être positif, reçu %d', n);
       try
           assert(false, 'MonModule:rate', 'raté');
       catch e
           disp(e.identifier);
       end

    Voir aussi ERROR, VALIDATEATTRIBUTES, TRY, WARNING.
```

## `assertAlmostEqual`

```
ASSERTALMOSTEQUAL  Vérifie l'égalité à une tolérance près.
    ASSERTALMOSTEQUAL(A,B) accepte un écart de l'ordre de l'arrondi.
    ASSERTALMOSTEQUAL(A,B,TOL) impose la tolérance.

    C'est ce qu'il faut pour comparer des flottants : « 0.1+0.2 == 0.3 »
    est faux.

    Syntaxe
       assertAlmostEqual(a,b)
       assertAlmostEqual(a,b,tol)

    Exemples
       assertAlmostEqual(0.1 + 0.2, 0.3);
       assertAlmostEqual(pi, 3.14159, 1e-4);

    Voir aussi ASSERTEQUAL, ASSERT, EPS.
```

## `assertElementsAlmostEqual`

```
ASSERTELEMENTSALMOSTEQUAL  Compare deux tableaux, élément par élément, à
    une tolérance près.

    Syntaxe
       assertElementsAlmostEqual(a,b)
       assertElementsAlmostEqual(a,b,tol)

    Exemples
       assertElementsAlmostEqual([1 2] + 1e-14, [1 2]);

    Voir aussi ASSERTALMOSTEQUAL, ASSERTEQUAL, ASSERT.
```

## `assertEqual`

```
ASSERTEQUAL  Vérifie l'égalité de deux valeurs, dans un test.
    ASSERTEQUAL(A,B) lève une erreur si A et B diffèrent.

    Syntaxe
       assertEqual(a,b)

    Exemples
       assertEqual([1 2], [1 2]);
       try
           assertEqual(1, 2);
       catch e
           disp('différent, comme attendu');
       end

    Voir aussi ASSERT, ASSERTALMOSTEQUAL, ASSERTERROR, ISEQUAL.
```

## `assertError`

```
ASSERTERROR  Vérifie qu'un appel lève bien une erreur.
    ASSERTERROR(F) échoue si F ne lève rien.
    ASSERTERROR(F,ID) exige en plus l'identifiant.

    Syntaxe
       assertError(f)
       assertError(f,id)

    Exemples
       assertError(@() error('rate'));
       assertError(@() error('Mon:id','rate'), 'Mon:id');

    Voir aussi ASSERT, ERROR, MEXCEPTION, TRY.
```

## `fail`

```
FAIL  Faire échouer un test, avec un message.
    FAIL(MESSAGE) lève une erreur d'identifiant
    « MATLAB:assertion:failed ». C'est ce qu'on écrit dans la branche
    d'un test qui n'aurait jamais dû être atteinte — là où ASSERT n'a
    rien à comparer.

    Syntaxe
       fail(message)

    Exemples
       essai = false;
       try
           fail('cette branche ne devrait pas etre atteinte');
       catch e
           essai = strcmp(e.identifier, 'MATLAB:assertion:failed');
       end
       essai                  % vrai

    Voir aussi ASSERT, ERROR, TRY, MEXCEPTION.
```

## `matlibre_copierObjet`

```
MATLIBRE_COPIEROBJET  Copie superficielle d'un objet poignée.
    C = MATLIBRE_COPIEROBJET(H) rend un nouvel objet de la classe de H,
    dont les propriétés valent celles de H. Le lanceur de matlab.unittest
    en donne une à chaque test. Interne à matlab.unittest.

    Syntaxe
       c = matlibre_copierObjet(h)

    Exemples
       e = event.EventData;
       c = matlibre_copierObjet(e);
       class(c)    % 'event.EventData'

    Voir aussi HANDLE, MATLAB.UNITTEST.TESTCASE.
```

## `matlibre_lancerScript`

```
MATLIBRE_LANCERSCRIPT  Exécute un script de test sous son nom.
    MATLIBRE_LANCERSCRIPT(FICHIER) exécute le script FICHIER dans son
    propre espace de travail : mfilename le nomme, et une erreur se
    rapporte à lui. Interne à runtests.

    Syntaxe
       matlibre_lancerScript(fichier)

    Exemples
       % matlibre_lancerScript('testMonScript.m')
       disp('runtests lance ainsi les scripts de test')

    Voir aussi RUNTESTS, RUN, MFILENAME.
```

## `matlibre_lieuMethode`

```
MATLIBRE_LIEUMETHODE  Fichier et nom d'une méthode, vue d'une classe.
    L = MATLIBRE_LIEUMETHODE(CLASSE, NOM) rend {fichier, nom affiché} :
    pour une méthode de CLASSE ou d'une superclasse, le fichier de la
    classe qui la définit et « Classe.methode » ; pour une fonction locale
    du fichier de CLASSE, « Fichier>fonction » ; sinon {'', NOM}.
    Interne à matlab.unittest (« Stack Information »).

    Syntaxe
       l = matlibre_lieuMethode(classe, nom)

    Exemples
       l = matlibre_lieuMethode('event.EventData', 'inconnue');
       l{2}    % 'inconnue'

    Voir aussi DBSTACK, MATLAB.UNITTEST.TESTCASE.
```

## `matlibre_methodesTest`

```
MATLIBRE_METHODESTEST  Méthodes de test d'une classe.
    S = MATLIBRE_METHODESTEST(NOM) rend, pour une classe, ses méthodes
    Test, TestMethodSetup, TestMethodTeardown, TestClassSetup et
    TestClassTeardown dans l'ordre de déclaration, celles des
    superclasses d'abord, leurs TestTags (Tags), et si elle dérive de
    matlab.unittest.TestCase (EstTestCase) ; [] si NOM n'est pas une
    classe. Interne à matlab.unittest.

    Syntaxe
       s = matlibre_methodesTest(nom)

    Exemples
       s = matlibre_methodesTest('matlab.unittest.TestCase');
       s.EstTestCase    % 1

    Voir aussi RUNTESTS, METACLASS.
```

## `matlibre_texteValeur`

```
MATLIBRE_TEXTEVALEUR  Texte d'une valeur dans un diagnostic de test.
    T = MATLIBRE_TEXTEVALEUR(V) rend V telle que l'écrit un diagnostic de
    matlab.unittest sous « Actual Value: » : son affichage en format long,
    sans la ligne « x = ». Interne à matlab.unittest.

    Syntaxe
       t = matlibre_texteValeur(v)

    Exemples
       strtrim(matlibre_texteValeur(5))    % '5'

    Voir aussi DISP, FORMAT, MATLAB.UNITTEST.TESTCASE.
```

