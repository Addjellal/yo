function ports = serialportlist(lesquels)
%SERIALPORTLIST Noms des ports série de la machine.
%   PORTS = SERIALPORTLIST rend un tableau de chaînes, un nom par port ;
%   vide s'il n'y en a pas. SERIALPORTLIST("available") ne garde que ceux
%   qu'on peut ouvrir maintenant ; SERIALPORTLIST("all") les rend tous.
%
%   Exemple :
%      ports = serialportlist;
%      isstring(ports)                 % 1
%
%   Voir aussi SERIALPORT.
    if nargin < 1
        lesquels = 'all';
    end
    lesquels = validatestring(lesquels, {'all', 'available'});
    ports = matlibre_ports_serie(strcmp(lesquels, 'available'));
end
