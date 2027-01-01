function modele = add_block(modele, type, nom, varargin)
%ADD_BLOCK Ajoute un bloc au modèle.
%   MODELE = ADD_BLOCK(MODELE,TYPE,NOM,'Param',VALEUR,...) ajoute au
%   modèle un bloc du TYPE donné, nommé NOM. Le type se désigne par son nom
%   MatLibre (« gain »), par son type Simulink (« Gain », « Sin »), par son
%   nom dans la bibliothèque (« Sine Wave ») ou par son chemin
%   (« simulink/Math Operations/Gain ») ; le bloc garde le nom MatLibre,
%   que GET_PARAM(...,'BlockType') rend.
%
%   Sources — elles n'ont pas d'entrée :
%     constant     Value, SampleTime            scalaire, vecteur ou matrice ;
%                  un membre d'énumération (Couleur.Rouge) donne un signal
%                  de type énuméré
%     enumeratedconstant OutDataTypeStr ('Enum: SlDemoSign'), Value
%                  (SlDemoSign.Positive) — un membre, constant
%     step         Time, Before, After
%     ramp         Slope, Start, InitialOutput
%     sine         Amplitude, Frequency, Phase, Bias, SampleTime
%     clock        —                            le temps
%     digitalclock SampleTime                   le temps, échantillonné
%     pulsegenerator Amplitude, Period, PulseWidth (en % de la période),
%                  PhaseDelay, PulseType, SampleTime
%     ground       —                            un zéro
%     repeatingsequence rep_seq_t, rep_seq_y    une séquence périodique
%     randomnumber Mean, Variance, Seed, SampleTime
%     uniformrandomnumber Minimum, Maximum, Seed, SampleTime
%     inport       Port, Value, PortDimensions, VarSizeSig (Inherit, No,
%                  Yes : un signal de taille variable, PortDimensions étant
%                  la plus grande), SampleTime     l'entrée du modèle
%     fromworkspace VariableName, Interpolate, OutputAfterFinalValue
%     fromfile     FileName, InterpolationWithinTimeRange,
%                  ExtrapolationAfterLastDataPoint — le fichier MAT
%                  qu'écrit To File : les instants sur la première ligne
%     from         GotoTag                      le signal d'un Goto
%     chirp        f1, T, f2                    la fréquence va de f1 à f2 en T
%     bandlimitedwhitenoise Cov, Ts, seed       variance Cov / Ts, tenu Ts
%     counterfreerunning NumBits, tsamp ; counterlimited uplimit, tsamp
%     signalgenerator WaveForm (sine, square, sawtooth, random),
%                  Amplitude, Frequency, Units (rad/sec, Hertz)
%     repeatingsequencestair OutValues, tsamp   une valeur par instant
%     repeatingsequenceinterpolated OutValues, TimeValues, LookUpMeth,
%                  tsamp — la séquence datée, de période la dernière date
%     signaleditor FileName, ActiveScenario — une sortie par signal du
%                  scénario, un Simulink.SimulationData.Dataset de
%                  timeseries rangé dans le fichier MAT ; interpolé,
%                  tenu après sa dernière valeur
%     fromspreadsheet FileName (un fichier texte : CSV, TXT), Range,
%                  InterpolationWithinTimeRange,
%                  ExtrapolationAfterLastDataPoint — la première colonne
%                  donne les instants, les suivantes le signal
%
%   Les blocs à cassure — abs, sign, saturation, deadzone, relay,
%   relational, comparaisons, minmax, switch, hitcrossing, backlash,
%   coulombfriction, step, fromworkspace, integrator borné — portent
%   ZeroCross ('on' par défaut) : à pas variable, le solveur localise le
%   franchissement de leur seuil.
%
%   Opérations :
%     gain         Gain, Multiplication : 'Element-wise(K.*u)',
%                  'Matrix(K*u)', 'Matrix(u*K)'
%     sum          Signs ('+-', '|++'...) ; une seule entrée : la somme
%                  de ses éléments
%     product      Inputs ('**', '*/'), Multiplication : 'Element-wise(.*)'
%                  ou 'Matrix(*)'
%                  gain, sum et product ont aussi OutDataTypeStr ('Inherit:
%                  Inherit via internal rule', 'Inherit: Same as first
%                  input', ou un type) ; gain, ParamDataTypeStr
%     datatypeconversion OutDataTypeStr (double, single, int8 … uint32,
%                  boolean, fixdt(1,16,8), sfix16_En8, Enum: Couleur),
%                  RndMeth, SaturateOnIntegerOverflow, ConvertRealWorld
%                  (Real World Value (RWV), Stored Integer (SI) : garde
%                  l'entier stocké) ; un membre devient sa valeur entière,
%                  un entier le membre qui la porte
%     abs, sign, unaryminus, bias (Bias), dotproduct
%     math         Operator : exp, log, 10^u, log10, magnitude^2, square,
%                  sqrt, pow, conj, reciprocal, hypot, rem, mod,
%                  transpose, hermitian
%     trigonometry Operator : sin, cos, tan, asin, acos, atan, atan2, sinh,
%                  cosh, tanh, asinh, acosh, atanh, sincos (deux sorties),
%                  cos + jsin (exp(ju), complexe)
%     complextorealimag Output (Real and imag, Real, Imag) ;
%                  complextomagnitudeangle Output (Magnitude and angle,
%                  Magnitude, Angle) — les parties d'un signal complexe
%     realimagtocomplex, magnitudeangletocomplex Input, ConstantPart — un
%                  signal complexe de ses deux parties, ou d'une partie
%                  et de la constante ConstantPart
%     minmax       Function (min, max), Inputs
%     rounding     Operator : floor, ceil, round, fix
%     polynomial   coefs                        polyval(coefs, u)
%     sqrt         Operator : sqrt, signedSqrt, rSqrt ; « Signed Sqrt » et
%                  « Reciprocal Sqrt » de la bibliothèque en sont réglés
%     sinewavefunction Amplitude, Bias, Frequency, Phase — A sin(F u + P) + B,
%                  l'entrée tenant lieu de temps (SineType 'Time based')
%     permutedimensions Order ; squeeze — comme PERMUTE et SQUEEZE
%     incrementrealworld, decrementrealworld, incrementstoredinteger,
%                  decrementstoredinteger, decrementtozero, decrementtimetozero
%                  — un de plus, un de moins, sans descendre sous zéro
%     descriptorstatespace E, A, B, C, D, InitialCondition — E dx/dt = A x + B u
%     transferfcndirectformii NumCoefVec, DenCoefVec (sans le 1 de tête),
%                  vinit, RndMeth, DoSatur — la forme directe II
%     datatypescalingstrip — l'entier stocké d'une virgule fixe
%     functioncallsplit NumOutputPorts — l'appel d'un générateur partagé
%     docblock DocumentType ; modelinfo — des notes, qui ne calculent rien
%     functioncaller FunctionPrototype ('y = f(u)', '[s, d] = sd(a, b)'),
%                  ScopedFunctionName ('A.f') — appelle le Simulink Function
%                  de ce nom ; 'Simulink Function' de la bibliothèque en pose
%                  un, y = f(u) ; argin, argout ArgumentName — ses arguments
%     inbuselement PortName, Element, Port — dans un sous-système, l'élément
%                  Element (n.c pour un bus emboîté, '' pour le bus entier)
%                  du bus qui entre par le port PortName
%     outbuselement PortName, Element, Port — l'élément Element du bus qui
%                  sort par le port PortName
%     checkdiscretegradient gradient ; checkinputresolution resolution —
%                  enabled, callback, stopWhenAssertionFail, export
%     transpose, hermitiantranspose, creatediagonalmatrix, extractdiagonal,
%                  matrixsquare (u' * u), crossproduct (deux entrées) — la
%                  bibliothèque Matrix Operations
%     identitymatrix OutputDimensions, OutDataTypeStr, SampleTime, ou
%                  InheritOutputPortAttributes 'on' : celles de l'entrée
%     expandscalar ElementValue, OutputDimensions, OutDataTypeStr, SampleTime
%     ishermitian, issymmetric, istriangular Mode — un booléen
%     permutematrix mode (Columns, Rows), ZeroOneIdxMode, errmode (Clip
%                  index, Clip and warn, Generate error), checkDims — deux
%                  entrées : A et les indices P
%     submatrix    RowSpan, RowIdx, RowIndex, RowOffset, RowEndIdx,
%                  RowEndIndex, RowEndOffset, et de même Col... — des lignes
%                  et des colonnes contiguës
%     algebraicconstraint Constraint ('f(z) = 0', 'f(z) = z'), InitialGuess —
%                  sa sortie z revient à son entrée par une boucle
%                  algébrique, que la méthode de Newton résout
%     sampletimemath TsampMathOp (+, -, *, /, Ts Only, 1/Ts Only),
%                  weightValue — l'entrée et w Ts, Ts la période du bloc
%     minmaxrunningresettable Function (min, max), vinit — deux entrées :
%                  u, et R qui remet à vinit
%
%   Non-linéarités :
%     saturation   UpperLimit, LowerLimit
%     deadzone     UpperValue, LowerValue
%     relay        OnSwitch, OffSwitch, OnOutput, OffOutput
%     quantizer    QuantizationInterval
%     ratelimiter  RisingSlewLimit, FallingSlewLimit, InitialOutput
%     hitcrossing  HitCrossingOffset, HitCrossingDirection
%     backlash     BacklashWidth, InitialOutput
%     coulombfriction Offset, Gain
%     lookup       BreakpointsData, TableData, InterpMethod, ExtrapMethod ;
%                  NumberOfTableDimensions (jusqu'à 6) et
%                  BreakpointsForDimension2 à 6 en font une table à
%                  plusieurs entrées (n-D Lookup Table)
%     lookup2d     BreakpointsForDimension1, BreakpointsForDimension2, Table
%     directlookup Table, NumberOfTableDimensions (1 à 6) — l'élément que
%                  désignent ses entrées, à partir de 0
%     lookuptabledynamic LookUpMeth — trois entrées : x, xdat, ydat, la table
%                  arrivant par les signaux
%     prelookup    BreakpointsData, OutputSelection, ExtrapMethod,
%                  UseLastBreakpoint — deux sorties : l'indice k, à partir
%                  de 0 (uint32), et la fraction f
%     interpolationusingprelookup NumberOfTableDimensions, Table,
%                  InterpMethod, ExtrapMethod, ValidIndexMayReachLast — les
%                  entrées k1, f1, k2, f2... de Prelookup
%     sinecosine   Formula, NumDataPoints — sin(2 pi u), cos(2 pi u) ou les
%                  deux, lus dans une table d'un quart d'onde
%     saturationdynamic, deadzonedynamic, ratelimiterdynamic — trois
%                  entrées : up, u, lo
%     wraptozero   Threshold                    zéro au-delà du seuil
%
%   Logique :
%     logic        Operator : AND, OR, NAND, NOR, XOR, NXOR, NOT ; Inputs
%     relational   Operator : ==, ~=, <, <=, >=, >
%     comparetoconstant relop, const ; comparetozero relop
%     detectchange, detectincrease, detectdecrease  vinit
%     intervaltest uplimit, lowlimit, IntervalClosedRight, IntervalClosedLeft
%     combinatoriallogic TruthTable        la ligne que désignent les entrées,
%                                          la première en poids fort
%     detectrisepositive, detectrisenonnegative, detectfallnegative,
%                  detectfallnonpositive  vinit — le front du test u > 0,
%                  u >= 0, u < 0, u <= 0
%     intervaltestdynamic IntervalClosedRight, IntervalClosedLeft — trois
%                  entrées : up, u, lo
%     bitwiseoperator logicop (AND, OR, NAND, NOR, XOR, NOT), UseBitMask,
%                  BitMask, NumInputPorts — sur des entiers
%     bitset, bitclear iBit (à partir de 0) ; shiftarithmetic
%                  BitShiftNumber, BitShiftDirection (Left, Right,
%                  Bidirectional) — à droite, le signe se conserve
%
%   Aiguillage :
%     switch       Threshold, Criteria : 'u2 >= Threshold', 'u2 > Threshold',
%                  'u2 ~= 0' — la première entrée passe, ou la troisième
%     multiportswitch Inputs, DataPortOrder ('One-based contiguous',
%                  'Zero-based contiguous', 'Specify indices'),
%                  DataPortIndices ({1, [2 3], 4}, ou des membres pour une
%                  commande énumérée), DataPortForDefault ('Last data port',
%                  'Additional data port'), DiagnosticForDefault (Error,
%                  Warning, None) ; une seule entrée de données (« Index
%                  Vector ») : l'élément que désigne la commande
%                  AllowDiffInputSizes 'on', pour lui comme pour switch : des
%                  entrées de tailles différentes, et une sortie dont la
%                  taille est celle de l'entrée qui passe
%     environmentcontroller —              deux entrées, Sim et Coder : rend Sim
%     bustovector  —                            un bus de scalaires, en vecteur
%     buscreator   Inputs ('a,b' : les noms des éléments, ou leur nombre),
%                  OutDataTypeStr ('Bus: Type') — un bus, dont chaque élément
%                  garde le type de son signal ; un type de bus impose le sien
%     busselector  OutputSignals ('a,b.c'), OutputAsBus — les éléments
%                  choisis, chacun dans son type ; un bus traverse retards,
%                  mémoires, bloqueurs et aiguillages
%     busassignment AssignedSignals ('a,b.c') — le bus, puis un signal par
%                  élément nommé, qui le remplace
%     mux          Inputs (un nombre, ou les largeurs)
%     demux        Outputs (un nombre, ou les largeurs)
%     selector     Indices ; ou NumberOfDimensions (1 ou 2), IndexMode,
%                  IndexOptionArray ('Select all', 'Index vector (dialog)',
%                  'Index vector (port)', 'Starting index (dialog)',
%                  'Starting index (port)', 'Starting and ending indices
%                  (port)' : la sortie, de taille variable, va d'un indice à
%                  l'autre), IndexParamArray, OutputSizeArray — une option
%                  par dimension, un port d'indices par option « (port) »
%     assignment   NumberOfDimensions (1 ou 2), IndexMode, IndexOptionArray
%                  ('Assign all', 'Index vector (dialog)', 'Starting index
%                  (dialog)'), IndexParamArray, OutputInitialize,
%                  OutputSizeArray — Y0, dont les éléments aux indices
%                  reçoivent ceux de U
%     signalspecification Dimensions, OutDataTypeStr, SampleTime, VarSizeSig
%                  (Inherit, No, Yes : de taille variable ou non) — laisse
%                  passer, en vérifiant les dimensions, le type et la période
%     concatenate  NumInputs, Mode, ConcatenateDimension
%     reshape      OutputDimensionality, OutputDimensions
%     goto         GotoTag, TagVisibility : local, scoped, global
%     signalconversion  —
%     merge        Inputs, InitialOutput        l'entrée dont le sous-système
%                                               vient de calculer
%     manualswitch sw ('1' : la première entrée, '0' : la seconde), varsize
%                  ('on' : des entrées de tailles différentes)
%     datastorememory DataStoreName, InitialValue, ReadBeforeWriteMsg,
%                  WriteAfterReadMsg, WriteAfterWriteMsg ; datastoreread et
%                  datastorewrite DataStoreName — une mémoire partagée,
%                  lue avant d'être écrite à chaque pas
%     statereader  StateOwnerBlock (le chemin d'un bloc), SampleTime —
%                  l'état d'un intégrateur, d'un retard (son tampon, depuis
%                  la prochaine sortie), d'un intégrateur
%                  discret, d'un filtre ou d'une représentation d'état
%     statewriter  StateOwnerBlock — écrit son entrée dans cet état ; il se
%                  pose dans une fonction d'événement
%     ratetransition OutPortSampleTime, X0, Deterministic — tenue vers une
%                  période plus lente, retard d'une période lente vers une
%                  plus rapide
%     variantsource VariantControls ({'V == 1', 'V == 2'}), VariantControlMode,
%                  LabelModeActiveChoice, AllowZeroVariantControls — une
%                  entrée par condition, seule l'active passe ;
%                  variantsink de même, une sortie par condition
%     ic           Value                        au premier instant, puis l'entrée
%     width        —                            le nombre d'éléments de l'entrée
%
%   Continu — l'intégrateur et les représentations d'état coupent les
%   boucles :
%     integrator   InitialCondition, LimitOutput, UpperSaturationLimit,
%                  LowerSaturationLimit, ExternalReset (none, rising,
%                  falling, either, level, level hold : une entrée de
%                  remise), InitialConditionSource (external : une entrée
%                  de condition initiale), ShowSaturationPort,
%                  ShowStatePort (le port d'état, 'integ/State'), WrapState,
%                  WrappedStateUpperValue, WrappedStateLowerValue (l'état
%                  enroulé, un angle entre -pi et pi) ;
%                  « Integrator Limited » le borne d'avance entre 0 et 1
%     derivative   —                            vaut zéro au premier pas
%     transferfcn  Numerator, Denominator
%     statespace   A, B, C, D, X0
%     zeropole     Zeros, Poles, Gain
%   OutMin et OutMax, vides par défaut, bornent la sortie des blocs de
%   calcul (Constant, Gain, Sum, Product, Abs, Data Type Conversion,
%   Switch, Multiport Switch, Saturation, les filtres discrets...), et
%   l'entrée d'un Outport : SignalRangeChecking dit ce que fait une valeur
%   qui en sort ; la valeur d'un Constant doit s'y tenir.
%     transportdelay DelayTime, InitialOutput, BufferSize (la taille
%                  initiale : le tampon grandit au besoin), FixedBuffer
%                  ('on' : il garde sa taille, écrase ses plus anciens
%                  échantillons et extrapole ce qu'il n'a plus)
%     variabletransportdelay VariableDelayType ('Variable transport delay' :
%                  la durée qu'on lit quand le signal entre ; 'Variable
%                  time delay' : celle qu'on lit quand il sort),
%                  MaximumDelay, InitialOutput, MaximumPoints (taille
%                  initiale du tampon), ZeroDelay, FixedBuffer — deux
%                  entrées : u, et le retard
%     pidcontroller P, I, D, N (dérivée filtrée par N/(1+N/s)), Controller
%                  (PID, PI, PD, P, I), Form (Parallel, Ideal), TimeDomain
%                  (Continuous-time, Discrete-time : SampleTime,
%                  IntegratorMethod, FilterMethod), UseFilter,
%                  InitialConditionForIntegrator, InitialConditionForFilter,
%                  InitialConditionSource (external : entrées I0 et D0),
%                  ExternalReset (entrée Reset), LimitOutput,
%                  UpperSaturationLimit, LowerSaturationLimit,
%                  AntiWindupMode (back-calculation : Kb ; clamping) ; les
%                  entrées : u, Reset, I0, D0 ; « Discrete PID Controller »
%                  est réglé en Discrete-time
%     secondorderintegrator ICX, ICDXDT, ICSourceX, ICSourceDXDT (internal,
%                  external : une entrée x0, dx0), LimitX, UpperLimitX,
%                  LowerLimitX, LimitDXDT, UpperLimitDXDT, LowerLimitDXDT,
%                  WrapX, WrappedUpperValueX, WrappedLowerValueX,
%                  ExternalReset (none, rising, falling, either),
%                  ReinitDXDTwhenXreachesSaturation, ShowOutput (both, x,
%                  dxdt) — x et dx/dt ; x à sa borne y tient, dx/dt nul
%     secondorderintegratorlimited le même, x borné entre 0 et 1
%
%   Discret — ils ne calculent qu'aux instants de leur période :
%     delay        InitialCondition, DelayLength, SampleTime ; aussi
%                  nommé unitdelay ; DelayLengthSource ('Input port' : la
%                  longueur par une entrée d, jusqu'à DelayLengthUpperLimit),
%                  ShowEnablePort (entrée enable : désactivé, il tient sa
%                  sortie et ses états), ExternalReset (Rising, Falling,
%                  Either, Level, Level hold), InitialConditionSource
%                  ('Input port' : entrée x0) — les entrées : u, d, enable,
%                  remise, x0 ; Resettable Delay, Enabled Delay et
%                  Variable Integer Delay de la bibliothèque en sont réglés
%     memory       InitialCondition             la valeur du pas précédent
%     zoh          SampleTime (dix pas par défaut)
%     discreteintegrator Gain, SampleTime, InitialCondition,
%                  IntegratorMethod : ForwardEuler, BackwardEuler, Trapezoidal
%                  (ou 'Integration: ...', et 'Accumulation: ...', qui ne
%                  multiplie pas par la période), LimitOutput,
%                  UpperSaturationLimit, LowerSaturationLimit,
%                  ExternalReset (rising, falling, either, level, sampled
%                  level), InitialConditionSource (external : entrée x0),
%                  ShowSaturationPort, ShowStatePort — les entrées : u,
%                  remise, x0 ; les sorties : y, saturation, état
%     discretetransferfcn Numerator, Denominator (puissances de z),
%                  SampleTime
%     discretefilter Numerator, Denominator (puissances de z^-1), SampleTime
%     discretestatespace A, B, C, D, X0, SampleTime
%     discretezeropole Zeros, Poles, Gain, SampleTime
%     discretederivative gainval, ICPrevScaledInput   K (u - u d'avant) / Ts
%     difference   ICPrevInput                  u - u d'avant
%     tappeddelay  NumDelays, vinit, samptime, DelayOrder, includeCurrent
%     discretefirfilter Coefficients, InitialStates, SampleTime
%     transferfcnfirstorder PoleZ, ICPrevOutput   (1 - p) z / (z - p)
%     transferfcnleadorlag PoleZ, ZeroZ, Gain, ICPrevOutput, ICPrevInput
%     transferfcnrealzero ZeroZ, ICPrevInput      (z - zéro) / z
%     firstorderhold Ts                         prolonge les deux derniers
%                                               échantillons en ligne droite
%
%   Sorties :
%     outport      Port, InitialOutput, OutputWhenDisabled (held, reset),
%                  VarSizeSig (Inherit, No, Yes)
%     scope        NumInputPorts ; DataLogging ('on' : ses entrées se
%                  journalisent), DataLoggingVariableName ('ScopeData'),
%                  DataLoggingSaveFormat (Dataset, StructureWithTime,
%                  Structure, Array), DataLoggingLimitDataPoints et
%                  DataLoggingMaxPoints (les derniers instants),
%                  DataLoggingDecimateData et DataLoggingDecimation (un
%                  instant sur n), SampleTime ; les noms anciens
%                  SaveToWorkspace, SaveName, DataFormat, LimitDataPoints,
%                  MaxDataPoints valent aussi ; display ; terminator
%     toworkspace  VariableName, SaveFormat : Array, Structure With Time,
%                  Structure
%     tofile       Filename, MatrixName, Decimation — [temps ; signal] dans
%                  un fichier MAT, en fin de simulation
%     xygraph      xmin, xmax, ymin, ymax        y en fonction de x
%     stopsimulation — arrête la simulation dès que l'entrée n'est plus nulle
%     assertion    Enabled, StopWhenAssertionFail — échoue dès que
%                  l'entrée s'annule
%     checkstaticrange, checkstaticgap  min, max, min_included, max_included ;
%                  checkstaticlowerbound  min, min_included ;
%                  checkstaticupperbound  max, max_included — échouent quand
%                  le signal sort de ses bornes (ou tombe dans l'écart)
%     checkdynamicrange, checkdynamicgap — trois entrées : max, sig, min ;
%                  checkdynamiclowerbound (min, sig),
%                  checkdynamicupperbound (max, sig) — les bornes sont des
%                  signaux ; tous portent enabled et stopWhenAssertionFail
%
%   Simscape, réseaux électriques (ports physiques LConn à gauche, RConn à
%   droite ; un paramètre NOM_unit dit l'unité de NOM : kOhm, uF, mH, kHz...) :
%     resistor R ; capacitor c, r, g, vc ; inductor l, r, g, iL
%     electricalreference, solverconfiguration — un de chaque par réseau
%     dcvoltagesource v0 ; dccurrentsource i0 ; acvoltagesource,
%                  accurrentsource amp, frequency, shift (degrés)
%     controlledvoltagesource, controlledcurrentsource — commandées par
%                  leur entrée ; voltagesensor, currentsensor — une sortie
%                  Ces entrées et sorties sont des signaux physiques, comme
%                  celles des blocs de signaux physiques (psgain...) : un
%                  signal de Simulink y entre par simulinkpsconverter et en
%                  sort par pssimulinkconverter ; une liaison directe entre
%                  un port de Simulink et un port de signal physique est
%                  refusée, comme dans Simscape.
%     opamp — +, - (LConn1, LConn2), sortie (RConn1) : v(+) = v(-)
%     idealtransformer n — primaire (LConn1, LConn2), secondaire (RConn1,
%                  RConn2) : v1 = n v2, i2 = n i1 ; mutualinductor L1, L2,
%                  k, i1, i2 ; opencircuit
%     voltagecontrolledvoltagesource K, currentcontrolledvoltagesource K —
%                  la commande à gauche, la sortie à droite
%     diode Vf, Ron, Goff — passante de + à - au-delà de Vf
%     electricalswitch R_closed, G_open, Threshold — fermé quand le signal
%                  physique de son entrée dépasse Threshold
%     nchannelmosfet — grille (LConn1), drain, source (RConn1, RConn2) :
%                  parameterization 'Specify from a datasheet' (RDS_on, Ids,
%                  Vgs) ou 'Specify using equation parameters directly' (K) ;
%                  Vth, L, RS, RD, Ciss, Crss, Coss
%     npnbipolartransistor — base (LConn1), collecteur, émetteur (RConn1,
%                  RConn2) : parameterization, de même (h_oe, Ic, Vbe, Ib, ou
%                  IS, VAF) ; BF, BR, Tm1, RC, RE, RB, CBC, CBE
%                  Les transistors et leurs capacités font un modèle raide :
%                  prendre ode15s, ode23t ou ode23tb.
%     simulinkpsconverter InputSignalUnit, ApplyAffineConversion,
%                  FilteringAndDerivatives ('Provide signals', 'Filter input,
%                  derivatives calculated', 'Zero derivatives (piecewise
%                  constant)'), SimscapeFilterOrder, InputFilterTimeConstant ;
%                  pssimulinkconverter OutputSignalUnit, ApplyAffineConversion
%   Simscape, mécanique (R à gauche, C à droite ; une force ou un couple
%   positif pousse R) :
%     mass mass, v ; translationalspring spr_rate, x ; translationaldamper D
%     inertia inertia, w ; rotationalspring spr_rate, phi ; rotationaldamper D
%     mechanicaltranslationalreference, mechanicalrotationalreference
%     translationalhardstop upper_bnd, lower_bnd, stiff_up, stiff_low, D_up,
%                  D_low, model, transition, x — une butée, x la position de
%                  R au départ ; rotationalhardstop, de même, phi l'angle
%     translationalfriction brkwy_frc, brkwy_vel, Col_frc, visc_coef ;
%                  rotationalfriction brkwy_trq, brkwy_vel, Col_trq, visc_coef
%     idealforcesource, idealtorquesource, idealtranslationalvelocitysource,
%                  idealangularvelocitysource — commandés par leur entrée
%     idealtranslationalmotionsensor x0, idealrotationalmotionsensor phi0 —
%                  deux sorties, la vitesse et la position ; idealforcesensor,
%                  idealtorquesensor — une sortie
%     rotationalelectromechanicalconverter K — + et - (LConn1, LConn2), R et
%                  C (RConn1, RConn2) : v = K w, couple = K i
%     translationalelectromechanicalconverter K — de même : v = K u, F = K i
%     translationalinerter B, v ; rotationalinerter B, w — F = B d(vR-vC)/dt
%     translationalfreeend, rotationalfreeend — un port libre
%     gearbox ratio — S (LConn1), O (RConn1) : w(S) = ratio w(O)
%     wheelandaxle radius, orientation — l'essieu A (LConn1), la périphérie
%                  P (RConn1) : v(P) = r w(A)
%   Simscape, thermique (A à gauche, B à droite ; températures absolues,
%   en K, degC ou degF) :
%     thermalmass mass, sp_heat, T ; thermalreference — le zéro absolu
%     conductiveheattransfer area, thickness, th_cond ;
%                  convectiveheattransfer area, heat_tr_coeff
%     idealtemperaturesource — T(B) - T(A) = entrée ; idealheatflowsource —
%                  un flux de A vers B ; idealtemperaturesensor T(A) - T(B),
%                  idealheatflowsensor — une sortie
%     perfectinsulator — une paroi que la chaleur ne traverse pas
%   Simscape, signaux physiques (des signaux en unités SI ; un paramètre
%   NOM_unit dit l'unité de NOM) :
%     psgain Gain ; psconstant Constant ; psadd, pssubtract (I1 - I2),
%                  psproduct, psdivide (I1 / I2), psmax, psmin — deux entrées
%     psabs, pssign, psceil, psfloor, psround, psfix
%     psmathfunction Function ('sin(u)', 'cos(u)', 'exp(u)', 'log(u)',
%                  '10.^u', 'log10(u)', 'u.^2', 'sqrt(u)', '1./u', 'tanh(u)',
%                  'u.^v'), v
%     psintegrator InitialCondition, ExternalReset, InitialConditionSource,
%                  LimitOutput ('None', 'Upper', 'Lower', 'Both'), UpperLimit,
%                  LowerLimit
%     pssaturation, psdeadzone UpperLimit, LowerLimit ; psswitch Threshold —
%                  I1 si la commande I2 atteint le seuil, I3 sinon
%     psconstantdelay DelayTime, InputHistory ; psterminator
%     pslookuptable1d x, f ; pslookuptable2d x1, x2, f (numel(x1) lignes,
%                  numel(x2) colonnes) — InterpolationMethod ('Linear',
%                  'Smooth'), ExtrapolationMethod ('Linear', 'Nearest', 'Error')
%
%   Fonctions de l'utilisateur :
%     fcn          Expr                         une expression de u, scalaire :
%                                               'u(1)*sin(u(2))', ou u[2]
%     interpretedmatlabfunction MATLABFcn, OutputDimensions — un nom de
%                  fonction ('sin') ou une expression de u
%     matlabfunction Script                     le texte d'une fonction
%                  MATLAB : ses arguments sont les entrées, ses sorties
%                  les sorties ; une variable persistante y garde un état.
%                  VariableSizeOutputs ({'y', [5 1]}) nomme celles dont la
%                  taille change d'un pas à l'autre, et leur taille maximale
%     sfunction    FunctionName, Parameters     une S-fonction de niveau 1,
%                  [sys,x0,str,ts] = f(t,x,u,flag,p1,...)
%     chart        Chart, Inputs, Outputs, InitialContext, SampleTime —
%                  une machine à états bâtie par SFCHART, SFSTATE et
%                  SFTRANSITION, états emboîtés, régions parallèles et
%                  logique temporelle compris (SFAFTER... en secondes de
%                  simulation) ; ses sorties sont des champs de son
%                  contexte, ou « etat », le rang de l'état actif. Les
%                  événements d'entrée de la machine (SFEVENT) arrivent
%                  par un port de déclenchement, après les entrées ; ses
%                  événements de sortie ont chacun un port, après les
%                  sorties, qui peut appeler un sous-système appelé par
%                  fonction
%
%   Un schéma dans un bloc :
%     subsystem    Model                un modèle entier, abrégé en un bloc ;
%                  'Enabled Subsystem', 'Triggered Subsystem', 'Enabled
%                  and Triggered Subsystem', 'If Action Subsystem',
%                  'Switch Case Action Subsystem', 'Function-Call
%                  Subsystem', 'Resettable Subsystem', 'For Iterator
%                  Subsystem' et 'While Iterator Subsystem' en donnent un
%                  qui porte déjà In1, Out1 et son port de contrôle ou son
%                  itérateur, comme dans la bibliothèque de Simulink ;
%                  'Atomic Subsystem', un sous-système atomique
%                  (TreatAsAtomicUnit 'on'), dont SystemSampleTime impose
%                  la période aux blocs qui l'héritent. Variant ('on') en fait un
%                  sous-système à variantes : ses variantes, des
%                  sous-systèmes posés dedans sans lien, portent chacune
%                  sa condition VariantControl — 'Mode == 1', le nom
%                  d'un Simulink.Variant, '(default)' —, et seule celle
%                  dont la condition est vraie calcule ; ses ports se
%                  raccordent par leur nom. VariantControlMode ('label')
%                  et LabelModeActiveChoice la choisissent par étiquette,
%                  AllowZeroVariantControls ('on') admet qu'aucune ne
%                  le soit. 'Variant Subsystem' en donne un garni de deux
%                  variantes, V == 1 et V == 2
%     enableport   StatesWhenEnabling (held, reset)    posé dedans : il ne
%                  calcule que quand ce port reçoit un signal positif ;
%                  PropagateVarSize dit quand il relit la taille de ses
%                  entrées de taille variable : 'Only when enabling', où
%                  ses retards peuvent la suivre, ou 'During execution'
%     triggerport  TriggerType (rising, falling, either, function-call)
%                  posé dedans : il ne calcule qu'aux fronts du signal de
%                  ce port, ou quand un Function-Call Generator l'appelle ;
%                  PropagateVarSize (During execution, Only when enabling)
%     resetport    ResetTriggerType (rising, falling, either, level, level
%                  hold), PropagateVarSize (During execution, Only when
%                  resetting) — posé dedans : ses états se remettent
%     functioncallgenerator sample_time    appelle, à chaque instant de sa
%                  période, le sous-système relié à son port
%     foriterator  IterationLimit, IterationSource (internal, external),
%                  IndexMode, ShowIterationPort, ResetStates (held, reset)
%                  posé dedans : le sous-système calcule N fois par pas
%     whileiterator WhileBlockType (while, do-while), MaxIters,
%                  ShowIterationPort, ResetStates — posé dedans : il
%                  calcule tant que l'entrée cond est vraie ; en while,
%                  l'entrée IC dit s'il commence
%     actionport   InitializeStates     posé dedans : il calcule quand un
%                  If ou un Switch Case le désigne ; PropagateVarSize
%                  (Only when execution is resumed, During execution)
%     if           NumInputs, IfExpression, ElseIfExpressions, ShowElse —
%                  conditions sur u1, u2... ; une sortie d'action par
%                  branche
%     switchcase   CaseConditions ('{1, [2 3]}', ou des membres pour une
%                  entrée énumérée : '{Couleur.Rouge, Couleur.Vert}'),
%                  ShowDefaultCase
%     eventlistener EventType (Initialize, Terminate, Reset, Reinitialize) — posé dans un
%                  sous-système sans port, il en fait une fonction
%                  d'événement, qui calcule une fois avant le premier pas
%                  (Initialize) ou après le dernier (Terminate) ; une Reset
%                  Function ne calcule pas, faute d'événement qui la
%                  déclenche. 'Initialize Function', 'Terminate Function'
%                  et 'Reset Function' de la bibliothèque en posent une
%     modelreference ModelName             un autre modèle — variable,
%                  fichier .m, .slx ou .mdl —, relu à chaque simulation,
%                  dont les blocs ne voient que son espace de travail ;
%                  ParameterArgumentValues (struct('K', '5')) ou
%                  InstanceParameters (Name, Value) donnent leur valeur
%                  à ses arguments (ParameterArgumentNames)
%     subsystemreference ReferencedSubsystem  un fichier de sous-système,
%                  NEW_SYSTEM(NOM, 'Subsystem'), déroulé à sa place
%
%   Le sous-système porte le modèle qu'il abrège, bâti comme les autres
%   par NEW_SYSTEM. Ses blocs INPORT sont ses entrées et ses blocs OUTPORT
%   ses sorties, dans l'ordre de leur paramètre Port. SIM le déplie avant
%   de simuler : le résultat est exactement celui du schéma écrit à plat.
%   Un port de contrôle posé dedans en fait un sous-système conditionnel :
%   ce port est une entrée de plus, après les autres, que ADD_LINE
%   désigne par 'sous/Enable', 'sous/Trigger' ou 'sous/Ifaction'. À
%   l'arrêt, ses sorties tiennent leur dernière valeur, ou reviennent à
%   leur valeur initiale (OutputWhenDisabled), et ses états tiennent, ou
%   repartent à la reprise (StatesWhenEnabling). Un sous-système itéré ne
%   se déplie pas : son modèle calcule plusieurs fois par pas, ses blocs à
%   état avançant à chaque itération, et ses sorties sont celles de la
%   dernière.
%
%   ADD_BLOCK(MODELE,'bibliotheque/bloc',NOM) recopie un bloc d'une
%   bibliothèque bâtie par NEW_SYSTEM(...,'Library') — ou d'un autre
%   modèle —, ouverte, dans l'espace de travail ou en fichier. Le bloc
%   d'une bibliothèque y reste lié : GET_PARAM(...,'ReferenceBlock') le
%   dit, et la simulation reprend la bibliothèque telle qu'elle est alors,
%   en gardant les valeurs du masque que le bloc a reçues.
%
%   Un type inconnu est refusé, comme un paramètre que le bloc n'a pas :
%   rangé sans être lu, il ferait croire à un réglage qui n'a pas lieu.
%   Les noms de paramètres se lisent sans égard à la casse, et les noms
%   de Simulink valent pour ceux de MatLibre (« Inputs » pour les signes
%   d'une sommation). Deux blocs du même modèle ne portent pas le même
%   nom ; ADD_BLOCK(...,'MakeNameUnique','on') en choisit un libre.
%
%   Tout bloc accepte en outre POSITION, [gauche haut droite bas] comme
%   dans Simulink : il garde alors la place qu'on lui donne, au lieu
%   d'être rangé par couches.
%
%   Un paramètre numérique donné entre apostrophes est une expression,
%   évaluée dans l'espace de travail de base au moment où l'on simule —
%   comme dans Simulink. C'est ainsi qu'un modèle et un programme
%   partagent leurs variables :
%
%      K = 4;
%      m = add_block(m, 'gain', 'k', 'Gain', 'K');   % non pas 4, mais K
%      r = sim(m, 1, 0.01);                          % le gain vaut 4
%      K = 10; r = sim(m, 1, 0.01);                  % il vaut 10
%
%   La forme de MATLAB : H = ADD_BLOCK(SOURCE,DESTINATION,'Param',VALEUR,...)
%   pose dans un modèle de la session — NEW_SYSTEM('nom') l'y met — le bloc
%   SOURCE ('simulink/Sources/Step', 'built-in/Gain', ou le chemin d'un
%   bloc existant, qu'elle recopie) sous le chemin DESTINATION,
%   'nom/bloc' ou 'nom/sousSysteme/bloc', et rend sa poignée. Position s'y
%   donne en pixels, et un bloc pris à la bibliothèque y prend les défauts
%   de Simulink là où MatLibre en a d'autres : un bloc discret hérite sa
%   période (SampleTime -1), To Workspace range une timeseries. Un Inport
%   ou un Outport y prend le rang suivant (Port) ; un rang donné s'insère
%   et décale ceux qui le suivent : les ports d'un système vont de 1 à N.
%
%   Tout bloc porte aussi Position, Orientation, les couleurs, Tag,
%   Description, UserData... et Commented : 'on' retire le bloc du calcul
%   — ce qu'il alimentait lit zéro —, 'through' le fait traverser, chaque
%   sortie rendant l'entrée de même rang.
%
%   Exemple :
%      m = new_system('rampe');
%      m = add_block(m, 'constant', 'un', 'Value', 2);
%      m = add_block(m, 'Integrator', 'integ', 'InitialCondition', 0);
%      get_param(m, 'integ', 'BlockType')         % 'integrator'
%
%   Voir aussi NEW_SYSTEM, ADD_LINE, SET_PARAM, DELETE_BLOCK, SIM, OPEN_SYSTEM.
    % La forme de MATLAB : le modèle désigné par son nom ou sa poignée.
    if ~isstruct(modele)
        if nargin < 3
            reste = {};
        else
            reste = [{nom}, varargin];
        end
        pose = matlibre_sl_nomme('add_block', nargout, modele, type, reste{:});
        clear modele
        if nargout > 0
            modele = pose;
        end
        return
    end
    nom = char(nom);
    % « bibliotheque/bloc » : un bloc d'une bibliothèque de l'utilisateur,
    % ou d'un autre modèle, recopié — et lié s'il vient d'une bibliothèque.
    [source, reference] = blocAilleurs(type);
    if ~isempty(source)
        modele = poserCopie(modele, source, reference, nom, varargin);
        return
    end
    entree = matlibre_sl_catalogue('type', type);
    if strcmp(entree.famille, 'Interne')
        % les blocs que le dépliage fabrique ne se posent pas à la main
        error('Simulink:Commands:InvalidBlockType', ...
              ['Block type ''%s'' is internal to MatLibre: subsystem expansion ' ...
               'creates it, and it cannot be added. Add the subsystem instead.'], ...
              char(type));
    end
    unique = false;
    reglages = {};
    for k = 1:2:numel(varargin)
        if k + 1 > numel(varargin)
            error('Simulink:Commands:ParamValuePairs', ...
                  'Parameters of block ''%s'' must be name-value pairs.', ...
                  nom);
        end
        if strcmpi(char(varargin{k}), 'MakeNameUnique')
            unique = strcmpi(char(varargin{k + 1}), 'on');
            continue
        end
        reglages(end + 1:end + 2) = varargin(k:k + 1); %#ok<AGROW>
    end
    if ~isfield(modele, 'blocs')
        error('Simulink:Commands:InvalidModel', ...
              'ADD_BLOCK requires a model built by NEW_SYSTEM.');
    end
    % Les sous-systèmes conditionnels de la bibliothèque arrivent garnis,
    % comme dans Simulink : une entrée reliée à une sortie, et leurs ports
    % de contrôle.
    if strcmp(entree.type, 'subsystem') && ...
       ~any(strcmpi(reglages(1:2:end), 'Model') | strcmpi(reglages(1:2:end), 'Modele'))
        gabarit = gabaritDeSousSysteme(type, nom);
        if ~isempty(gabarit)
            reglages(end + 1:end + 2) = {'Model', gabarit};
        end
    end
    % Divide, Subtract, Sum of Elements, Product of Elements : des Product
    % et des Sum que la bibliothèque de Simulink règle d'avance.
    avance = prereglages(type);
    for j = 1:size(avance, 1)
        if ~any(ismember(lower(reglages(1:2:end)), lower(avance{j, 3})))
            reglages(end + 1:end + 2) = avance(j, 1:2);
        end
    end
    % Un « Variant Subsystem » de la bibliothèque est un sous-système à
    % variantes : Variant vaut 'on'.
    if strcmp(entree.type, 'subsystem') && estVariante(type) && ...
       ~any(strcmpi(reglages(1:2:end), 'Variant'))
        reglages(end + 1:end + 2) = {'Variant', 'on'};
    end
    if existe(modele, nom)
        if ~unique
            error('Simulink:Commands:AddBlockCantAdd', ...
                  ['Model ''%s'' already has a block named ''%s'': two blocks of the ' ...
                   'same system cannot have the same name. ADD_BLOCK(..., ' ...
                   '''MakeNameUnique'', ''on'') picks a free one.'], ...
                  char(modele.nom), nom);
        end
        base = regexprep(nom, '\d+$', '');
        rang = 1;
        while existe(modele, sprintf('%s%d', base, rang))
            rang = rang + 1;
        end
        nom = sprintf('%s%d', base, rang);
    end
    bloc = struct();
    bloc.type = entree.type;
    bloc.nom = nom;
    bloc.parametres = struct();
    for k = 1:2:numel(reglages)
        canon = matlibre_sl_catalogue('parametre', entree, reglages{k});
        if isempty(canon)
            error('Simulink:Commands:ParamUnknown', ...
                  ['Block ''%s'' (%s) does not have a parameter named ''%s''. Its ' ...
                   'parameters are: %s.'], nom, entree.affiche, char(reglages{k}), ...
                  strjoin(entree.params(:, 1).', ', '));
        end
        if strcmp(canon, 'Commented')
            reglages{k + 1} = matlibre_sl_parametre('choix', reglages{k + 1}, 'Commented', ...
                                                    {'off', 'on', 'through'});
        end
        if isempty(matlibre_sl_masque('canon', canon))
            bloc.parametres.(canon) = reglages{k + 1};
        else
            bloc = matlibre_sl_masque('regler', bloc, canon, reglages{k + 1});
        end
    end
    modele.blocs{end + 1} = bloc;
end

% Le contenu d'un sous-système conditionnel de la bibliothèque, désigné
% par son nom ou son chemin ; vide pour un autre.
function gabarit = gabaritDeSousSysteme(designation, nom)
    gabarit = [];
    if isstruct(designation)
        return
    end
    texte = char(designation);
    barre = find(texte == '/', 1, 'last');
    if ~isempty(barre)
        texte = texte(barre + 1:end);
    end
    cle = lower(regexprep(texte, '\s', ''));
    switch cle
        case 'enabledsubsystem'
            controles = {'enableport', 'Enable'};
        case 'triggeredsubsystem'
            controles = {'triggerport', 'Trigger'};
        case 'enabledandtriggeredsubsystem'
            controles = {'enableport', 'Enable'; 'triggerport', 'Trigger'};
        case {'ifactionsubsystem', 'switchcaseactionsubsystem'}
            controles = {'actionport', 'Action Port'};
        case 'function-callsubsystem'
            controles = {'triggerport', 'function'};
        case 'resettablesubsystem'
            controles = {'resetport', 'Reset'};
        case 'atomicsubsystem'
            controles = cell(0, 2);
        case 'foriteratorsubsystem'
            controles = {'foriterator', 'For Iterator'};
        case 'whileiteratorsubsystem'
            controles = {'whileiterator', 'While Iterator'};
        case 'foreachsubsystem'
            controles = {'foreach', 'For Each'};
        case {'initializefunction', 'terminatefunction', 'resetfunction'}
            % une fonction d'événement : son Event Listener, sans port
            types = struct('initializefunction', 'Initialize', 'terminatefunction', 'Terminate', ...
                           'resetfunction', 'Reset');
            gabarit = new_system(regexprep(nom, '[^A-Za-z0-9_]', '_'));
            gabarit = add_block(gabarit, 'eventlistener', 'Event Listener', ...
                                'EventType', types.(cle));
            return
        case 'simulinkfunction'
            % y = f(u) : un Trigger qui en fait une fonction appelée par son
            % nom, un argument d'entrée u relié à l'argument de sortie y
            gabarit = new_system(regexprep(nom, '[^A-Za-z0-9_]', '_'));
            gabarit = add_block(gabarit, 'triggerport', 'f', 'TriggerType', 'function-call', ...
                                'IsSimulinkFunction', 'on', 'FunctionName', 'f');
            gabarit = add_block(gabarit, 'argin', 'u', 'ArgumentName', 'u');
            gabarit = add_block(gabarit, 'argout', 'y', 'ArgumentName', 'y');
            gabarit = add_line(gabarit, 'u', 'y');
            return
        case 'variantsubsystem'
            % deux variantes qui laissent passer leur entrée, V == 1 et
            % V == 2, entre In1 et Out1 — sans lien, comme dans Simulink
            gabarit = new_system(regexprep(nom, '[^A-Za-z0-9_]', '_'));
            gabarit = add_block(gabarit, 'inport', 'In1', 'Port', 1);
            gabarit = add_block(gabarit, 'outport', 'Out1', 'Port', 1);
            variante = new_system('Variante');
            variante = add_block(variante, 'inport', 'In1', 'Port', 1);
            variante = add_block(variante, 'outport', 'Out1', 'Port', 1);
            variante = add_line(variante, 'In1', 'Out1');
            gabarit = add_block(gabarit, 'subsystem', 'Choix1', 'Model', variante, ...
                                'VariantControl', 'V == 1');
            gabarit = add_block(gabarit, 'subsystem', 'Choix2', 'Model', variante, ...
                                'VariantControl', 'V == 2');
            return
        otherwise
            return
    end
    gabarit = new_system(regexprep(nom, '[^A-Za-z0-9_]', '_'));
    gabarit = add_block(gabarit, 'inport', 'In1', 'Port', 1);
    gabarit = add_block(gabarit, 'outport', 'Out1', 'Port', 1);
    gabarit = add_line(gabarit, 'In1', 'Out1');
    for k = 1:size(controles, 1)
        gabarit = add_block(gabarit, controles{k, 1}, controles{k, 2});
    end
    if strcmp(cle, 'foreachsubsystem')
        % comme dans la bibliothèque de Simulink : In1 découpé élément par
        % élément
        gabarit = set_param(gabarit, 'For Each', 'InputPartition', {'on'});
    end
    if strcmp(cle, 'function-callsubsystem')
        gabarit = set_param(gabarit, 'function', 'TriggerType', 'function-call');
    end
end

% Le réglage qu'un bloc de la bibliothèque porte d'avance, désigné par
% son nom : un Divide divise, un Subtract soustrait, un Sum of Elements
% somme les éléments de sa seule entrée.
% Les réglages qu'un bloc de la bibliothèque porte d'avance : {nom, valeur,
% noms qui le désignent}, un par ligne. Un réglage donné l'emporte.
function avance = prereglages(designation)
    avance = cell(0, 3);
    if isstruct(designation)
        return
    end
    texte = char(designation);
    barre = find(texte == '/', 1, 'last');
    bibliotheque = ~isempty(barre);
    if bibliotheque
        texte = texte(barre + 1:end);
    end
    signes = {'Signs', 'Inputs', 'ListOfSigns'};
    switch lower(regexprep(texte, '\s', ''))
        case 'divide'
            avance = {'Inputs', '*/', {'Inputs'}};
        case 'atomicsubsystem'
            avance = {'TreatAsAtomicUnit', 'on', {'TreatAsAtomicUnit'}};
        case 'floatingscope'
            avance = {'Floating', 'on', {'Floating'}};
        case 'productofelements'
            avance = {'Inputs', '*', {'Inputs'}};
        case 'subtract'
            avance = {'Signs', '+-', signes};
        case 'sumofelements'
            avance = {'Signs', '+', signes};
        case 'indexvector'
            avance = {'Inputs', 1, {'Inputs'}; ...
                      'DataPortOrder', 'Zero-based contiguous', {'DataPortOrder'}};
        case 'integratorlimited'
            avance = {'LimitOutput', 'on', {'LimitOutput'}; ...
                      'UpperSaturationLimit', 1, {'UpperSaturationLimit'}; ...
                      'LowerSaturationLimit', 0, {'LowerSaturationLimit'}};
        case 'signedsqrt'
            avance = {'Operator', 'signedSqrt', {'Operator'}};
        case 'reciprocalsqrt'
            avance = {'Operator', 'rSqrt', {'Operator'}};
        case 'discretepidcontroller(2dof)'
            avance = {'TimeDomain', 'Discrete-time', {'TimeDomain'}};
        case 'discretepidcontroller'
            avance = {'TimeDomain', 'Discrete-time', {'TimeDomain'}};
        case 'delay'
            % le Delay de la bibliothèque retarde de deux pas ; le type
            % « delay » de MatLibre, comme Unit Delay, d'un seul
            if bibliotheque
                avance = {'DelayLength', 2, {'DelayLength'}};
            end
        case 'variabletimedelay'
            avance = {'VariableDelayType', 'Variable time delay', {'VariableDelayType'}};
        case 'resettabledelay'
            avance = {'ExternalReset', 'Rising', {'ExternalReset'}; ...
                      'InitialConditionSource', 'Input port', {'InitialConditionSource'}};
        case 'enableddelay'
            avance = {'ShowEnablePort', 'on', {'ShowEnablePort'}};
        case 'variableintegerdelay'
            avance = {'DelayLengthSource', 'Input port', {'DelayLengthSource'}};
    end
end

function oui = estVariante(designation)
    oui = false;
    if isstruct(designation)
        return
    end
    texte = char(designation);
    barre = find(texte == '/', 1, 'last');
    if ~isempty(barre)
        texte = texte(barre + 1:end);
    end
    oui = strcmp(lower(regexprep(texte, '\s', '')), 'variantsubsystem');
end

% Un bloc désigné par « modele/bloc », quand MODELE est une bibliothèque
% ou un modèle connus — ouverts, dans l'espace de travail ou en fichier — et
% qu'il y porte un bloc de ce nom. Les chemins de la bibliothèque de
% Simulink ne s'y prennent pas : ils sont au catalogue.
function [source, reference] = blocAilleurs(designation)
    source = [];
    reference = '';
    if ~(ischar(designation) || isstring(designation))
        return
    end
    texte = char(designation);
    barre = find(texte == '/', 1);
    if isempty(barre) || any(strcmpi(texte(1:barre - 1), {'simulink', 'sflib'}))
        return
    end
    nomModele = texte(1:barre - 1);
    chemin = texte(barre + 1:end);
    try
        bibliotheque = matlibre_sl_modele(nomModele);
    catch
        return
    end
    [parent, feuille] = deuxParties(chemin);
    if ~isempty(parent)
        try
            bibliotheque = matlibre_sl_dedans(bibliotheque, parent);
        catch
            return
        end
    end
    for k = 1:numel(bibliotheque.blocs)
        if strcmp(bibliotheque.blocs{k}.nom, feuille)
            source = bibliotheque.blocs{k};
            if isfield(bibliotheque.parametres, 'BlockDiagramType') && ...
               strcmpi(bibliotheque.parametres.BlockDiagramType, 'library')
                reference = texte;
            end
            return
        end
    end
end

function [parent, feuille] = deuxParties(chemin)
    barre = find(chemin == '/', 1, 'last');
    if isempty(barre)
        parent = '';
        feuille = chemin;
    else
        parent = chemin(1:barre - 1);
        feuille = chemin(barre + 1:end);
    end
end

function modele = poserCopie(modele, source, reference, nom, reglages)
    if existe(modele, nom)
        error('Simulink:Commands:AddBlockCantAdd', ...
              ['Model ''%s'' already has a block named ''%s'': two blocks of the ' ...
               'same system cannot have the same name.'], char(modele.nom), nom);
    end
    bloc = struct('type', source.type, 'nom', nom, 'parametres', source.parametres);
    if ~isempty(reference)
        bloc.reference = reference;
    end
    modele.blocs{end + 1} = bloc;
    for k = 1:2:numel(reglages) - 1
        if strcmpi(char(reglages{k}), 'MakeNameUnique')
            continue
        end
        modele = set_param(modele, nom, reglages{k}, reglages{k + 1});
    end
end

function oui = existe(modele, nom)
    oui = false;
    for i = 1:numel(modele.blocs)
        if strcmp(modele.blocs{i}.nom, nom)
            oui = true;
            return
        end
    end
end
