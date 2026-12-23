function [id, rang, ids] = copyRun(source)
%SIMULINK.SDI.COPYRUN Copie un passage de l'inspecteur.
%   ID = SIMULINK.SDI.COPYRUN(SOURCE) crée une copie du passage
%   d'identifiant SOURCE, avec ses signaux et ce qu'on sait d'eux, et rend
%   son identifiant. Changer la copie ne change pas l'original.
%   [ID,RANG,IDS] = SIMULINK.SDI.COPYRUN(SOURCE) rend aussi son rang et les
%   identifiants de ses signaux. La copie n'est pas tracée.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      id = Simulink.sdi.createRun('Essai', 'vars', ts);
%      copie = Simulink.sdi.copyRun(id);
%      Simulink.sdi.deleteRun(id);
%      Simulink.sdi.getRun(copie).SignalCount   % 1
%      Simulink.sdi.deleteRun(copie);
%
%   Voir aussi SIMULINK.SDI.DELETERUN, SIMULINK.SDI.DELETESIGNAL.
    copie = matlibre_copier(Simulink.sdi.getRun(source), matlibre_sdi_depot('numero'));
    [rang, numero] = matlibre_sdi_depot('ajouter', copie);
    copie.matlibre_poser('RunIndex', numero);
    id = copie.ID;
    ids = getAllSignalIDs(copie);
end
