classdef tcpserver < matlibre_liaison
%TCPSERVER Serveur TCP/IP d'un client à la fois.
%   T = TCPSERVER(PORT) attend un client sur toutes les adresses de la
%   machine ; TCPSERVER(ADRESSE,PORT), sur une seule ("localhost" ne laisse
%   entrer que les programmes de cette machine). TCPSERVER(...,Nom,Valeur)
%   règle aussi Timeout, ByteOrder, ConnectionChangedFcn, Tag.
%
%   Connected dit si un client est là, ClientAddress et ClientPort qui il
%   est. Quand il part, un autre peut venir. ConnectionChangedFcn est
%   appelée à l'arrivée et au départ, sous la forme F(T,EVT).
%
%   READ(T,N,TYPE) rend des doubles, ou du texte ; WRITE(T,DATA,TYPE) écrit
%   en 'uint8' si TYPE manque. READLINE, WRITELINE, CONFIGURETERMINATOR,
%   CONFIGURECALLBACK et FLUSH vont comme pour TCPCLIENT.
%
%   Exemple :
%      port = randi([20000 60000]);
%      s = tcpserver('localhost', port);
%      c = tcpclient('localhost', port);
%      write(c, [4 8 15 16 23 42], 'uint8');
%      read(s, 6)                      % 4 8 15 16 23 42
%      writeline(s, 'bonjour');
%      readline(c)                     % "bonjour"
%      clear c s
%
%   Voir aussi TCPCLIENT, ECHOTCPIP, SERIALPORT.
    properties (Dependent)
        ConnectionChangedFcn
    end
    properties (SetAccess = private)
        ServerAddress = "::"
        ServerPort = 0
    end
    properties (Dependent, SetAccess = private)
        Connected
        ClientAddress
        ClientPort
    end
    methods
        function t = tcpserver(varargin)
            if nargin < 1
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            adresse = "::";
            if ~isnumeric(varargin{1})
                adresse = string(varargin{1});
                varargin(1) = [];
                if isempty(varargin)
                    error('MATLAB:minrhs', 'Not enough input arguments.');
                end
            end
            port = varargin{1};
            varargin(1) = [];
            if ~(isnumeric(port) && isscalar(port) && port >= 1 && port <= 65535 && port == fix(port))
                error('MATLAB:tcpserver:invalidPort', ...
                      'PORT must be an integer between 1 and 65535, inclusive.');
            end
            t.ServerPort = double(port);
            [t.numero, t.jeton, adresse] = matlibre_tcp_ecouter(char(adresse), t.ServerPort);
            t.ServerAddress = string(adresse);
            t.regler(varargin, {'Timeout', 'ByteOrder', 'ConnectionChangedFcn', 'Tag', 'UserData'});
        end

        function set.ConnectionChangedFcn(t, f)
            if ~(isempty(f) || isa(f, 'function_handle'))
                error('MATLAB:tcpserver:invalidCallback', ...
                      'ConnectionChangedFcn must be a function handle.');
            end
            matlibre_liaison_rappel(t, t.numero, 'ConnectionChangedFcn', f);
            t.suivre();
        end

        function f = get.ConnectionChangedFcn(t)
            f = matlibre_liaison_rappel(t, t.numero, 'ConnectionChangedFcn');
        end

        function v = get.Connected(t)
            [~, v] = matlibre_liaison_etat(t.numero);
        end

        function v = get.ClientAddress(t)
            [~, ~, v] = matlibre_liaison_etat(t.numero);
            v = string(v);
        end

        function v = get.ClientPort(t)
            [~, ouverte, ~, v] = matlibre_liaison_etat(t.numero);
            if ~ouverte
                v = [];
            end
        end

        function write(t, varargin)
        %WRITE Écrit des valeurs au client.
            t.exigerClient();
            write@matlibre_liaison(t, varargin{:});
        end

        function writeline(t, data)
        %WRITELINE Écrit une ligne de texte au client.
            t.exigerClient();
            writeline@matlibre_liaison(t, data);
        end

        function disp(t)
            t.afficher('TCPServer', {'ServerAddress', 'ServerPort', 'Connected', ...
                       'ClientAddress', 'ClientPort', 'Tag', 'NumBytesAvailable'});
        end
    end
    methods (Access = protected)
        function suivre(t)
            matlibre_liaison_suivre(t, t.numero, char(t.BytesAvailableFcnMode), ...
                t.BytesAvailableFcnCount, t.octetsDeFin(), ~isempty(t.ConnectionChangedFcn));
        end

        function exigerClient(t)
            if ~t.Connected
                error('MATLAB:tcpserver:notConnected', ...
                      'A client must be connected to the TCP/IP server before you can write to it.');
            end
        end
    end
end
