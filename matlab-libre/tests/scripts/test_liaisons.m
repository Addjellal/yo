% test_liaisons.m — tcpclient, tcpserver, echotcpip, serialportlist et la
% vie des objets « handle » supprimés.
%
% Les deux bouts d'une liaison vivent dans le même programme : le système
% garde les octets entre les deux. Les ports sont tirés au hasard, pour que
% deux batteries lancées ensemble ne se gênent pas.
disp('--- liaisons TCP/IP et serie ---');

% === Serveur d'écho =======================================================
port = lancerEcho();
t = tcpclient('localhost', port);
assert(ischar(t.Address) && strcmp(t.Address, 'localhost') && t.Port == port);
assert(t.Timeout == 10 && t.ConnectTimeout == Inf && t.EnableTransferDelay);
assert(isequal(t.Terminator, "LF") && isequal(t.ByteOrder, "little-endian"));
assert(isequal(t.BytesAvailableFcnMode, "off") && t.BytesAvailableFcnCount == 64);
assert(t.NumBytesAvailable == 0 && t.NumBytesWritten == 0 && t.Connected);
% L'exemple de la page echotcpip.
writeline(t, 'echo this string.');
r = readline(t);
assert(isstring(r) && r == "echo this string.");
assert(t.NumBytesWritten == 18);
% write garde le type des données ; read rend la classe demandée.
write(t, 1:10);
r = read(t, 10, 'double');
assert(isa(r, 'double') && isequal(r, 1:10));
write(t, uint8(1:10));
r = read(t, 10);
assert(isa(r, 'uint8') && isequal(r, uint8(1:10)));
types = {'uint8', 'int8', 'uint16', 'int16', 'uint32', 'int32', 'uint64', 'int64', 'single', 'double'};
for ordre = ["little-endian", "big-endian"]
    t.ByteOrder = ordre;
    for k = 1:numel(types)
        v = cast([1 2 100 7], types{k});
        write(t, v, types{k});
        r = read(t, 4, types{k});
        assert(isa(r, types{k}) && isequal(r, v));
    end
end
% L'octet de poids fort d'abord, sur le fil.
write(t, uint16([1 258]));
assert(isequal(read(t, 4), uint8([0 1 1 2])));
t.ByteOrder = "little-endian";
write(t, uint16([1 258]));
assert(isequal(read(t, 4), uint8([1 0 2 1])));
write(t, "hello world", "string");
r = read(t, 11, "string");
assert(isstring(r) && r == "hello world");
write(t, 'abc');
r = read(t, 3, 'char');
assert(ischar(r) && strcmp(r, 'abc'));
% read(t) : tout ce qui est arrivé.
write(t, uint8([5 6 7]));
attendre(@() t.NumBytesAvailable == 3);
r = read(t);
assert(isa(r, 'uint8') && isequal(r, uint8([5 6 7])));

% === Fins de ligne ========================================================
configureTerminator(t, "CR");
writeline(t, "hello");
writeline(t, "world");
assert(readline(t) == "hello" && readline(t) == "world");
configureTerminator(t, "CR/LF");
write(t, uint8(['a' 10 'b' 13 'c' 13 10]));
assert(isequal(char(readline(t)), ['a' 10 'b' 13 'c']));
configureTerminator(t, "CR", 10);
assert(iscell(t.Terminator) && isequal(t.Terminator{1}, "CR") && t.Terminator{2} == 10);
writeline(t, "x");
write(t, uint8(13));
assert(isequal(char(readline(t)), ['x' 10]));
configureTerminator(t, 0);
write(t, uint8(['zero' 0]));
assert(readline(t) == "zero");
erreurAttendue(@() configureTerminator(t, "XX"), 'MATLAB:configureTerminator:invalidTerminator');
erreurAttendue(@() configureTerminator(t, 256), 'MATLAB:configureTerminator:invalidTerminator');
configureTerminator(t, "LF");

