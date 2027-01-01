# La couverture réelle, mesurée le 1er janvier 2027

`manques.md` annonce 99 %. Ce chiffre est juste, mais il compte par rapport
aux listes de `reference-matlab/*.txt`, écrites à la main et courtes : 2 529
noms. Ici, la mesure est refaite sur les listes que MathWorks publie pour
chaque produit (R2026b), environ 18 300 noms pour les 53 produits regardés.

## Comment

- La liste d'un produit est `https://www.mathworks.com/help/<produit>/helpfuncbycat.xml`,
  celle de ses blocs `.../referencelist_block_cat.xml`.
- Un nom est **présent** si `exist` ou `which` le trouve, ou si une classe de
  MatLibre a une méthode de ce nom, ou si une source C++ le cite. Ce compte est
  donc plutôt généreux.
- Chaque nom simple déclaré absent a été **appelé** : 10 382 sur 10 385 rendent
  `MATLAB:UndefinedFunction`.
- Les opérateurs et les pages de propriétés ne comptent pas.

**Ce que ce chiffre ne dit pas** : qu'une fonction présente accepte toutes les
options de MATLAB. Et un nom absent ne pèse pas comme un autre : la liste de
MATLAB compte les cartes Arduino, les drones, les bibliothèques NetCDF, HDF4 et
CDF, les liens avec Java, C++ et Python. Sans le matériel, les formats
scientifiques, les outils de projet et ces liens, **MATLAB en est à 1 254 sur
1 912, soit 66 %**.

## Par produit

| produit | présentes | dans la liste | part |
|---|---:|---:|---:|
| Fuzzy Logic | 53 | 72 | 74 % |
| Global Optimization | 21 | 38 | 55 % |
| Signal Processing | 270 | 495 | 55 % |
| Optimization | 29 | 58 | 50 % |
| Curve Fitting | 42 | 85 | 49 % |
| Financial | 181 | 369 | 49 % |
| Communications | 150 | 326 | 46 % |
| MATLAB | 1419 | 3084 | 46 % |
| Symbolic Math | 173 | 376 | 46 % |
| Statistics and Machine Learning | 346 | 762 | 45 % |
| Wavelet | 151 | 359 | 42 % |
| Control System | 144 | 344 | 42 % |
| Risk Management | 47 | 121 | 39 % |
| Econometrics | 44 | 116 | 38 % |
| Robust Control | 48 | 127 | 38 % |
| Robotics System | 103 | 286 | 36 % |
| uav | 24 | 67 | 36 % |
| Fixed-Point Designer | 150 | 423 | 35 % |
| Predictive Maintenance | 76 | 215 | 35 % |
| System Identification | 92 | 262 | 35 % |
| Instrument Control | 46 | 141 | 33 % |
| Parallel Computing | 70 | 239 | 29 % |
| RF | 43 | 163 | 26 % |
| Data Acquisition | 11 | 42 | 26 % |
| Simulink (fonctions) | 254 | 982 | 26 % |
| imaq | 9 | 40 | 22 % |
| medical-imaging | 37 | 167 | 22 % |
| antenna | 38 | 178 | 21 % |
| Model Predictive Control | 13 | 68 | 19 % |
| Image Processing | 176 | 940 | 19 % |
| Text Analytics | 26 | 139 | 19 % |
| Computer Vision | 95 | 520 | 18 % |
| Deep Learning | 125 | 710 | 18 % |
| Navigation | 85 | 485 | 18 % |
| simscape | 23 | 138 | 17 % |
| bioinfo | 65 | 398 | 16 % |
| Database | 16 | 103 | 16 % |
| MATLAB Coder | 40 | 269 | 15 % |
| DSP System | 44 | 309 | 14 % |
| reinforcement-learning | 22 | 162 | 14 % |
| phased | 18 | 155 | 12 % |
| satcom | 13 | 112 | 12 % |
| Mapping | 67 | 588 | 11 % |
| Financial Instruments | 49 | 441 | 11 % |
| driving | 79 | 724 | 11 % |
| vnt | 12 | 110 | 11 % |
| Aerospace | 18 | 173 | 10 % |
| compiler | 3 | 30 | 10 % |
| radar | 34 | 342 | 10 % |
| Partial Differential Equation | 14 | 149 | 9 % |
| fusion | 27 | 397 | 7 % |
| Audio | 12 | 215 | 6 % |
| stateflow | 1 | 25 | 4 % |
| wlan | 4 | 175 | 2 % |
| 5g | 4 | 231 | 2 % |
| lte | 2 | 271 | 1 % |
| simscape-electrical | 0 | 26 | 0 % |

