function clearPreferences()
%SIMULINK.SDI.CLEARPREFERENCES Remet les préférences de l'inspecteur.
%   SIMULINK.SDI.CLEARPREFERENCES remet à leur défaut la règle de nom des
%   passages, l'archivage et sa limite, la grille des tracés et les
%   curseurs. Les données restent : SIMULINK.SDI.CLEAR les efface.
%
%   Exemple :
%      Simulink.sdi.setArchiveRunLimit(3);
%      Simulink.sdi.clearPreferences;
%      Simulink.sdi.getArchiveRunLimit          % 20
%
%   Voir aussi SIMULINK.SDI.CLEAR, SIMULINK.SDI.RESETRUNNAMINGRULE.
    matlibre_sdi_depot('defauts');
end
