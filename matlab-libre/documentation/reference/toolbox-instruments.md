# Toolbox `instruments`

```
% Instrument Control Toolbox — pilotage d'instruments programmables.
%
% L'instrument de VISADEV est simulé — un multimètre et une alimentation qui suivent
% IEEE 488.2 et SCPI : formes courtes et longues des commandes, file
% d'erreurs lue par SYST:ERR?.
%
% Liaison
%   visadev    - Ouvre une liaison, une poignée, vers une adresse VISA
%
%   tcpclient  - Se connecte à un serveur TCP/IP
%   tcpserver  - Attend un client TCP/IP
%   echotcpip  - Serveur qui renvoie ce qu'il reçoit, pour les essais
%   serialport - Ouvre un port série
%   serialportlist - Noms des ports série
%
% TCPCLIENT, TCPSERVER et SERIALPORT sont de vraies liaisons ; ils ont en
% commun read, write, readline, writeline, flush, configureTerminator et
% configureCallback.
%
% Échange avec un instrument simulé
%   writeline  - Envoie une commande SCPI
%   readline   - Lit la réponse qui attend, sous forme de chaîne
%   writeread  - Envoie et lit d'un coup : la forme à préférer
%   query      - La même chose, en caractères, comme les anciennes interfaces
```

## `matlibre_liaison`

```
MATLIBRE_LIAISON Ce que TCPCLIENT, TCPSERVER et SERIALPORT ont en commun.
  Classe interne : lire et écrire des nombres, des lignes et du texte
  sur une liaison d'octets, la fin de ligne et les rappels.

  Voir aussi TCPCLIENT, TCPSERVER, SERIALPORT.
```

## `matlibre_scpi`

```
MATLIBRE_SCPI Fait exécuter une commande SCPI par l'instrument simulé.
  MATLIBRE_SCPI(V,COMMANDE) interprète COMMANDE comme le ferait un
  multimètre doublé d'une alimentation : une requête (terminée par « ? »)
  range sa réponse dans la file de sortie de V, une commande de réglage
  change l'état, et une commande inconnue range l'erreur -113 dans la
  file d'erreurs. Les en-têtes suivent SCPI-99 : forme courte (les
  majuscules du mot-clé) ou longue, sans égard à la casse, nœuds entre
  crochets facultatifs. Plusieurs commandes se séparent par « ; ».

  Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.

  Voir aussi VISADEV, WRITELINE.
```

## `query`

```
QUERY Envoie une requête et lit sa réponse, en texte.
  [REPONSE,V] = QUERY(V,COMMANDE) enchaîne WRITELINE et READLINE et rend
  la réponse en tableau de caractères, comme le QUERY des anciennes
  interfaces de MATLAB. WRITEREAD est la forme moderne. V, une poignée,
  est rendu en second pour les programmes qui le reprenaient.

  Exemple :
     v = visadev('TCPIP0::192.168.1.10::inst0::INSTR');
     identite = query(v, '*IDN?');
     tension = str2double(query(v, 'MEAS:VOLT?'));

  Voir aussi WRITEREAD, WRITELINE, READLINE, VISADEV.
```

## `readline`

```
READLINE Lit une réponse de l'instrument.
  REPONSE = READLINE(V) lit la plus ancienne réponse que l'instrument V
  (VISADEV) tient prête, sous forme de chaîne, comme MATLAB.

  La réponse arrive toujours en texte, jamais en nombre : c'est la
  source d'erreur la plus fréquente du pilotage d'instrument. Il faut
  la convertir soi-même, par STR2DOUBLE ou SSCANF.

  Si rien n'attend — la dernière commande réglait sans interroger, ou
  l'instrument ne l'a pas comprise —, un vrai appareil laisse expirer
  le délai : READLINE avertit et rend une chaîne vide, et l'instrument
  range l'erreur -420 (« Query UNTERMINATED »). Il ne rend jamais une
  réponse ancienne à la place de celle attendue.

  Exemple :
     v = visadev('TCPIP0::192.168.1.10::inst0::INSTR');
     writeline(v, 'MEAS:VOLT?');
     tension = str2double(readline(v))

  Voir aussi WRITELINE, WRITEREAD, VISADEV, STR2DOUBLE.
```

## `serialport`

