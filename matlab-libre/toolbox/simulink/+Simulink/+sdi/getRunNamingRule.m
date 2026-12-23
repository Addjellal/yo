function regle = getRunNamingRule()
%SIMULINK.SDI.GETRUNNAMINGRULE La règle qui nomme les passages.
%   REGLE = SIMULINK.SDI.GETRUNNAMINGRULE rend la règle qui nomme les
%   passages d'une simulation, telle que SIMULINK.SDI.SETRUNNAMINGRULE la
%   prend.
%
%   Exemple :
%      Simulink.sdi.resetRunNamingRule;
%      Simulink.sdi.getRunNamingRule            % 'Run <run_index>: <model_name>'
%
%   Voir aussi SIMULINK.SDI.SETRUNNAMINGRULE.
    regle = matlibre_sdi_depot('lire', 'regle');
end
