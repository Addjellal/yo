function n = getArchiveRunLimit()
%SIMULINK.SDI.GETARCHIVERUNLIMIT La limite du nombre de passages archivés.
%   N = SIMULINK.SDI.GETARCHIVERUNLIMIT rend ce que règle
%   SIMULINK.SDI.SETARCHIVERUNLIMIT, -1 si rien ne limite l'archive.
%
%   Exemple :
%      Simulink.sdi.clearPreferences;
%      Simulink.sdi.getArchiveRunLimit          % 20
%
%   Voir aussi SIMULINK.SDI.SETARCHIVERUNLIMIT.
    n = matlibre_sdi_depot('lire', 'limite');
end