```
SERIALPORT Liaison avec un appareil par un port série.
  S = SERIALPORT(PORT,BAUDS) ouvre le port série PORT — 'COM3' sous
  Windows, '/dev/ttyUSB0' sous Linux, '/dev/cu.usbserial-1' sous macOS ;
  SERIALPORTLIST donne leurs noms — à la vitesse BAUDS. Si le port
  n'existe pas ou sert déjà, il lève une erreur. SERIALPORT(...,Nom,Valeur)
  règle aussi :

     Parity        "none" (défaut), "even" ou "odd"
     DataBits      8 (défaut), 7, 6 ou 5
     StopBits      1 (défaut), 1.5 ou 2
     FlowControl   "none" (défaut), "hardware" ou "software"
     ByteOrder     "little-endian" (défaut) ou "big-endian"
     Timeout       10 s, pour lire et écrire

  SERIALPORT sans argument rouvre le dernier port, réglé de même.

  Ces propriétés, et BaudRate, se changent ensuite sur l'objet ouvert.

  READ(S,N,TYPE) attend N valeurs et rend des doubles, ou du texte pour
  'char' et 'string' ; WRITE(S,DATA,TYPE) écrit. WRITELINE et READLINE
  échangent des lignes ; CONFIGURETERMINATOR, CONFIGURECALLBACK et FLUSH
  vont comme pour TCPCLIENT. GETPINSTATUS lit les broches, SETRTS et
  SETDTR en commandent deux, SERIALBREAK envoie une coupure.

  Le port se libère avec l'objet : CLEAR S, ou DELETE(S).

  Exemple :
     ports = serialportlist("available");
     if ~isempty(ports)
         s = serialport(ports(1), 9600, 'Timeout', 1);
         clear s
     end

  Voir aussi SERIALPORTLIST, TCPCLIENT, VISADEV.
```

## `serialportlist`

```
SERIALPORTLIST Noms des ports série de la machine.
  PORTS = SERIALPORTLIST rend un tableau de chaînes, un nom par port ;
  vide s'il n'y en a pas. SERIALPORTLIST("available") ne garde que ceux
  qu'on peut ouvrir maintenant ; SERIALPORTLIST("all") les rend tous.

  Exemple :
     ports = serialportlist;
     isstring(ports)                 % 1

  Voir aussi SERIALPORT.
```

## `tcpclient`

```
TCPCLIENT Client TCP/IP.
  T = TCPCLIENT(ADRESSE,PORT) se connecte au serveur ADRESSE — un nom ou
  une adresse IP — sur le port PORT, de 1 à 65535. Si la connexion
  échoue, il lève une erreur. TCPCLIENT(...,Nom,Valeur) règle aussi
  Timeout (10 s, pour lire et écrire), ConnectTimeout (Inf),
  EnableTransferDelay (true : l'algorithme de Nagle), ByteOrder, Tag.

  WRITE(T,DATA,TYPE) écrit des nombres ou du texte, dans leur propre
  type si TYPE manque ; READ(T,N,TYPE) attend N valeurs de ce type
  ('uint8' par défaut) et les rend dans cette classe ; READ(T), tout ce
  qui est arrivé. WRITELINE et READLINE échangent des lignes de texte ;
  CONFIGURETERMINATOR choisit leur fin ('LF', 'CR', 'CR/LF' ou 0 à 255).
  Au bout du délai, READ rend ce qui est arrivé et READLINE [], avec un
  avertissement. FLUSH oublie ce qui attend.

  CONFIGURECALLBACK(T,'terminator',F) ou (T,'byte',N,F) appelle F(T,EVT)
  à chaque ligne, ou tous les N octets ; (T,'off') l'arrête. Le rappel
  part pendant PAUSE, DRAWNOW et UIWAIT, et au repos dans le bureau.

  La connexion se ferme avec l'objet : CLEAR T, ou DELETE(T).

  Exemple :
     port = randi([20000 60000]);
     echotcpip('on', port)
     t = tcpclient('localhost', port);
     writeline(t, 'echo this string.');
     readline(t)                     % "echo this string."
     write(t, uint8([1 2 3]));
     read(t, 3)                      % 1 2 3
     clear t
     echotcpip('off')

  Voir aussi TCPSERVER, SERIALPORT, ECHOTCPIP, WEBREAD, VISADEV.
```

## `tcpserver`

