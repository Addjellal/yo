function tf = getAutoArchiveMode()
%SIMULINK.SDI.GETAUTOARCHIVEMODE Vrai si les passages s'archivent seuls.
%   TF = SIMULINK.SDI.GETAUTOARCHIVEMODE rend ce que règle
%   SIMULINK.SDI.SETAUTOARCHIVEMODE.
%
%   Exemple :
%      Simulink.sdi.clearPreferences;
%      Simulink.sdi.getAutoArchiveMode          % true
%
%   Voir aussi SIMULINK.SDI.SETAUTOARCHIVEMODE.
    tf = matlibre_sdi_depot('lire', 'archiver');
end
