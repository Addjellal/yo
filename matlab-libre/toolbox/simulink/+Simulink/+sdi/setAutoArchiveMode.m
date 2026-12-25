function setAutoArchiveMode(tf)
%SIMULINK.SDI.SETAUTOARCHIVEMODE Archive, ou non, les passages précédents.
%   SIMULINK.SDI.SETAUTOARCHIVEMODE(TF) dit si, quand une simulation
%   commence, le passage précédent va dans l'archive : le nouveau prend
%   alors ses tracés. C'est vrai par défaut. À faux, les passages restent
%   côte à côte, chacun avec les siens.
%
%   Exemple :
%      Simulink.sdi.setAutoArchiveMode(false);
%      Simulink.sdi.getAutoArchiveMode          % false
%      Simulink.sdi.setAutoArchiveMode(true);
%
%   Voir aussi SIMULINK.SDI.GETAUTOARCHIVEMODE,
%   SIMULINK.SDI.SETARCHIVERUNLIMIT.
    if ~((islogical(tf) || isnumeric(tf)) && isscalar(tf))
        error('MatLibre:sdi:Valeur', 'The automatic archive mode must be true or false.');
    end
    matlibre_sdi_depot('poser', 'archiver', logical(tf));
end