## Les blocs de Simulink

234 des 486 noms de la liste de Simulink sont au catalogue (noms comparés sans
casse ni ponctuation). Une bonne part des 252 autres sont des blocs de cartes et
de capteurs. Ceux qui manquent à un modèle ordinaire :

- **tableau de bord** (Dashboard) : Gauge, Knob, Lamp, Slider, Push Button… ;
- **textes** : String Constant, Compose String, String Compare, Substring… ;
- **messages** : Send, Receive, Queue, Message Triggered Subsystem ;
- **fonctions** : C Caller, C Function, MATLAB System, Python Code, Initialize,
  Reset, Reinitialize et Terminate Function ;
- State Reader, State Writer, Parameter Writer, Unit Conversion, Coulomb and
  Viscous Friction, Waveform Generator, Playback, Record ;
- Stateflow : State Transition Table, Truth Table, Atomic Subchart, Box.

DSP System : 15 blocs sur 225 ; Communications : 0 sur 188 ; Control System :
5 sur 25 ; Simscape Electrical : aucun sous son nom, sur 141 (les réseaux
physiques de MatLibre ont les leurs, non comparés ici).

## Des fichiers qui mentent

Le plus grave de cette mesure, car rien ne prévient :

- **`.xlsx`** : *corrigé depuis*. `writematrix` et `writetable` écrivaient du
  **texte CSV** sous ce nom, et `readmatrix` rendait `[]` d'un vrai classeur.
  Les classeurs sont maintenant lus et écrits.
- **`audiowrite('a.flac', …)`** : *refusé depuis* par une erreur. Il écrivait un
  fichier WAV ; le format FLAC lui-même reste à faire.
- **`save('a.mat', 'x', '-v7.3')`** écrit un fichier de niveau 5, que MATLAB lit,
  mais qui n'est pas ce qui était demandé.

## Ce qui échoue d'une fonction présente

- D'une matrice creuse `A` de 1e5 sur 1e5, `A(3,4) = 1`, `A(3,:)`, `find(A)`,
  `A > 0`, `sum(A)` et `[A A]` disent « Out of memory » : ils passent par une
  matrice pleine. `A*A`, `A.*A`, `A'`, `A+A` et `A\b` marchent.
- `inv`, `eig`, `fft`… d'un `single` rendent un `double`.
- `for x = zeros(0,3)` ne fait aucun tour.
- Dans une figure : ni PDF, ni EPS ; pour les images : ni BMP, ni TIFF, ni GIF.
- `?Classe` et `metaclass` ne donnent pas un objet `meta.class`.
- `matlab.System` manque, et `int` d'un `syms` ne sait pas intégrer par parties
  (`x^2*exp(x)`).

## Ce qui manque à MATLAB, hors matériel et formats scientifiques

### Language Fundamentals

- **Entering Commands** : `home`, `markdowndisp`, `commandhistory`
- **Matrices and Arrays** : `combinations`, `freqspace`, `isuniform`, `resize`, `paddata`,
  `trimdata`, `inline`, `flipdim`
- **Data Types > Numeric Types** : `allfinite`, `anynan`
- **Data Types > Characters and Strings** : `convertCharsToStrings`,
  `convertStringsToChars`, `convertContainedStringsToChars`, `isStringScalar`,
  `alphanumericsPattern`, `characterListPattern`, `digitsPattern`, `lettersPattern`,
  `whitespacePattern`, `wildcardPattern`, `optionalPattern`, `possessivePattern`,
  `caseSensitivePattern`, `caseInsensitivePattern`, `asFewOfPattern`, `asManyOfPattern`,
  `alphanumericBoundary`, `digitBoundary`, `letterBoundary`, `whitespaceBoundary`,
  `lineBoundary`, `textBoundary`, `lookAheadBoundary`, `lookBehindBoundary`,
  `maskedPattern`, `namedPattern`, `regexpPattern`, `extract`, `findstr`, `strread`,
  `strmatch`
