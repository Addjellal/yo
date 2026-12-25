function clearAllSubPlots()
%SIMULINK.SDI.CLEARALLSUBPLOTS Efface tous les tracés de l'inspecteur.
%   SIMULINK.SDI.CLEARALLSUBPLOTS efface les signaux tracés dans toutes les
%   cases, même celles que la grille ne montre pas. Les données restent :
%   SIMULINK.SDI.CLEAR les efface.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      [idPassage, ~, id] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      s = Simulink.sdi.getSignal(id);
%      s.Checked = true;
%      Simulink.sdi.clearAllSubPlots;
%      s.Checked                                % false
%      Simulink.sdi.deleteRun(idPassage);
%
%   Voir aussi SIMULINK.SDI.CLEARSUBPLOT, SIMULINK.SDI.CLEAR.
    for p = matlibre_sdi_depot('passages')
        for s = matlibre_sdi_arbre(p{1}.matlibre_signaux)
            if s{1}.Checked
                s{1}.Checked = false;
            end
        end
    end
end
