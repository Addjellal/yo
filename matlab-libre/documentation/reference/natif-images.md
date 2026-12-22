# images

Fonctions natives du groupe `images`.

## `matlibre_avi_ajouter`

```
matlibre_avi_ajouter  Ajoute une image a une video (interne a VIDEOWRITER).
```

## `matlibre_avi_creer`

```
matlibre_avi_creer  Cree une video AVI (interne a VIDEOWRITER).
```

## `matlibre_avi_fermer`

```
matlibre_avi_fermer  Referme une video (interne a VIDEOWRITER).
```

## `matlibre_avi_lire`

```
matlibre_avi_lire  Lit des images d'une video (interne a VIDEOREADER).
```

## `matlibre_avi_ouvrir`

```
matlibre_avi_ouvrir  Ouvre une video AVI (interne a VIDEOREADER).
```

## `matlibre_jpeg_ecrire`

```
matlibre_jpeg_ecrire  Ecrit un fichier JPEG (interne a IMWRITE).
```

## `matlibre_jpeg_entete`

```
matlibre_jpeg_entete  L'en-tete d'un JPEG (interne a IMFINFO).
```

## `matlibre_jpeg_lire`

```
matlibre_jpeg_lire  Lit un fichier JPEG (interne a IMREAD).
```

## `matlibre_png_ecrire`

```
MATLIBRE_PNG_ECRIRE  Écrit un fichier PNG (interne à IMWRITE).
    Fonction interne : elle n'existe pas dans MATLAB. IMWRITE l'appelle
    après avoir converti l'image.
    MATLIBRE_PNG_ECRIRE(X,FICHIER) écrit X, logique (1 bit), uint8 ou
    uint16, en gris (M×N) ou en couleurs vraies (M×N×3).
    MATLIBRE_PNG_ECRIRE(X,FICHIER,MAP) écrit une image indexée : X porte
    des indices partant de zéro, MAP la palette de 0 à 1.
    MATLIBRE_PNG_ECRIRE(X,FICHIER,[],ALPHA) ajoute la transparence.
    Chaque ligne prend le filtre qui la rend la plus petite, et le tout
    est comprimé (DEFLATE).

    Syntaxe
       matlibre_png_ecrire(X,fichier)
       matlibre_png_ecrire(X,fichier,map)
       matlibre_png_ecrire(X,fichier,[],alpha)

    Exemples
       matlibre_png_ecrire(uint8(magic(4)), 'essai.png');
       isfile('essai.png')   % true
       delete('essai.png');

    Voir aussi IMWRITE, MATLIBRE_PNG_LIRE.
```

## `matlibre_png_lire`

```
MATLIBRE_PNG_LIRE  Lit un fichier PNG (interne à IMREAD).
    Fonction interne : elle n'existe pas dans MATLAB. IMREAD l'appelle
    pour un fichier qui porte la signature du PNG.
    [X,MAP,ALPHA] = MATLIBRE_PNG_LIRE(FICHIER) rend les pixels, la
    palette d'une image indexée (doubles de 0 à 1) et la transparence.
    X est logique pour un gris de 1 bit, uint8 de 2 à 8 bits, uint16 en
    16 bits ; les indices d'une image à palette partent de zéro. Gris,
    couleur, palette, alpha et entrelacement Adam7 se lisent, sans
    bibliothèque externe ; un fichier abîmé est refusé.

    Syntaxe
       [X,MAP,ALPHA] = matlibre_png_lire(fichier)

    Exemples
       matlibre_png_ecrire(uint8(magic(4)), 'essai.png');
       x = matlibre_png_lire('essai.png');
       isequal(x, uint8(magic(4)))   % true
       delete('essai.png');

    Voir aussi IMREAD, MATLIBRE_PNG_ECRIRE.
```