- **Data Types > Dates and Time** : `today`, `eomdate`, `addtodate`, `convertTo`,
  `leapseconds`
- **Data Types > Tables** : `detectImportOptions`, `spreadsheetImportOptions`,
  `getvaropts`, `setvaropts`, `setvartype`, `istabular`, `allunique`, `numunique`,
  `rowfilter`, `rmprop`, `anymissing`, `groupcounts`
- **Data Types > Timetables** : `timeseries2timetable`, `array2timetable`,
  `readtimetable`, `writetimetable`, `labels`, `lag`, `containsrange`, `overlapsrange`,
  `withinrange`, `eventtable`, `extractevents`, `eventfilter`, `syncevents`
- **Data Types > Cell Arrays** : `cellplot`
- **Data Types > Dictionaries** : `keyHash`, `keyMatch`, `writedictionary`,
  `readdictionary`
- **Data Types > Time Series** : `idealfilter`, `addsample`, `delsample`, `setabstime`,
  `setinterpmethod`, `setuniformtime`, `getsamples`, `getsampleusingtime`,
  `getdatasamplesize`, `getabstime`, `getinterpmethod`, `getqualitydesc`, `tscollection`,
  `addts`, `removets`, `addsampletocollection`, `delsamplefromcollection`,
  `gettimeseriesnames`, `settimeseriesnames`, `tsdata.event`, `addevent`, `delevent`,
  `findEvent`, `getTimeStr`, `gettsafteratevent`, `gettsafterevent`, `gettsatevent`,
  `gettsbeforeatevent`, `gettsbeforeevent`, `gettsbetweenevents`
- **Data Types > Data Type Identification** : `underlyingType`, `isUnderlyingType`,
  `isstr`
- **Data Types > Data Type Conversion** : `hex2num`, `num2hex`, `str2mat`
- **Operators and Elementary Operations > Arithmetic Operations** : `pagemrdivide`,
  `bsxfun`
- **Operators and Elementary Operations > Relational Operations** : `isapprox`,
  `isequalwithequalnans`

### Data Import and Analysis

- **Data Import and Export > Standard File Formats > Text Files** :
  `delimitedTextImportOptions`, `fixedWidthImportOptions`, `jsonImportOptions`,
  `xmlImportOptions`, `htmlImportOptions`, `wordDocumentImportOptions`, `textread`
- **Data Import and Export > Standard File Formats > Spreadsheets** : `sheetnames`,
  `xlsread`, `xlswrite`, `xlsfinfo`
- **Data Import and Export > Standard File Formats > Audio and Video Data** :
  `getFileFormats`, `mmfileinfo`, `getProfiles`, `lin2mu`, `mu2lin`, `audioinfo`,
  `audioplayer`, `isplaying`, `play`, `playblocking`, `audiorecorder`, `getaudiodata`,
  `getplayer`, `isrecording`, `record`, `recordblocking`, `audiodevinfo`, `audiodevreset`,
  `sound`, `soundsc`, `aviinfo`
- **Data Import and Export > Standard File Formats > Structured Data and XML Documents** :
  `xslt`, `daqread`, `evaluate`, `importNode`, `transformToString`
- **Data Import and Export > Workspace Variables and MAT Files** : `formattedDisplayText`,
  `clearvars`
- **Data Import and Export > Low-Level File I/O** : `openedFiles`
- **Data Import and Export > Web Access and Streaming > Web Services** : `web`,
  `sendmail`, `getHTMLText`, `urlread`, `urlwrite`, `createClassFromWsdl`,
  `createSoapMessage`, `callSoapService`, `parseSoapResponse`
- **Data Import and Export > Web Access and Streaming > FTP File Operations** : `ftp`,
  `sftp`, `mget`, `mput`, `rename`
- **Data Import and Export > Web Access and Streaming > Internet of Things (IoT) Data** :
  `thingSpeakRead`, `thingSpeakWrite`
- **Large Files and Big Data > Datastore** : `spreadsheetDatastore`, `parquetDatastore`,
  `fileDatastore`, `writeall`, `isSubsettable`, `isShuffleable`, `partition`,
  `isPartitionable`, `CombinedDatastore`, `SequentialDatastore`, `TransformedDatastore`,
  `KeyValueDatastore`, `TallDatastore`, `readimage`, `splitEachLabel`
