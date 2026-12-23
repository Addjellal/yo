function n = getRunCount()
%SIMULINK.SDI.GETRUNCOUNT Le nombre de passages de l'inspecteur.
%   N = SIMULINK.SDI.GETRUNCOUNT rend le nombre de passages que garde le
%   Simulation Data Inspector, archives comprises.
%
%   Exemple :
%      n = Simulink.sdi.getRunCount;
%      id = Simulink.sdi.createRun('Essai');
%      Simulink.sdi.getRunCount - n             % 1
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.GETRUNIDBYINDEX, SIMULINK.SDI.GETALLRUNIDS.
    n = int32(numel(matlibre_sdi_depot('passages')));
end