% === Délai dépassé ========================================================
t.Timeout = 0.05;
lastwarn('');
debut = tic;
r = readline(t);
assert(toc(debut) >= 0.05);
assert(isa(r, 'double') && isequal(size(r), [0 0]));
assert(strcmp(lastwarn, '''tcpclient'' unable to read any data.'));
write(t, uint8([1 2 3]));
r = read(t, 5);
assert(isequal(r, uint8([1 2 3])));
assert(strcmp(lastwarn, '''tcpclient'' unable to read all requested data.'));
erreurAttendue(@() poser(t, 'Timeout', -1), 'MATLAB:validators:mustBePositive');
t.Timeout = 10;

% === flush ================================================================
write(t, uint8(1:20));
attendre(@() t.NumBytesAvailable == 20);
flush(t, "output");
assert(t.NumBytesAvailable == 20);
flush(t);
assert(t.NumBytesAvailable == 0);

% === Rappels ==============================================================
% Un par ligne, et un tous les N octets.
recu = containers.Map({'texte'}, {''});
configureCallback(t, "terminator", @(source, ~) noter(recu, readline(source)));
assert(isequal(t.BytesAvailableFcnMode, "terminator"));
writeline(t, "un");
writeline(t, "deux");
attendre(@() strcmp(recu('texte'), 'un;deux;'));
recu('texte') = '';
configureCallback(t, "byte", 3, @(source, evt) noter(recu, sprintf('%d', read(source, 3))));
assert(isequal(t.BytesAvailableFcnMode, "byte") && t.BytesAvailableFcnCount == 3);
write(t, uint8([1 2 3 4 5 6 7]));
attendre(@() strcmp(recu('texte'), '123;456;'));
configureCallback(t, "off");
assert(isequal(t.BytesAvailableFcnMode, "off"));
assert(isequal(read(t, 1), uint8(7)));
% Un rappel en erreur se dit, et le programme continue.
configureCallback(t, "byte", 1, @(source, ~) error('essai:rappel', 'panne %d', read(source, 1)));
write(t, uint8(9));
sortie = evalc('pause(0.3)');
assert(contains(sortie, 'panne 9') && contains(sortie, 'BytesAvailableFcn'));
configureCallback(t, "off");
erreurAttendue(@() configureCallback(t, "byte", 0, @(~, ~) 1), 'MATLAB:configureCallback:invalidCount');
erreurAttendue(@() configureCallback(t, "terminator", 'f'), 'MATLAB:configureCallback:invalidCallback');

% === Affichage ============================================================
attendu = sprintf(['  tcpclient with properties:\n\n' ...
                   '              Address: ''localhost''\n' ...
                   '                 Port: %d\n' ...
                   '                  Tag: ""\n' ...
                   '    NumBytesAvailable: 0\n'], port);
assert(strcmp(evalc('disp(t)'), attendu));

% === Fin de la liaison ====================================================
assert(isvalid(t));
u = t;
delete(t);
assert(~isvalid(t) && ~isvalid(u));
assert(contains(evalc('disp(u)'), 'handle to deleted tcpclient'));
erreurAttendue(@() u.NumBytesAvailable, 'MATLAB:class:InvalidHandle');
delete(u);          % un objet déjà supprimé : rien
clear t u
echotcpip("off");
erreurAttendue(@() tcpclient('localhost', port), 'MATLAB:networklib:tcpclient:cannotCreateObject');
erreurAttendue(@() tcpclient('localhost', 0), 'MATLAB:tcpclient:invalidPort');
erreurAttendue(@() tcpclient('localhost'), 'MATLAB:minrhs');
erreurAttendue(@() echotcpip('on', 70000), 'MATLAB:echotcpip:invalidPort');

% === Serveur ==============================================================
[s, port] = lancerServeur();
assert(isequal(s.ServerAddress, "127.0.0.1") && s.ServerPort == port);
assert(~s.Connected && isequal(s.ClientAddress, "") && isequal(s.ClientPort, []));
erreurAttendue(@() write(s, 1:3), 'MATLAB:tcpserver:notConnected');
erreurAttendue(@() tcpserver('localhost', port), 'MATLAB:networklib:tcpserver:cannotCreateObject');
journal = containers.Map({'texte'}, {''});
s.ConnectionChangedFcn = @(source, ~) noter(journal, sprintf('%d', source.Connected));
c = tcpclient('localhost', port, 'Timeout', 5, 'Tag', "client");
assert(c.Timeout == 5 && isequal(c.Tag, "client"));
attendre(@() strcmp(journal('texte'), '1;'));
assert(s.Connected && isequal(s.ClientAddress, "127.0.0.1") && s.ClientPort > 0);
% Le serveur rend des doubles.
write(c, [4 8 15 16 23 42], 'uint8');
r = read(s, 6);
assert(isa(r, 'double') && isequal(r, [4 8 15 16 23 42]));
write(s, 1:3);              % uint8 si rien n'est dit
assert(isequal(read(c, 3), uint8(1:3)));
writeline(s, "bonjour");
assert(readline(c) == "bonjour");
% Plus que ne contiennent les tampons du système : l'écriture vide
% l'autre bout, qui vit dans le même programme.
gros = uint8(mod(0:3e6 - 1, 251));
write(c, gros);
assert(isequal(read(s, numel(gros)), double(gros)));
clear c
attendre(@() strcmp(journal('texte'), '1;0;'));
assert(~s.Connected && isequal(s.ClientAddress, "") && isempty(s.ClientPort));
% Un autre client peut venir ; il voit partir le serveur.
c = tcpclient('127.0.0.1', port);
attendre(@() s.Connected);
write(s, uint8([1 2]));
clear s
attendre(@() ~c.Connected);
assert(isequal(read(c, 2), uint8([1 2])));      % ce qui était arrivé se lit
erreurAttendue(@() write(c, 1:3), 'MATLAB:write:notConnected');
clear c
% « :: » : toutes les adresses de la machine.
s = lancerServeur('::');
assert(isequal(s.ServerAddress, "::"));
c = tcpclient('127.0.0.1', s.ServerPort);
attendre(@() s.Connected);
assert(isequal(s.ClientAddress, "127.0.0.1"));
clear c s

% === Port série ===========================================================
ports = serialportlist;
assert(isstring(ports) && (isempty(ports) || isrow(ports)));
assert(numel(serialportlist("available")) <= numel(ports));
erreurAttendue(@() serialport('/dev/aucun_port_ici', 9600), 'MATLAB:serialport:serialport:ConnectionFailed');
erreurAttendue(@() serialport('/dev/aucun_port_ici', -1), 'MATLAB:serialport:invalidBaudRate');
erreurAttendue(@() serialport('/dev/aucun_port_ici', 9600, 'DataBits', 9), 'MATLAB:serialport:invalidDataBits');
% Un port qui ne s'est pas ouvert ne se retient pas.
erreurAttendue(@() serialport(), 'MATLAB:serialport:noPreviousSettings');

% === isvalid et delete des objets « handle » ==============================
l = event.listener.empty;
assert(isempty(isvalid(l)));
f = figure('Visible', 'off');
h = plot(1:3);
assert(isvalid(h) && isvalid(f));
delete(h);
assert(~isvalid(h));
close(f);
erreurAttendue(@() isvalid(3), 'MATLAB:UndefinedFunction');

% === computer =============================================================
[nom, taille, ordre] = computer;
assert(ischar(nom) && taille == 2^48 - 1);
un = typecast(uint16(1), 'uint8');
assert(ordre == 'L' && un(1) == 1 || ordre == 'B' && un(1) == 0);
assert(any(strcmp(computer('arch'), {'win64', 'glnxa64', 'maca64', 'maci64'})));

% === Ce qu'une relecture a trouve ==========================================
% Les reglages que seule la creation accepte.
port = lancerEcho();
t = tcpclient('localhost', port, 'ConnectTimeout', 5, 'EnableTransferDelay', false, 'Timeout', 3);
assert(t.ConnectTimeout == 5 && ~t.EnableTransferDelay && t.Timeout == 3);
erreurAttendue(@() tcpclient('localhost', port, 'ConnectTimeout', -1), ...
               'MATLAB:tcpclient:invalidConnectTimeout');
erreurAttendue(@() poser(t, 'ConnectTimeout', 7), 'MATLAB:class:SetProhibited');
clear t
echotcpip("off");
% Une valeur arrivee a moitie reste pour la lecture suivante.
[s, port] = lancerServeur();
c = tcpclient('localhost', port, 'Timeout', 0.2);
attendre(@() s.Connected);
octets = typecast(uint32([1 2 3]), 'uint8');
write(s, octets(1:7));
attendre(@() c.NumBytesAvailable == 7);
warning('off', 'MatLibre:liaison:read');
assert(isequal(read(c, 2, 'uint32'), uint32(1)) && c.NumBytesAvailable == 3);
warning('on', 'MatLibre:liaison:read');
write(s, octets(8:12));
attendre(@() c.NumBytesAvailable == 8);
assert(isequal(read(c, 2, 'uint32'), uint32([2 3])));
% « clear » ferme aussi une liaison dont le rappel nomme l'objet.
compte = containers.Map('texte', '');
configureCallback(c, 'terminator', @(~, ~) noter(compte, readline(c)));
f = c.BytesAvailableFcn;
assert(isa(f, 'function_handle') && contains(func2str(f), 'readline(c)'));
clear f
writeline(s, 'un');
attendre(@() strcmp(compte('texte'), 'un;'));
clear c
attendre(@() ~s.Connected);
s.ConnectionChangedFcn = @(~, ~) noter(compte, s.ServerPort);
clear s
s = tcpserver('localhost', port);
% Un rappel qui supprime l'objet est le dernier.
c = tcpclient('localhost', port);
compte('texte') = '';
configureCallback(c, 'terminator', @(src, ~) lireEtFermer(src, compte));
attendre(@() s.Connected);
write(s, sprintf('quit\na\nb\n'), 'char');
attendre(@() ~isempty(compte('texte')));
pause(0.05);
assert(strcmp(compte('texte'), 'quit;') && ~isvalid(c));
attendre(@() ~s.Connected);
clear c
% Un appareil qui parle plus vite que son rappel ne travaille ne retient pas
% PAUSE : le rappel en redemande une a chaque fois.
c = tcpclient('localhost', port);
attendre(@() s.Connected);
compte('texte') = '';
configureCallback(c, 'terminator', @(src, ~) bavarder(src, s, compte));
writeline(s, 'x');
debut = tic;
pause(0.3);
assert(toc(debut) < 5);
drawnow
configureCallback(c, 'off');
assert(numel(compte('texte')) > 4);
% Chaque rappel a lu une ligne « x » et en a fait envoyer deux : on attend
% celles qui sont encore en route avant de les jeter.
lues = numel(compte('texte')) / 2;
attendre(@() c.NumBytesAvailable == 2 * (lues + 1));
% L'attente d'un travailleur n'appelle pas les rappels du programme.
flush(c, 'input');
compte('texte') = '';
configureCallback(c, 'terminator', @(src, ~) noter(compte, readline(src)));
writeline(s, 'seul');
attente = parfeval(@() pause(0.2), 0);
wait(attente);
assert(isempty(compte('texte')));
attendre(@() strcmp(compte('texte'), 'seul;'));
clear c s attente

disp('ok');

function port = lancerEcho()
    for essai = 1:50
        port = randi([20000 60000]);
        try
            echotcpip("on", port);
            return
        catch e
            if ~strcmp(e.identifier, 'MATLAB:echotcpip:portInUse')
                rethrow(e);
            end
        end
    end
    error('aucun port libre');
end

function [s, port] = lancerServeur(adresse)
    if nargin < 1
        adresse = 'localhost';
    end
    for essai = 1:50
        port = randi([20000 60000]);
        try
            s = tcpserver(adresse, port);
            return
        catch e
            if ~strcmp(e.identifier, 'MATLAB:networklib:tcpserver:cannotCreateObject')
                rethrow(e);
            end
        end
    end
    error('aucun port libre');
end

function attendre(condition)
% Le système a besoin d'un instant ; dix secondes sont une panne.
    debut = tic;
    while ~condition()
        assert(toc(debut) < 10, 'condition jamais remplie : %s', func2str(condition));
        pause(0.01);
    end
end

function noter(carte, texte)
    carte('texte') = [carte('texte') char(texte) ';'];
end

function poser(objet, nom, valeur)
    objet.(nom) = valeur;
end

function erreurAttendue(f, identifiant)
    try
        f();
    catch e
        assert(strcmp(e.identifier, identifiant), 'erreur %s au lieu de %s : %s', ...
               e.identifier, identifiant, e.message);
        return
    end
    error('aucune erreur, %s attendue', identifiant);
end

function lireEtFermer(src, compte)
    ligne = readline(src);
    noter(compte, ligne);
    if ligne == "quit"
        delete(src);
    end
end

function bavarder(src, serveur, compte)
    noter(compte, readline(src));
    writeline(serveur, 'x');
    writeline(serveur, 'x');
end