- **Large Files and Big Data > Tall Arrays** : `mapreducer`, `tallrng`, `isaUnderlying`
- **Large Files and Big Data > MapReduce** : `mapreduce`, `addmulti`, `hasnext`,
  `getnext`, `gcmr`
- **Large Files and Big Data > Memory Mapping** : `memmapfile`
- **Data Preprocessing** : `fillmissing2`, `clip`, `allbetween`, `smoothdata`,
  `smoothdata2`, `islocalmin2`, `islocalmax2`, `trenddecomp`
- **Descriptive Statistics and Insights** : `rmse`, `mape`, `kde`
- **Data Exploration** : `sonify`, `plottools`, `showplottool`, `figurepalette`,
  `plotbrowser`, `propertyeditor`, `propedit`

### Mathematics

- **Elementary Math > Trigonometry** : `sinpi`, `cospi`, `acsc`, `acscd`, `acsch`, `asec`,
  `asecd`, `asech`, `acot`, `acotd`, `acoth`, `cart2pol`, `cart2sph`, `pol2cart`,
  `sph2cart`
- **Elementary Math > Exponents and Logarithms** : `reallog`, `realpow`, `realsqrt`
- **Elementary Math > Complex Numbers** : `cplxpair`
- **Elementary Math > Discrete Math** : `matchpairs`, `rats`
- **Elementary Math > Polynomials** : `polydiv`, `polyeig`
- **Elementary Math > Special Functions** : `airy`, `besselh`, `besseli`, `besselk`,
  `betaincinv`, `erfcx`, `gammaincinv`, `expint`, `legendre`
- **Elementary Math > Constants and Test Matrices** : `gallery`, `hankel`, `rosser`
- **Linear Algebra** : `lscov`, `balance`, `svdsketch`, `svdappend`, `gsvd`, `ordeig`,
  `ordqz`, `ordschur`, `qz`, `rsf2csf`, `cdf2rdf`, `ldl`, `cholupdate`, `qrdelete`,
  `qrinsert`, `qrupdate`, `planerot`, `expmv`, `funm`, `isbanded`, `condeig`, `subspace`,
  `pagelsqminnorm`, `pagepinv`, `pageeig`, `pagenorm`
- **Random Number Generation** : `RandStream`, `RandStream.list`,
  `RandStream.setGlobalStream`, `RandStream.getGlobalStream`
- **Interpolation** : `padecoef`, `interpft`, `griddatan`, `interp1q`,
  `TriScatteredInterp`
- **Numerical Integration and Differential Equations > Ordinary Differential Equations** :
  `ode78`, `ode15i`, `decic`, `odextend`, `solutionFcn`, `selectSolver`,
  `consistentInitialConditions`
- **Numerical Integration and Differential Equations > Boundary Value Problems** :
  `bvp5c`, `bvpget`, `bvpxtend`
- **Numerical Integration and Differential Equations > Delay Differential Equations** :
  `dde23`, `ddesd`, `ddensd`, `ddeget`, `ddeset`
- **Numerical Integration and Differential Equations > Numerical Integration and
  Differentiation** : `integralInterpolant`, `quadl`, `quadv`, `dblquad`, `triplequad`
- **Fourier Analysis and Filtering** : `fftn`, `nufft`, `nufftn`, `fftw`, `ifftn`
- **Sparse Matrices** : `sprandsym`, `spconvert`, `spfun`, `spparms`, `dissect`, `amd`,
  `colperm`, `dmperm`, `lsqr`, `symmlq`, `bicgstab`, `bicgstabl`, `qmr`, `tfqmr`,
  `equilibrate`, `sprank`, `etree`, `symbfact`, `spaugment`, `etreeplot`, `treelayout`,
  `treeplot`, `unmesh`
- **Graph and Network Algorithms** : `findnode`, `findedge`, `centrality`, `biconncomp`,
  `bctree`, `shortestpathtree`, `maxflow`, `labeledge`, `labelnode`, `layoutcoords`,
  `highlight`
