function ids = getAllRunIDs()
%SIMULINK.SDI.GETALLRUNIDS Les identifiants de tous les passages.
%   IDS = SIMULINK.SDI.GETALLRUNIDS rend, dans une colonne, l'identifiant
%   de chaque passage de l'inspecteur, dans l'ordre de leur création.
%
%   Exemple :
%      id = Simulink.sdi.createRun('Essai');
%      ids = Simulink.sdi.getAllRunIDs;
%      ids(end) == id                           % true
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.GETRUN, SIMULINK.SDI.GETRUNIDBYINDEX.
    passages = matlibre_sdi_depot('passages');
    ids = zeros(numel(passages), 1, 'int32');
    for k = 1:numel(passages)
        ids(k) = passages{k}.ID;
    end
end
