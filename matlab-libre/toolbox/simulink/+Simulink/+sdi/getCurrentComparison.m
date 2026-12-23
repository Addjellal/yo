function r = getCurrentComparison()
%SIMULINK.SDI.GETCURRENTCOMPARISON La dernière comparaison de passages.
%   R = SIMULINK.SDI.GETCURRENTCOMPARISON rend le SIMULINK.SDI.DIFFRUNRESULT
%   de la dernière comparaison faite, par SIMULINK.SDI.COMPARERUNS ou dans
%   la fenêtre de l'inspecteur. R est vide s'il n'y en a pas eu.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      id = Simulink.sdi.createRun('Essai', 'vars', ts);
%      Simulink.sdi.compareRuns(id, id);
%      Simulink.sdi.getCurrentComparison().Count          % 1
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS, SIMULINK.SDI.DIFFRUNRESULT.
    r = matlibre_sdi_depot('lire', 'comparaison');
    if isempty(r)
        r = Simulink.sdi.DiffRunResult.empty;
    end
end
