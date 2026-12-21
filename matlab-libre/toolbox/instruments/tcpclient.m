classdef tcpclient < matlibre_liaison
%TCPCLIENT Client TCP/IP.
%   T = TCPCLIENT(ADRESSE,PORT) se connecte au serveur ADRESSE — un nom ou
%   une adresse IP — sur le port PORT, de 1 à 65535. Si la connexion
%   échoue, il lève une erreur. TCPCLIENT(...,Nom,Valeur) règle aussi
%   Timeout (10 s, pour lire et écrire), ConnectTimeout (Inf),
%   EnableTransferDelay (true : l'algorithme de Nagle), ByteOrder, Tag.
%
%   WRITE(T,DATA,TYPE) écrit des nombres ou du texte, dans leur propre
%   type si TYPE manque ; READ(T,N,TYPE) attend N valeurs de ce type
%   ('uint8' par défaut) et les rend dans cette classe ; READ(T), tout ce
%   qui est arrivé. WRITELINE et READLINE échangent des lignes de texte ;
%   CONFIGURETERMINATOR choisit leur fin ('LF', 'CR', 'CR/LF' ou 0 à 255).
%   Au bout du délai, READ rend ce qui est arrivé et READLINE [], avec un
%   avertissement. FLUSH oublie ce qui attend.
%
%   CONFIGURECALLBACK(T,'terminator',F) ou (T,'byte',N,F) appelle F(T,EVT)
%   à chaque ligne, ou tous les N octets ; (T,'off') l'arrête. Le rappel
%   part pendant PAUSE, DRAWNOW et UIWAIT, et au repos dans le bureau.
%
%   La connexion se ferme avec l'objet : CLEAR T, ou DELETE(T).
%
%   Exemple :
%      port = randi([20000 60000]);
%      echotcpip('on', port)
%      t = tcpclient('localhost', port);
%      writeline(t, 'echo this string.');
%      readline(t)                     % "echo this string."
%      write(t, uint8([1 2 3]));
%      read(t, 3)                      % 1 2 3
%      clear t
%      echotcpip('off')
%
%   Voir aussi TCPSERVER, SERIALPORT, ECHOTCPIP, WEBREAD, VISADEV.
    properties (SetAccess = private)
        Address = ''
        Port = 0
        ConnectTimeout = Inf
        EnableTransferDelay = true
    end
    properties (Dependent, SetAccess = private)
        Connected
    end
    methods
        function t = tcpclient(adresse, port, varargin)
            if nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            if ~(ischar(adresse) || (isstring(adresse) && isscalar(adresse)))
                error('MATLAB:tcpclient:invalidAddress', ...
                      'ADDRESS must be a character vector or a string scalar.');
            end
            if ~(isnumeric(port) && isscalar(port) && port >= 1 && port <= 65535 && port == fix(port))
                error('MATLAB:tcpclient:invalidPort', ...
                      'PORT must be an integer between 1 and 65535, inclusive.');
            end
            t.Address = char(adresse);
            t.Port = double(port);
            t.regler(varargin, {'Timeout', 'ConnectTimeout', 'EnableTransferDelay', ...
                                'ByteOrder', 'Tag', 'UserData'});
            [t.numero, t.jeton] = matlibre_tcp_ouvrir(t.Address, t.Port, t.ConnectTimeout, ...
                                                      t.EnableTransferDelay);
        end

        function v = get.Connected(t)
            [~, v] = matlibre_liaison_etat(t.numero);
        end

        function disp(t)
            t.afficher('tcpclient', {'Address', 'Port', 'Tag', 'NumBytesAvailable'});
        end
    end
    methods (Access = protected)
        function poser(t, nom, v)
        % Les réglages que seule la création accepte.
            switch nom
                case 'ConnectTimeout'
                    if ~(isnumeric(v) && isscalar(v) && isreal(v) && v > 0)
                        error('MATLAB:tcpclient:invalidConnectTimeout', ...
                              'ConnectTimeout must be a positive number of seconds.');
                    end
                    t.ConnectTimeout = double(v);
                case 'EnableTransferDelay'
                    if ~(isscalar(v) && (islogical(v) || isnumeric(v)))
                        error('MATLAB:tcpclient:invalidTransferDelay', ...
                              'EnableTransferDelay must be true or false.');
                    end
                    t.EnableTransferDelay = logical(v);
                otherwise
                    poser@matlibre_liaison(t, nom, v);
            end
        end

        function type = typeParDefaut(~, data)
            type = class(data);
            if strcmp(type, 'logical')
                type = 'uint8';
            end
        end

        function data = enValeurs(t, octets, datatype, taille)
            switch datatype
                case 'char'
                    data = char(octets);
                case 'string'
                    data = string(char(octets));
                otherwise
                    data = typecast(t.ordonner(octets, taille), datatype);
            end
        end
    end
end
