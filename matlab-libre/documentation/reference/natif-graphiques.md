# graphiques

Fonctions natives du groupe `graphiques`.

## `matlibre_courant`

```
MATLIBRE_COURANT  Points des lignes de courant (interne à STREAM2 et STREAM3).
    Fonction interne : elle n'existe pas dans MATLAB.
    C = MATLIBRE_COURANT(GRILLES,VITESSES,DEPARTS,[PAS MAXIMUM]) suit le
    champ depuis chaque ligne de DEPARTS. GRILLES et VITESSES sont des
    cellules de deux ou trois éléments. Chaque pas avance de PAS maille, par
    la méthode du point milieu, jusqu'à sortir de la grille, trouver une
    vitesse nulle ou atteindre MAXIMUM points.

    Syntaxe
       C = matlibre_courant(grilles, vitesses, departs, [pas maximum])

    Exemples
       [x, y] = meshgrid(0:4);
       c = matlibre_courant({0:4, 0:4}, {ones(5), zeros(5)}, [0 1], [0.5 100]);
       c{1}(end, :)   % 4  1

    Voir aussi STREAM2, STREAM3, STREAMLINE.
```

## `matlibre_isocaps`

```
MATLIBRE_ISOCAPS  Triangles des bouchons d'une surface (interne à ISOCAPS).
    Fonction interne : elle n'existe pas dans MATLAB.
    [F,S,C] = MATLIBRE_ISOCAPS(X,Y,Z,V,VALEUR,DESSOUS,PLANS) découpe, sur
    les faces du volume que PLANS désigne — six logiques : xmin, xmax,
    ymin, ymax, zmin, zmax —, la région où V dépasse VALEUR, ou celle où
    il reste en dessous si DESSOUS vaut true. C donne V aux sommets.

    Syntaxe
       [F,S,C] = matlibre_isocaps(X,Y,Z,V,valeur,dessous,plans)

    Exemples
       [x, y, z] = meshgrid(0:1);
       [f, s] = matlibre_isocaps(x, y, z, x, -1, false, true(1, 6));
       size(f)   % 12  3, deux triangles par face du cube

    Voir aussi ISOCAPS, MATLIBRE_ISOSURFACE.
```

## `matlibre_isosurface`

```
MATLIBRE_ISOSURFACE  Triangles d'une surface de niveau (interne à ISOSURFACE).
    Fonction interne : elle n'existe pas dans MATLAB.
    [F,S,C] = MATLIBRE_ISOSURFACE(X,Y,Z,V,VALEUR,COULEURS,PARTAGE) parcourt
    la grille cube par cube. F numérote trois sommets par triangle, S donne
    leurs coordonnées, et C les couleurs interpolées, si COULEURS n'est pas
    vide. PARTAGE à true donne un seul sommet aux triangles voisins.

    Syntaxe
       [F,S,C] = matlibre_isosurface(X,Y,Z,V,valeur,couleurs,partage)

    Exemples
       [x, y, z] = meshgrid(-1:1);
       v = -(abs(x) + abs(y) + abs(z));
       [f, s] = matlibre_isosurface(x, y, z, v, -0.5, [], true);
       size(f)   % 8  3, un octaèdre

    Voir aussi ISOSURFACE, MATLIBRE_ISOCAPS.
```