- **Computational Geometry > Triangulations** : `featureEdges`, `vertexNormal`,
  `isInterior`, `tetramesh`, `triplot`, `stlread`, `stlwrite`, `delaunayn`, `TriRep`,
  `DelaunayTri`, `baryToCart`, `cartToBary`, `circumcenters`, `faceNormals`, `incenters`,
  `isEdge`, `inOutStatus`, `voronoiDiagram`
- **Computational Geometry > Spatial Search** : `dsearchn`, `tsearchn`
- **Computational Geometry > Bounding Regions** : `alphaSpectrum`, `surfaceArea`, `volume`
- **Computational Geometry > Voronoi Diagrams** : `voronoin`
- **Computational Geometry > Polygonal Shapes** : `boundaryshape`, `nsidedpoly`,
  `rmslivers`, `rmholes`, `polybuffer`, `sortboundaries`, `sortregions`, `issimplified`,
  `nearestvertex`, `turningdist`

### Graphics

- **2-D and 3-D Plots > Line Plots** : `ezplot3`
- **2-D and 3-D Plots > Data Distribution Plots** : `raincloudplot`, `violinplot`,
  `swarmchart3`, `bubblechart3`, `bubblelim`, `bubblesize`, `bubblelegend`, `binscatter`,
  `scatterhistogram`, `parallelplot`, `donutchart`, `piechart`, `bubblecloud`, `sortx`,
  `sorty`
- **2-D and 3-D Plots > Geographic Plots** : `geobubble`, `geodensityplot`,
  `geoiconchart`, `geobasemap`, `geolimits`, `geotickformat`, `geoaxes`,
  `addToolbarMapButton`, `removeToolbarMapButton`
- **2-D and 3-D Plots > Polar Plots** : `polarscatter`, `polarbubblechart`,
  `polarhistogram`, `fpolarplot`, `compassplot`, `thetaregion`, `radiusregion`,
  `polarregion`, `rlim`, `thetalim`, `rticks`, `thetaticks`, `rticklabels`,
  `thetaticklabels`, `rtickformat`, `thetatickformat`, `rtickangle`, `polaraxes`,
  `ezpolar`
- **2-D and 3-D Plots > Contour Plots** : `contourslice`, `ezcontourf`
- **2-D and 3-D Plots > Vector Fields** : `streamline`, `streamslice`
- **2-D and 3-D Plots > Surfaces, Volumes, and Polygons > Surface and Mesh Plots** :
  `surf2patch`, `ezsurfc`, `ezmeshc`
- **2-D and 3-D Plots > Surfaces, Volumes, and Polygons > Volume Visualization** :
  `isocaps`, `isocolors`, `isonormals`, `isosurface`, `reducepatch`, `reducevolume`,
  `shrinkfaces`, `smooth3`, `subvolume`, `volumebounds`, `coneplot`, `interpstreamspeed`,
  `stream2`, `stream3`, `streamparticles`, `streamribbon`, `streamtube`
- **2-D and 3-D Plots > Animation** : `refreshdata`, `linkdata`
- **Labels and Styling > Labels and Annotations** : `constantplane`, `texlabel`
- **Labels and Styling > Axes Appearance** : `tightPosition`, `daspect`, `pbaspect`,
  `xtickformat`, `ytickformat`, `ztickformat`, `ruler2num`, `num2ruler`,
  `xsecondarylabel`, `ysecondarylabel`, `zsecondarylabel`, `tilenum`, `tilerowcol`
- **Labels and Styling > Color and Styling** : `theme`, `fliplightness`, `brighten`,
  `contrast`, `rgbplot`, `colormaplist`, `turbo`, `sky`, `abyss`, `nebula`, `colorcube`,
  `rgb2hex`, `hex2rgb`, `graymon`, `colordef`, `whitebg`, `spinmap`
- **Labels and Styling > Interactions, Camera Views, and Lighting > Interaction Control**
  : `dataTipTextRow`, `axtoolbar`, `axtoolbarbtn`, `addToolbarExplorationButtons`,
  `removeToolbarExplorationButtons`, `panInteraction`, `rulerPanInteraction`,
  `zoomInteraction`, `regionZoomInteraction`, `rotateInteraction`, `dataTipInteraction`,
  `editInteraction`, `enableDefaultInteractivity`, `disableDefaultInteractivity`,
  `enableLegacyExplorationModes`, `plotedit`
