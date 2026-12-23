function deleteRun(id)
%SIMULINK.SDI.DELETERUN Efface un passage de l'inspecteur.
%   SIMULINK.SDI.DELETERUN(ID) efface le passage d'identifiant ID et ses
%   signaux. Le rang des passages suivants diminue de un ; leurs
%   identifiants ne changent pas.
%
%   Exemple :
%      n = Simulink.sdi.getRunCount;
%      id = Simulink.sdi.createRun('Essai');
%      Simulink.sdi.deleteRun(id);
%      Simulink.sdi.getRunCount == n            % true
%
%   Voir aussi SIMULINK.SDI.CLEAR, SIMULINK.SDI.DELETESIGNAL,
%   SIMULINK.SDI.SETARCHIVERUNLIMIT.
    passage = Simulink.sdi.getRun(id);
    matlibre_sdi_depot('retirer', passage.ID);
end
