function setRunNamingRule(regle)
%SIMULINK.SDI.SETRUNNAMINGRULE Règle le nom des passages d'une simulation.
%   SIMULINK.SDI.SETRUNNAMINGRULE(REGLE) donne la règle qui nomme les
%   passages que crée une simulation. REGLE est un texte où <run_index> est
%   le rang du passage, <model_name> le nom du modèle, <time_stamp>
%   l'instant où la simulation a commencé et <sim_mode> son mode. Par
%   défaut, c'est 'Run <run_index>: <model_name>'.
%
%   Exemple :
%      Simulink.sdi.setRunNamingRule('<model_name>, essai <run_index>');
%      Simulink.sdi.getRunNamingRule            % '<model_name>, essai <run_index>'
%      Simulink.sdi.resetRunNamingRule;
%
%   Voir aussi SIMULINK.SDI.GETRUNNAMINGRULE,
%   SIMULINK.SDI.RESETRUNNAMINGRULE.
    if ~(ischar(regle) || (isstring(regle) && isscalar(regle)))
        error('MatLibre:sdi:Valeur', 'The run naming rule must be a character vector or a string.');
    end
    matlibre_sdi_depot('poser', 'regle', char(regle));
end