```
TCPSERVER Serveur TCP/IP d'un client à la fois.
  T = TCPSERVER(PORT) attend un client sur toutes les adresses de la
  machine ; TCPSERVER(ADRESSE,PORT), sur une seule ("localhost" ne laisse
  entrer que les programmes de cette machine). TCPSERVER(...,Nom,Valeur)
  règle aussi Timeout, ByteOrder, ConnectionChangedFcn, Tag.

  Connected dit si un client est là, ClientAddress et ClientPort qui il
  est. Quand il part, un autre peut venir. ConnectionChangedFcn est
  appelée à l'arrivée et au départ, sous la forme F(T,EVT).

  READ(T,N,TYPE) rend des doubles, ou du texte ; WRITE(T,DATA,TYPE) écrit
  en 'uint8' si TYPE manque. READLINE, WRITELINE, CONFIGURETERMINATOR,
  CONFIGURECALLBACK et FLUSH vont comme pour TCPCLIENT.

  Exemple :
     port = randi([20000 60000]);
     s = tcpserver('localhost', port);
     c = tcpclient('localhost', port);
     write(c, [4 8 15 16 23 42], 'uint8');
     read(s, 6)                      % 4 8 15 16 23 42
     writeline(s, 'bonjour');
     readline(c)                     % "bonjour"
     clear c s

  Voir aussi TCPCLIENT, ECHOTCPIP, SERIALPORT.
```

## `visadev`

```
VISADEV Liaison VISA vers un instrument simulé.
  V = VISADEV(ADRESSE) ouvre une liaison vers l'instrument désigné par
  une adresse VISA — 'TCPIP0::192.168.1.10::inst0::INSTR',
  'USB0::0x1234::0x5678::INSTR', 'GPIB0::14::INSTR'.

  Comme dans MATLAB, V est une poignée : WRITELINE(V,COMMANDE) puis
  READLINE(V) lit la réponse, sans qu'il faille reprendre V. WRITEREAD
  enchaîne les deux.

  Il n'y a pas ici de vrai matériel : l'instrument est un multimètre et
  une alimentation simulés, qui suivent IEEE 488.2 et SCPI. Les
  commandes s'écrivent en forme courte ou longue, en majuscules ou non
  (MEAS:VOLT? ou measure:voltage:dc?) ; une commande inconnue va dans la
  file d'erreurs (-113, « Undefined header »), que SYST:ERR? lit, et ne
  prépare aucune réponse. L'instrument répond à *IDN?, *RST, *CLS,
  *OPC?, *ESR?, *TST?, SYST:ERR?, MEAS:VOLT[:DC]?, MEAS:CURR[:DC]?,
  VOLT, VOLT?, CURR, CURR?, CONF:VOLT[:DC], CONF:CURR[:DC], TRIG:SOUR et
  OUTP.

  Propriétés : ResourceName (ou adresse), Timeout, journal (les
  commandes envoyées, dans l'ordre) et derniereReponse.

  Exemple :
     v = visadev('TCPIP0::192.168.1.10::inst0::INSTR');
     writeline(v, '*IDN?');
     identite = readline(v)
     tension = str2double(writeread(v, 'MEASure:VOLTage:DC?'));

  Voir aussi WRITELINE, READLINE, WRITEREAD, QUERY.
```

## `writeline`

```
WRITELINE Envoie une commande à l'instrument.
  WRITELINE(V,COMMANDE) envoie COMMANDE, une ligne de texte SCPI, à
  l'instrument V (VISADEV). Comme dans MATLAB, V est une poignée : la
  réponse d'une requête attend dans l'instrument, et READLINE(V) la lit
  ensuite. V = WRITELINE(V,COMMANDE) rend la même poignée, pour les
  programmes écrits quand l'instrument était une valeur.

  Une commande de réglage — sans point d'interrogation — ne prépare
  aucune réponse ; une commande que l'instrument ne connaît pas non
  plus : elle range l'erreur -113 dans sa file, que SYST:ERR? lit.

  Exemple :
     v = visadev('TCPIP0::192.168.1.10::inst0::INSTR');
     writeline(v, 'VOLT 3.3');
     writeline(v, 'VOLT?');
     str2double(readline(v))         % 3.3

  Voir aussi READLINE, WRITEREAD, VISADEV.
```

## `writeread`

```
WRITEREAD Envoie une requête et lit sa réponse.
  REPONSE = WRITEREAD(V,COMMANDE) enchaîne WRITELINE et READLINE, comme
  dans MATLAB : c'est la forme à employer pour toute requête, elle ne
  laisse pas de place à la confusion entre la réponse attendue et une
  autre.

  Exemple :
     v = visadev('TCPIP0::192.168.1.10::inst0::INSTR');
     identite = writeread(v, '*IDN?')
     tension = str2double(writeread(v, 'MEASure:VOLTage:DC?'));

  Voir aussi WRITELINE, READLINE, VISADEV.
```

