function setSubPlotLayout(r, c, varargin)
%SIMULINK.SDI.SETSUBPLOTLAYOUT Règle la grille des tracés de l'inspecteur.
%   SIMULINK.SDI.SETSUBPLOTLAYOUT(R,C) partage le volet Inspecter en R
%   lignes et C colonnes de tracés, de 1 à 8 chacune. PLOTONSUBPLOT y trace
%   un signal. L'inspecteur de MatLibre n'a qu'un onglet de tracés :
%   l'option TabIndex n'admet que 1.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      [idPassage, ~, id] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      Simulink.sdi.setSubPlotLayout(2, 1);
%      s = Simulink.sdi.getSignal(id);
%      plotOnSubPlot(s, 2, 1, true);
%      s.Checked                                % true
%      Simulink.sdi.deleteRun(idPassage);
%      Simulink.sdi.setSubPlotLayout(1, 1);
%
%   Voir aussi SIMULINK.SDI.CLEARSUBPLOT, SIMULINK.SDI.CLEARALLSUBPLOTS,
%   SIMULINK.SDI.SIGNAL.
    o = matlibre_sdi_options(varargin, struct('TabIndex', 1));
    if ~isequal(double(o.TabIndex), 1)
        error('MatLibre:sdi:Onglet', 'The Simulation Data Inspector of MatLibre has one tab.');
    end
    grille = matlibre_sdi_case(r, c);
    matlibre_sdi_depot('poser', 'grille', grille);
    if any(matlibre_sdi_depot('lire', 'actif') > grille)
        matlibre_sdi_depot('poser', 'actif', [1 1]);
    end
end
