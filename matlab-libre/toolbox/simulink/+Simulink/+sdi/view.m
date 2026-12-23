function view(volet)
%SIMULINK.SDI.VIEW Ouvre le Simulation Data Inspector.
%   SIMULINK.SDI.VIEW ouvre la fenêtre de l'inspecteur, qui liste les
%   passages et leurs signaux, trace ceux qu'on coche et compare deux
%   passages. SIMULINK.SDI.VIEW(Simulink.sdi.GUITabType.CompareRuns) l'ouvre
%   sur le volet Comparer, et InspectSignals, le défaut, sur Inspecter.
%
%   La fenêtre est celle du bureau. En console, SIMULINK.SDI.VIEW écrit la
%   liste des passages et de leurs signaux ; une étoile marque un signal
%   tracé.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      id = Simulink.sdi.createRun('Essai', 'vars', ts);
%      Simulink.sdi.view
%      Simulink.sdi.close
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.CLOSE, SIMULINK.SDI.RUN, SIMULINK.SDI.SIGNAL,
%   SIMULINK.SDI.SETSUBPLOTLAYOUT, SIMULINK.SDI.COMPARERUNS.
    onglet = 1;
    if nargin > 0
        if ~isa(volet, 'Simulink.sdi.GUITabType')
            error('MatLibre:sdi:Valeur', ...
                  'The pane must be a Simulink.sdi.GUITabType value.');
        end
        if volet == Simulink.sdi.GUITabType.CompareRuns
            onglet = 2;
        end
    end
    if matlibre_inspecteur('ouvrir', onglet)
        return
    end
    passages = matlibre_sdi_depot('passages');
    fprintf('Inspecteur de données : %d passage(s)\n', numel(passages));
    for p = passages
        titre = p{1}.Name;
        if p{1}.matlibre_archive
            titre = [titre, ' (archive)']; %#ok<AGROW>
        end
        fprintf('  %d  %s\n', p{1}.ID, titre);
        for s = matlibre_sdi_arbre(p{1}.matlibre_signaux, true)
            marque = ' ';
            if s{1}.Checked
                marque = '*';
            end
            fprintf('    %s %d  %s\n', marque, s{1}.ID, s{1}.Name);
        end
    end
end
