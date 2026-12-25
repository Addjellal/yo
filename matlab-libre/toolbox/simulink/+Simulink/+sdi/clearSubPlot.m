function clearSubPlot(r, c)
%SIMULINK.SDI.CLEARSUBPLOT Efface les tracés d'une case de l'inspecteur.
%   SIMULINK.SDI.CLEARSUBPLOT(R,C) efface les signaux tracés dans la case
%   de la ligne R et de la colonne C. Les données restent.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      [idPassage, ~, id] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      s = Simulink.sdi.getSignal(id);
%      plotOnSubPlot(s, 1, 1, true);
%      Simulink.sdi.clearSubPlot(1, 1);
%      s.Checked                                % false
%      Simulink.sdi.deleteRun(idPassage);
%
%   Voir aussi SIMULINK.SDI.CLEARALLSUBPLOTS, SIMULINK.SDI.SETSUBPLOTLAYOUT.
    place = matlibre_sdi_case(r, c);
    for p = matlibre_sdi_depot('passages')
        for s = matlibre_sdi_arbre(p{1}.matlibre_signaux)
            if s{1}.Checked
                plotOnSubPlot(s{1}, place(1), place(2), false);
            end
        end
    end
end
