function r = getCurrentSimulationRun(modele)
%SIMULINK.SDI.GETCURRENTSIMULATIONRUN Le passage de la dernière simulation.
%   R = SIMULINK.SDI.GETCURRENTSIMULATIONRUN(MODELE) rend le passage de la
%   simulation la plus récente du modèle MODELE, en cours ou finie. R est
%   vide si ce passage a été effacé, ou si le modèle n'a rien journalisé.
%
%   Exemple :
%      isempty(Simulink.sdi.getCurrentSimulationRun('jamaisSimule'))   % true
%
%   Voir aussi SIMULINK.SDI.RUN, SIMULINK.SDI.GETRUN, SIM.
    r = matlibre_sdi_depot('passage', matlibre_sdi_depot('simulation', modele));
    if isempty(r)
        r = Simulink.sdi.Run.empty;
    end
end
