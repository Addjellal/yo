classdef matlibre_liaison < handle
%MATLIBRE_LIAISON Ce que TCPCLIENT, TCPSERVER et SERIALPORT ont en commun.
%   Classe interne : lire et écrire des nombres, des lignes et du texte
%   sur une liaison d'octets, la fin de ligne et les rappels.
%
%   Voir aussi TCPCLIENT, TCPSERVER, SERIALPORT.
    properties
        Timeout = 10
        ByteOrder = "little-endian"
        Tag = ""
        UserData = []
        ErrorOccurredFcn = []
    end
    properties (SetAccess = protected)
        Terminator = "LF"
        BytesAvailableFcnMode = "off"
        BytesAvailableFcnCount = 64
        NumBytesWritten = 0
    end
    properties (Dependent, SetAccess = protected)
        BytesAvailableFcn
        NumBytesAvailable
    end
    properties (Hidden, Access = protected)
        numero = 0
        jeton = []
    end
    methods
        function n = get.NumBytesAvailable(t)
            n = matlibre_liaison_etat(t.numero);
        end

        function f = get.BytesAvailableFcn(t)
            f = matlibre_liaison_rappel(t, t.numero, 'BytesAvailableFcn');
        end

        function set.Timeout(t, v)
            if ~(isnumeric(v) && isscalar(v) && isreal(v) && v > 0)
                error('MATLAB:validators:mustBePositive', ...
                      'Error setting property ''Timeout'' of class ''%s''. Value must be positive.', ...
                      class(t));
            end
            t.Timeout = double(v);
        end

        function set.ByteOrder(t, v)
            t.ByteOrder = string(validatestring(v, {'little-endian', 'big-endian'}));
        end

        function set.Tag(t, v)
            t.Tag = string(v);
        end

        function data = read(t, count, datatype)
        %READ Lit des valeurs.
            if nargin < 2
                data = matlibre_liaison_lire(t.numero, Inf, 0, 1);
                t.verifierLu(1, numel(data));
                data = reshape(data, 1, []);
                return
            end
            if ~(isnumeric(count) && isscalar(count) && count >= 1 && count == fix(count))
                error('MATLAB:read:invalidCount', 'COUNT must be a positive integer.');
            end
            if nargin < 3
                datatype = "uint8";
            end
            [datatype, taille] = typeDe(datatype);
            count = double(count);
            octets = matlibre_liaison_lire(t.numero, count * taille, t.Timeout, taille);
            t.verifierLu(count, numel(octets) / taille);
            data = t.enValeurs(reshape(octets, 1, []), datatype, taille);
        end

        function write(t, data, datatype)
        %WRITE Écrit des valeurs.
            if nargin < 3
                datatype = t.typeParDefaut(data);
            end
            [datatype, taille] = typeDe(datatype);
            if isstring(data)
                if ~isscalar(data)
                    error('MATLAB:write:invalidData', 'DATA must be a numeric array, a character vector or a string scalar.');
                end
                data = char(data);
            elseif ~(isnumeric(data) || ischar(data) || islogical(data)) || ~isreal(data)
                error('MATLAB:write:invalidData', 'DATA must be a numeric array, a character vector or a string scalar.');
            end
            data = reshape(data, 1, []);
            if strcmp(datatype, 'char') || strcmp(datatype, 'string')
                octets = uint8(data);
            else
                octets = typecast(cast(data, datatype), 'uint8');
                octets = t.ordonner(octets, taille);
            end
            t.envoyer(octets);
        end

        function data = readline(t)
        %READLINE Lit une ligne de texte, sans sa fin de ligne.
            [octets, trouve] = matlibre_liaison_ligne(t.numero, finDeLigne(t.Terminator, 1), t.Timeout);
            if ~trouve
                warning('MatLibre:liaison:readline', '''%s'' unable to read any data.', class(t));
                data = [];
                return
            end
            data = string(char(reshape(octets, 1, [])));
        end

        function writeline(t, data)
        %WRITELINE Écrit une ligne de texte, suivie de sa fin de ligne.
            if ~(ischar(data) || (isstring(data) && isscalar(data)))
                error('MATLAB:writeline:invalidData', 'DATA must be a character vector or a string scalar.');
            end
            t.envoyer([uint8(reshape(char(data), 1, [])), finDeLigne(t.Terminator, 2)]);
        end

        function data = writeread(t, commande)
        %WRITEREAD Écrit une ligne et lit la réponse.
            writeline(t, commande);
            data = readline(t);
        end

        function configureTerminator(t, lecture, ecriture)
        %CONFIGURETERMINATOR Choisit la fin de ligne.
            narginchk(2, 3);
            lecture = finValide(lecture);
            if nargin < 3
                t.Terminator = lecture;
            else
                t.Terminator = {lecture, finValide(ecriture)};
            end
            t.suivre();
        end

        function configureCallback(t, mode, varargin)
        %CONFIGURECALLBACK Choisit quand appeler une fonction à l'arrivée d'octets.
            narginchk(2, 4);
            mode = validatestring(mode, {'off', 'byte', 'terminator'});
            switch mode
                case 'off'
                    narginchk(2, 2);
                case 'terminator'
                    narginchk(3, 3);
                    rappel = fonctionValide(varargin{1});
                case 'byte'
                    narginchk(4, 4);
                    n = varargin{1};
                    if ~(isnumeric(n) && isscalar(n) && n >= 1 && n == fix(n))
                        error('MATLAB:configureCallback:invalidCount', 'COUNT must be a positive integer.');
                    end
                    rappel = fonctionValide(varargin{2});
                    t.BytesAvailableFcnCount = double(n);
            end
            if ~strcmp(mode, 'off')
                matlibre_liaison_rappel(t, t.numero, 'BytesAvailableFcn', rappel);
            end
            t.BytesAvailableFcnMode = string(mode);
            t.suivre();
        end

        function flush(t, tampon)
        %FLUSH Oublie les octets en attente.
            if nargin < 2
                tampon = 'both';
            else
                tampon = validatestring(tampon, {'input', 'output'});
            end
            matlibre_liaison_vider(t.numero, tampon);
        end

        function delete(t)
            if t.numero > 0
                matlibre_liaison_fermer(t.numero);
                t.jeton = [];
            end
        end
    end
    methods (Access = protected)
        function regler(t, reglages, permis)
        % Les réglages donnés à la création, sous forme nom et valeur.
            if mod(numel(reglages), 2) ~= 0
                error('MATLAB:class:InvalidArgument', 'Name-value arguments must come in pairs.');
            end
            for k = 1:2:numel(reglages)
                nom = validatestring(reglages{k}, permis);
                t.poser(nom, reglages{k + 1});
            end
        end

        function poser(t, nom, v)
            t.(nom) = v;
        end

        function suivre(t)
            matlibre_liaison_suivre(t, t.numero, char(t.BytesAvailableFcnMode), ...
                t.BytesAvailableFcnCount, t.octetsDeFin(), false);
        end

        function octets = octetsDeFin(t)
            octets = finDeLigne(t.Terminator, 1);
        end

        function type = typeParDefaut(~, ~)
            type = 'uint8';
        end

        function data = enValeurs(t, octets, datatype, taille)
        % Des nombres en double, comme les rendent serialport et tcpserver.
            switch datatype
                case 'char'
                    data = char(octets);
                case 'string'
                    data = string(char(octets));
                otherwise
                    data = double(typecast(t.ordonner(octets, taille), datatype));
            end
        end

        function octets = ordonner(t, octets, taille)
        % L'ordre des octets de la liaison et celui de la machine.
            un = typecast(uint16(1), 'uint8');
            if taille > 1 && (t.ByteOrder == "big-endian") == (un(1) == 1)
                octets = reshape(flipud(reshape(octets, taille, [])), 1, []);
            end
        end

        function envoyer(t, octets)
            n = matlibre_liaison_ecrire(t.numero, octets, t.Timeout);
            t.NumBytesWritten = t.NumBytesWritten + n;
            if n < numel(octets)
                [~, ouverte] = matlibre_liaison_etat(t.numero);
                if ouverte
                    error('MATLAB:write:timeout', ...
                          'Unable to write all the data within the Timeout period.');
                end
                error('MATLAB:write:notConnected', ...
                      'Unable to write data: the connection is closed.');
            end
        end

        function verifierLu(t, voulu, lu)
            if lu == 0
                warning('MatLibre:liaison:read', '''%s'' unable to read any data.', class(t));
            elseif lu < voulu
                warning('MatLibre:liaison:read', '''%s'' unable to read all requested data.', class(t));
            end
        end

        function afficher(t, titre, noms)
        % Les propriétés que montre MATLAB, alignées sur NumBytesAvailable.
            fprintf('  %s with properties:\n\n', titre);
            for k = 1:numel(noms)
                v = t.(noms{k});
                if isstring(v)
                    texte = ['"' char(v) '"'];
                elseif ischar(v)
                    texte = ['''' v ''''];
                elseif isempty(v)
                    texte = '[]';
                else
                    texte = sprintf('%.15g', double(v));
                end
                fprintf('%21s: %s\n', noms{k}, texte);
            end
        end
    end
end

function [type, taille] = typeDe(type)
    noms = {'uint8', 'int8', 'uint16', 'int16', 'uint32', 'int32', 'uint64', 'int64', ...
            'single', 'double', 'char', 'string'};
    tailles = [1 1 2 2 4 4 8 8 4 8 1 1];
    type = char(type);
    k = find(strcmpi(type, noms), 1);
    if isempty(k)
        error('MATLAB:liaison:invalidDatatype', 'DATATYPE must be one of: %s.', strjoin(noms, ', '));
    end
    type = noms{k};
    taille = tailles(k);
end

function f = finValide(f)
    if isnumeric(f)
        if ~(isscalar(f) && f >= 0 && f <= 255 && f == fix(f))
            error('MATLAB:configureTerminator:invalidTerminator', ...
                  'TERMINATOR must be "LF", "CR", "CR/LF", or an integer from 0 to 255.');
        end
        f = double(f);
    else
        k = find(strcmpi(char(f), {'LF', 'CR', 'CR/LF'}), 1);
        if isempty(k)
            error('MATLAB:configureTerminator:invalidTerminator', ...
                  'TERMINATOR must be "LF", "CR", "CR/LF", or an integer from 0 to 255.');
        end
        noms = ["LF", "CR", "CR/LF"];
        f = noms(k);
    end
end

function octets = finDeLigne(fin, sens)
% Les octets de la fin de ligne ; SENS : 1 en lecture, 2 en écriture.
    if iscell(fin)
        fin = fin{sens};
    end
    if isnumeric(fin)
        octets = uint8(fin);
    elseif fin == "LF"
        octets = uint8(10);
    elseif fin == "CR"
        octets = uint8(13);
    else
        octets = uint8([13 10]);
    end
end

function f = fonctionValide(f)
    if ~isa(f, 'function_handle')
        error('MATLAB:configureCallback:invalidCallback', 'CALLBACKFCN must be a function handle.');
    end
end
