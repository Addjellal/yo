classdef serialport < matlibre_liaison
%SERIALPORT Liaison avec un appareil par un port série.
%   S = SERIALPORT(PORT,BAUDS) ouvre le port série PORT — 'COM3' sous
%   Windows, '/dev/ttyUSB0' sous Linux, '/dev/cu.usbserial-1' sous macOS ;
%   SERIALPORTLIST donne leurs noms — à la vitesse BAUDS. Si le port
%   n'existe pas ou sert déjà, il lève une erreur. SERIALPORT(...,Nom,Valeur)
%   règle aussi :
%
%      Parity        "none" (défaut), "even" ou "odd"
%      DataBits      8 (défaut), 7, 6 ou 5
%      StopBits      1 (défaut), 1.5 ou 2
%      FlowControl   "none" (défaut), "hardware" ou "software"
%      ByteOrder     "little-endian" (défaut) ou "big-endian"
%      Timeout       10 s, pour lire et écrire
%
%   SERIALPORT sans argument rouvre le dernier port, réglé de même.
%
%   Ces propriétés, et BaudRate, se changent ensuite sur l'objet ouvert.
%
%   READ(S,N,TYPE) attend N valeurs et rend des doubles, ou du texte pour
%   'char' et 'string' ; WRITE(S,DATA,TYPE) écrit. WRITELINE et READLINE
%   échangent des lignes ; CONFIGURETERMINATOR, CONFIGURECALLBACK et FLUSH
%   vont comme pour TCPCLIENT. GETPINSTATUS lit les broches, SETRTS et
%   SETDTR en commandent deux, SERIALBREAK envoie une coupure.
%
%   Le port se libère avec l'objet : CLEAR S, ou DELETE(S).
%
%   Exemple :
%      ports = serialportlist("available");
%      if ~isempty(ports)
%          s = serialport(ports(1), 9600, 'Timeout', 1);
%          clear s
%      end
%
%   Voir aussi SERIALPORTLIST, TCPCLIENT, VISADEV.
    properties
        BaudRate = 9600
        Parity = "none"
        DataBits = 8
        StopBits = 1
        FlowControl = "none"
    end
    properties (SetAccess = private)
        Port = ""
    end
    methods
        function s = serialport(port, bauds, varargin)
            if nargin == 0
                r = derniersReglages();
                if isempty(r)
                    error('MATLAB:serialport:noPreviousSettings', ...
                          'There are no previous serialport settings to use. Specify PORT and BAUDRATE.');
                end
                port = r.Port;
                bauds = r.BaudRate;
                varargin = {'Parity', r.Parity, 'DataBits', r.DataBits, 'StopBits', r.StopBits, ...
                            'FlowControl', r.FlowControl, 'ByteOrder', r.ByteOrder, ...
                            'Timeout', r.Timeout};
                s.Terminator = r.Terminator;
            elseif nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            if ~(ischar(port) || (isstring(port) && isscalar(port)))
                error('MATLAB:serialport:invalidPort', ...
                      'PORT must be a character vector or a string scalar.');
            end
            s.Port = string(port);
            s.BaudRate = bauds;
            s.regler(varargin, {'Parity', 'DataBits', 'StopBits', 'FlowControl', ...
                                'ByteOrder', 'Timeout', 'Tag', 'UserData'});
            [s.numero, s.jeton] = matlibre_serie_ouvrir(char(s.Port), s.BaudRate, ...
                char(s.Parity), s.DataBits, s.StopBits, char(s.FlowControl));
            s.retenir();
        end

        function delete(s)
            if s.numero > 0   % un port qui ne s'est pas ouvert ne se retient pas
                s.retenir();
            end
            delete@matlibre_liaison(s);
        end

        function configureTerminator(s, varargin)
        %CONFIGURETERMINATOR Choisit la fin de ligne.
            configureTerminator@matlibre_liaison(s, varargin{:});
            s.retenir();
        end

        function set.BaudRate(s, v)
            if ~(isnumeric(v) && isscalar(v) && v > 0 && v == fix(v))
                error('MATLAB:serialport:invalidBaudRate', 'BaudRate must be a positive integer.');
            end
            s.BaudRate = double(v);
            s.appliquer();
        end

        function set.Parity(s, v)
            s.Parity = string(validatestring(v, {'none', 'even', 'odd'}));
            s.appliquer();
        end

        function set.DataBits(s, v)
            if ~(isnumeric(v) && isscalar(v) && any(v == 5:8))
                error('MATLAB:serialport:invalidDataBits', 'DataBits must be 5, 6, 7, or 8.');
            end
            s.DataBits = double(v);
            s.appliquer();
        end

        function set.StopBits(s, v)
            if ~(isnumeric(v) && isscalar(v) && any(v == [1 1.5 2]))
                error('MATLAB:serialport:invalidStopBits', 'StopBits must be 1, 1.5, or 2.');
            end
            s.StopBits = double(v);
            s.appliquer();
        end

        function set.FlowControl(s, v)
            s.FlowControl = string(validatestring(v, {'none', 'hardware', 'software'}));
            s.appliquer();
        end

        function data = read(s, count, datatype)
        %READ Lit COUNT valeurs du type DATATYPE.
            if nargin < 3
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            data = read@matlibre_liaison(s, count, datatype);
        end

        function write(s, data, datatype)
        %WRITE Écrit des valeurs du type DATATYPE.
            if nargin < 3
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            write@matlibre_liaison(s, data, datatype);
        end

        function etat = getpinstatus(s)
        %GETPINSTATUS Lit l'état des broches.
            b = matlibre_serie_broches(s.numero) ~= 0;
            etat = struct('ClearToSend', b(1), 'DataSetReady', b(2), ...
                          'CarrierDetect', b(3), 'RingIndicator', b(4));
        end

        function setRTS(s, etat)
        %SETRTS Commande la broche RTS.
            if nargin < 2
                etat = true;
            end
            matlibre_serie_broches(s.numero, 'rts', double(logical(etat)));
        end

        function setDTR(s, etat)
        %SETDTR Commande la broche DTR.
            if nargin < 2
                etat = true;
            end
            matlibre_serie_broches(s.numero, 'dtr', double(logical(etat)));
        end

        function serialbreak(s, duree)
        %SERIALBREAK Envoie une coupure, de DUREE millisecondes.
            if nargin < 2
                error('MATLAB:minrhs', 'Not enough input arguments.');
            end
            matlibre_serie_broches(s.numero, 'break', double(duree));
        end

        function disp(s)
            s.afficher('Serialport', {'Port', 'BaudRate', 'Tag', 'NumBytesAvailable'});
        end
    end
    methods (Access = private)
        function appliquer(s)
            if s.numero > 0
                matlibre_serie_regler(s.numero, s.BaudRate, char(s.Parity), s.DataBits, ...
                                      s.StopBits, char(s.FlowControl));
                s.retenir();
            end
        end

        function retenir(s)
        % Ce que SERIALPORT sans argument reprendra.
            derniersReglages(struct('Port', s.Port, 'BaudRate', s.BaudRate, ...
                'Parity', s.Parity, 'DataBits', s.DataBits, 'StopBits', s.StopBits, ...
                'FlowControl', s.FlowControl, 'ByteOrder', s.ByteOrder, ...
                'Timeout', s.Timeout, 'Terminator', {s.Terminator}));
        end
    end
end

function r = derniersReglages(nouveaux)
    persistent reglages
    if nargin > 0
        reglages = nouveaux;
    end
    r = reglages;
end
