function r = getRun(id)
%SIMULINK.SDI.GETRUN Le passage d'un identifiant donné.
%   R = SIMULINK.SDI.GETRUN(ID) rend le SIMULINK.SDI.RUN d'identifiant ID,
%   celui que rendent SIMULINK.SDI.CREATERUN et SIMULINK.SDI.GETRUNIDBYINDEX.
%
%   Exemple :
%      id = Simulink.sdi.createRun('Essai');
%      Simulink.sdi.getRun(id).Name             % 'Essai'
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.GETALLRUNIDS, SIMULINK.SDI.RUN.
    r = [];
    if isnumeric(id) && isscalar(id)
        r = matlibre_sdi_depot('passage', id);
    end
    if isempty(r)
        error('MatLibre:sdi:Passage', ...
              'No run with this ID exists in the Simulation Data Inspector.');
    end
end
