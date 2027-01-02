% MATLAB de base — fonctions écrites dans le langage lui-même.
%
% Les fonctions élémentaires (zeros, size, sum, fft, plot…) sont natives,
% écrites en C++ dans src/. Ce dossier complète le noyau par ce qui
% s'exprime plus clairement en langage MATLAB.
%
%   nextpow2      - Exposant de la puissance de deux immédiatement supérieure
%   pow2          - 2 élevé à une puissance
%   rat           - Approximation rationnelle
%   perms         - Toutes les permutations
%   vecnorm       - Norme de chaque colonne
%   rescale       - Remise à l'échelle sur [0,1]
%   bounds        - Minimum et maximum en un appel
%   uniquetol     - Valeurs distinctes à une tolérance près
%   ismembertol   - Appartenance à une tolérance près
%   validatestring- Complétion d'une option textuelle
%   iskeyword     - Mot réservé du langage ?
%   matlabroot    - Racine de l'installation
%   peaks         - Surface d'essai à trois bosses
%   humps         - Fonction d'essai à deux pics
%
% Matrices d'essai
%   hadamard      - Colonnes orthogonales de plus et moins un
%   pascal        - Coefficients binomiaux ; déterminant un, très mal
%                   conditionnée
%   compan        - Compagnon d'un polynôme : ses valeurs propres en sont
%                   les racines
%   invhilb       - Inverse exacte de Hilbert, en entiers
%   wilkinson     - Valeurs propres presque confondues deux à deux
%   fliplr2       - (interne) inversion utilisée par les démonstrations
%
% Gestion des toolboxes
%   matlab.addons.installedAddons          - Liste les toolboxes
%   matlab.addons.toolbox.installToolbox   - Installe un dossier
%   matlab.addons.toolbox.uninstallToolbox - Retire une toolbox
%   matlab.addons.toolbox.packageToolbox   - Empaquette en archive
%   matlabroot, matlibre_racine_toolbox    - Racine de l'installation
%   zip, unzip                             - Archives
%   residue     - Décomposition en éléments simples d'une fraction
%                 rationnelle, et son inverse
%   ellipke     - Intégrales elliptiques complètes
%   ellipj      - Fonctions elliptiques de Jacobi
%   convhull    - Enveloppe convexe d'un nuage de points
%   inpolygon   - Points intérieurs à un polygone
%
% Tableaux : formes, ensembles, répétitions
%   repelem       - Répétition élément par élément
%   setxor        - Différence symétrique de deux ensembles
%   shiftdim      - Décalage des dimensions
%   issorted      - Le tableau est-il trié ?
%   issortedrows  - Les lignes sont-elles triées ?
%   convn         - Convolution à N dimensions
%   pagemtimes    - Produit matriciel page par page
%   pagetranspose, pagectranspose - Transposée de chaque page
%   swapbytes     - Inversion de l'ordre des octets
%   celldisp      - Affiche le contenu d'un tableau de cellules
%   namelengthmax - Longueur maximale d'un nom
%   genvarname    - Fabrique des noms de variables valides
%   nthargout     - Ne garder qu'une sortie d'une fonction
%
% Données : classes, groupes, manquants
%   discretize    - Range des valeurs dans des classes
%   histcounts2   - Comptage sur un quadrillage à deux dimensions
%   histogram2    - Histogramme à deux dimensions
%   hist          - Histogramme d'avant HISTOGRAM : effectifs et centres
%   morebins      - Augmente le nombre de classes d'un histogramme
%   fewerbins     - Le diminue
%   ismissing     - Repère les valeurs manquantes
%   rmmissing     - Retire les valeurs manquantes
%   fillmissing   - Comble les valeurs manquantes
%   smoothdata    - Lisse des données bruitées
%   isoutlier     - Repere les valeurs aberrantes
%   filloutliers  - Les remplace
%   rmoutliers    - Les retire
%   standardizeMissing - Traduit un code d'absence en vrai manquant
%   findgroups    - Numérote les groupes d'un classement
%   splitapply    - Applique une fonction groupe par groupe
%   pivot         - Tableau croisé d'une table
%
% Motifs de texte
%   pattern       - Motif de texte ; +, | et ~ les composent
%   digitsPattern, lettersPattern, alphanumericsPattern, whitespacePattern,
%   characterListPattern, wildcardPattern - Genres de caractères
%   asManyOfPattern, asFewOfPattern, optionalPattern, possessivePattern,
%   caseInsensitivePattern, caseSensitivePattern - Règles de recherche
%   digitBoundary, letterBoundary, alphanumericBoundary, whitespaceBoundary,
%   textBoundary, lineBoundary, lookAheadBoundary, lookBehindBoundary - Bornes
%   regexpPattern, namedPattern, maskedPattern - Expression régulière, noms
%   extract       - Parties d'un texte qui répondent à un motif
%   isStringScalar, convertCharsToStrings, convertStringsToChars - Textes
%
% Axes et histogrammes
%   daspect, pbaspect - Longueurs relatives des unités et des axes
%   polarhistogram - Histogramme d'angles, en secteurs
%
% Équations différentielles à retards
%   dde23         - Retards constants
%   ddesd         - Retards qui dépendent du temps ou de la solution
%   ddeset, ddeget - Leurs réglages
%
% Volumes et champs de vecteurs
%   isosurface    - Surface où une grandeur prend une valeur donnée
%   isocaps       - Ses bouchons, sur les bords du volume
%   isonormals    - Ses normales, d'après les données
%   streamline    - Lignes de courant d'un champ
%   stream2, stream3 - Leurs points, dans le plan et dans l'espace
%
% Hasard
%   RandStream    - Flux de nombres aléatoires, à part du flux global
%
% Versions
%   verLessThan, isMATLABReleaseOlderThan, matlabRelease - Version suivie
%
% Fonctions mathématiques
%   cart2pol, pol2cart, cart2sph, sph2cart - Changements de coordonnées
%   sinpi, cospi  - Sinus et cosinus d'un multiple de pi
%   asec, acsc, acot, asecd, acscd, acotd, asech, acsch, acoth - Réciproques
%   reallog, realsqrt, realpow - Refusent un résultat complexe
%   legendre      - Fonctions de Legendre associées
%   fftn, ifftn   - Transformée de Fourier sur toutes les dimensions
%   hankel, rosser - Matrices particulières
%   cplxpair      - Range des complexes par paires conjuguées
%   bsxfun        - Opération entre tableaux de tailles compatibles
%   clip          - Ramène des valeurs dans un intervalle
%   allfinite, anynan, flipdim - Contrôles et retournement
%   rmse, mape    - Erreur d'une prévision
%
% Texte
%   split, splitlines - Découpe du texte
%
% Fichiers et web
%   readmatrix, writematrix - Fichier délimité ou classeur et matrice
%   readcell, writecell - Fichier délimité ou classeur et tableau de cellules
%   detectImportOptions - Ce qu'un fichier contient et comment le lire
%   delimitedTextImportOptions, spreadsheetImportOptions - Options d'import neuves
%   setvartype, setvaropts, getvaropts - Options d'import, variable par variable
%   preview       - Les premières lignes d'un fichier, selon des options d'import
%   sheetnames    - Les feuilles d'un classeur
%   xlsread, xlswrite, xlsfinfo - Classeurs, à l'ancienne
%   readvars      - Les colonnes d'un fichier, une par sortie
%   importdata    - Charge un fichier sans dire de quel genre il est
%   matfile       - Accès à un fichier .mat variable par variable
%   genpath       - Chemin d'un dossier et de ses sous-dossiers
%   what          - Inventaire des fichiers MATLAB d'un dossier
%   fileattrib    - Attributs d'un fichier
%   webread, websave - Lecture d'une adresse
%   filemarker    - Séparateur d'un fichier et de sa sous-fonction
%
% Dates
%   eomday        - Dernier jour du mois
%   calendar      - Calendrier d'un mois
%   weeknum       - Numéro de la semaine
%   yyyymmdd      - Date écrite AAAAMMJJ
%   months        - Nombre de mois entre deux dates
%
% Appels et interface
%   inputParser   - Contrôle des arguments d'une fonction
%   memoize       - Garde les résultats d'une fonction
%   MemoizedFunction - L'objet que rend memoize
%   inputdlg      - Boîte de saisie
%   questdlg      - Boîte de question à boutons
%   listdlg       - Boîte de choix dans une liste
%   msgbox        - Boîte de message
%   errordlg      - Boîte d'erreur
%   warndlg       - Boîte d'avertissement
%   helpdlg       - Boîte d'aide
%   waitbar       - Barre d'attente
%   uigetfile     - Choix d'un fichier à ouvrir
%   uiputfile     - Choix d'un fichier à enregistrer
%   uigetdir      - Choix d'un dossier
%   allchild      - Enfants d'un objet graphique, cachés compris
%   uicontrol     - Commande d'interface dans une figure
%   uibuttongroup - Groupe de boutons exclusifs
%   gcbo, gcbf    - Objet et figure du rappel en cours
%   guidata       - Données d'une interface
%   guihandles    - Objets d'une interface, par leur Tag
%   closereq      - Fermeture par défaut d'une figure
%   findobj       - Objets graphiques par leurs propriétés
%   findall       - Objets graphiques, cachés compris
%   waitfor       - Attend la suppression d'un objet ou une propriété
%   numlock       - État du verrouillage numérique
%   linkprop      - Propriétés tenues égales d'un objet à l'autre
%
% Cartes de couleurs
%   gray, hot, cool, spring, summer, autumn, winter, bone, copper,
%   pink, jet, hsv, flag, prism, lines
%
% Interpolation et texte
%   griddata            - Interpolation de donnees dispersees
%   vectorize           - Rend une expression applicable terme a terme
%   empty               - Tableau vide d'une classe donnee
