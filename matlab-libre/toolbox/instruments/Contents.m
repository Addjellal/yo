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
