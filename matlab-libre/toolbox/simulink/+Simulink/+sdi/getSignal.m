function s = getSignal(id)
%SIMULINK.SDI.GETSIGNAL Le signal d'un identifiant donné.
%   S = SIMULINK.SDI.GETSIGNAL(ID) rend le SIMULINK.SDI.SIGNAL
%   d'identifiant ID, de quelque passage qu'il soit.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      [idPassage, ~, id] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      Simulink.sdi.getSignal(id).Name          % 'a'
%      Simulink.sdi.deleteRun(idPassage);
%
%   Voir aussi SIMULINK.SDI.SIGNAL, SIMULINK.SDI.RUN.
    s = [];
    if isnumeric(id) && isscalar(id)
        s = matlibre_sdi_depot('signal', id);
    end
    if isempty(s)
        error('MatLibre:sdi:Signal', ...
              'No signal with this ID exists in the Simulation Data Inspector.');
    end
end
