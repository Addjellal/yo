function setArchiveRunLimit(n)
%SIMULINK.SDI.SETARCHIVERUNLIMIT Limite le nombre de passages archivés.
%   SIMULINK.SDI.SETARCHIVERUNLIMIT(N) garde au plus N passages dans
%   l'archive, et efface les plus anciens au-delà. N vaut 20 par défaut ;
%   -1 ne limite rien, 0 ne garde que le passage en cours.
%
%   Exemple :
%      Simulink.sdi.setArchiveRunLimit(5);
%      Simulink.sdi.getArchiveRunLimit          % 5
%      Simulink.sdi.setArchiveRunLimit(20);
%
%   Voir aussi SIMULINK.SDI.GETARCHIVERUNLIMIT,
%   SIMULINK.SDI.SETAUTOARCHIVEMODE.
    if ~(isnumeric(n) && isscalar(n) && n == round(n) && n >= -1)
        error('MatLibre:sdi:Valeur', ...
              'The archive limit must be -1 (no limit) or a nonnegative integer.');
    end
    matlibre_sdi_depot('poser', 'limite', double(n));
    matlibre_sdi_archiver('limiter');
end