- **Labels and Styling > Interactions, Camera Views, and Lighting > Camera Views** :
  `makehgtform`, `viewmtx`, `cameratoolbar`, `campan`, `camzoom`, `camdolly`, `camlookat`,
  `camorbit`, `campos`, `camproj`, `camroll`, `camtarget`, `camup`, `camva`
- **Labels and Styling > Interactions, Camera Views, and Lighting > Lighting,
  Transparency, and Shading** : `lightangle`, `diffuse`, `specular`
- **Images** : `imtile`, `imformats`, `cmap2gray`, `getrangefromclass`, `dither`,
  `cmpermute`, `cmunique`, `im2java`
- **Printing and Saving** : `copygraphics`, `exportapp`, `orient`, `hgsave`, `hgload`,
  `pagesetupdlg`, `printopt`, `hgexport`
- **Graphics Objects > Creating, Deleting, and Querying Graphics Objects** : `findfigs`
- **Graphics Objects > Interactive Control and Callbacks** : `dragrect`, `rbbox`, `shg`
- **Graphics Objects > Object Containers** : `hggroup`, `hgtransform`
- **Graphics Performance** : `rendererinfo`, `opengl`

### Programming

- **Scripts** : `publish`, `grabcode`, `snapnow`
- **Argument Definitions** : `mustBeUnderlyingType`, `mustBeFilePathInclusive`,
  `mustBeSymbolicLink`, `namedargs2cell`, `validatecolor`
- **Scope Variables and Generate Names** : `variableNames`, `evaluateAndCapture`
- **Error Handling** : `lasterror`
- **Function Introspection and Metadata** : `metafunction`
- **Classes > Construct and Work with Object Arrays** : `createArray`
- **Classes > Class Customization > Customize Object Display for Classes** : `details`
- **Classes > Class Customization > Object Save and Load** : `saveobj`, `loadobj`
- **Classes > Class Customization > Customize Object Indexing** : `listLength`,
  `subsindex`
- **Classes > Class Introspection and Metadata** : `namespaceClasses`,
  `namespaceFunctions`, `innerNamespaces`
- **Classes > System Objects > Use System Objects** : `clone`, `isDone`, `isLocked`
- **Classes > System Objects > Create System Objects** : `sysobjupdate`
- **Files and Folders > File Operations** : `resolveFilePath`, `isfilePathInclusive`,
  `isSymbolicLink`, `visdiff`, `filebrowser`, `createSymbolicLink`, `recycle`, `winopen`,
  `filePermissions`, `getPermissions`, `setPermissions`, `WindowsPermissions`,
  `UnixPermissions`, `FileSystemEntryPermissions`
- **Files and Folders > Search Path** : `savepath`, `userpath`, `pathtool`,
  `restoredefaultpath`, `path2rc`
- **Files and Folders > File Compression** : `gzip`, `gunzip`, `tar`, `untar`
- **Files and Folders > Filename Construction** : `toolboxdir`
- **Background and Parallel Processing** : `backgroundPool`, `afterEach`, `afterAll`,
  `cancelAll`, `fetchNext`, `Future`, `send`, `poll`, `parallel.pool.DataQueue`,
  `parallel.pool.PollableDataQueue`
- **Advanced Evaluation and Exception Handling** : `addCorrection`

### App Building

- **Develop Apps Programmatically** : `uihtml`, `sendEventToHTMLSource`,
  `uiselectiongroup`, `addMember`, `removeMember`, `uistack`, `getappdata`, `setappdata`,
  `isappdata`, `rmappdata`, `uigetpref`, `uisetpref`, `listfonts`, `uisetcolor`,
  `uisetfont`, `uiopen`, `uisave`
- **Create Custom UI Components** : `appdesigner.customcomponent.configureMetadata`,
  `appdesigner.customcomponent.removeMetadata`
- **Update figure-Based Apps** : `appmigration.migrateGUIDEApp`, `getpixelposition`,
  `setpixelposition`, `textwrap`, `disableLegacyPadding`, `enableLegacyPadding`,
  `export2wsdlg`, `uiprintdlg`, `uiexportdlg`, `dialog`, `waitforbuttonpress`,
  `actxcontrol`, `menu`, `guide`, `printdlg`, `printpreview`, `exportsetupdlg`
