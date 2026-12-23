function resetRunNamingRule()
%SIMULINK.SDI.RESETRUNNAMINGRULE Remet la règle de nom des passages.
%   SIMULINK.SDI.RESETRUNNAMINGRULE remet la règle par défaut,
%   'Run <run_index>: <model_name>'.
%
%   Exemple :
%      Simulink.sdi.resetRunNamingRule;
%      Simulink.sdi.getRunNamingRule            % 'Run <run_index>: <model_name>'
%
%   Voir aussi SIMULINK.SDI.SETRUNNAMINGRULE.
    matlibre_sdi_depot('poser', 'regle', 'Run <run_index>: <model_name>');
end
