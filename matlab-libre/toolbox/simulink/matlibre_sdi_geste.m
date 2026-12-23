function matlibre_sdi_geste(action, varargin)
%MATLIBRE_SDI_GESTE Un geste fait dans la fenêtre de l'inspecteur.
%   La fenêtre du bureau ne change rien elle-même : elle demande, et montre
%   ensuite ce que rend MATLIBRE_SDI_VUE.
%      'cocher',ID,TF           trace un signal dans la case active, ou l'efface
%      'effacerTraces'          efface tous les tracés
%      'case',L,C               rend active une case de la grille
%      'grille',L,C             règle la grille
%      'curseurs',VOLET,N       montre N curseurs
%      'placer',VOLET,T         les place aux instants T
%      'style',ID,COULEUR,TRAIT,EPAISSEUR
%      'nommer',ID,NOM          renomme un passage ou un signal
%      'supprimer',ID           efface un passage ou un signal
%      'vider'                  efface toutes les données
%      'archiver',TF            règle l'archivage
%      'importer',FICHIER       un fichier .mat, dans un passage neuf
%      'exporter',ID,FICHIER    un passage, dans un fichier .mat
%      'comparer',ID1,ID2,TOL   compare deux passages, sous les tolérances
%                               globales [AbsTol RelTol TimeTol]
%      'resultat',K             choisit le résultat dont on voit les courbes
%      'tolerance',ID,NOM,V     règle une tolérance d'un signal de référence,
%                               et refait la comparaison
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      [idPassage, ~, id] = Simulink.sdi.createRun('Essai', 'vars', ts);
%      matlibre_sdi_geste('cocher', id, true);
%      Simulink.sdi.getSignal(id).Checked       % true
%      Simulink.sdi.deleteRun(idPassage);
%
%   Voir aussi MATLIBRE_SDI_VUE, SIMULINK.SDI.VIEW.
    a = varargin;
    switch action
        case 'cocher'
            place = matlibre_sdi_depot('lire', 'actif');
            plotOnSubPlot(Simulink.sdi.getSignal(a{1}), place(1), place(2), logical(a{2}));
        case 'effacerTraces'
            Simulink.sdi.clearAllSubPlots();
        case 'case'
            matlibre_sdi_depot('poser', 'actif', matlibre_sdi_case(a{1}, a{2}));
        case 'grille'
            Simulink.sdi.setSubPlotLayout(a{1}, a{2});
        case 'curseurs'
            Simulink.sdi.setNumCursors(a{2}, a{1});
        case 'placer'
            matlibre_sdi_curseurs(a{1}, sort(a{2}));
        case 'style'
            s = Simulink.sdi.getSignal(a{1});
            s.LineColor = a{2};
            s.LineDashed = a{3};
            s.LineWidth = a{4};
        case 'nommer'
            c = cible(a{1});
            c.Name = a{2};
        case 'supprimer'
            if isempty(matlibre_sdi_depot('passage', a{1}))
                Simulink.sdi.deleteSignal(a{1});
            else
                Simulink.sdi.deleteRun(a{1});
            end
        case 'vider'
            Simulink.sdi.clear();
        case 'archiver'
            Simulink.sdi.setAutoArchiveMode(logical(a{1}));
        case 'importer'
            [~, nom] = fileparts(a{1});
            Simulink.sdi.createRun(nom, 'file', a{1});
        case 'exporter'
            Simulink.sdi.exportRun(a{1}, 'To', 'file', 'Filename', a{2});
        case 'comparer'
            Simulink.sdi.compareRuns(a{1}, a{2}, 'AbsTol', a{3}(1), 'RelTol', a{3}(2), ...
                                     'TimeTol', a{3}(3));
            choisirPremier();
        case 'resultat'
            matlibre_sdi_depot('poser', 'resultat', double(a{1}));
        case 'tolerance'
            s = Simulink.sdi.getSignal(a{1});
            r = Simulink.sdi.getCurrentComparison();
            if ~isempty(r) && ~s.OverrideGlobalTol
                % les deux autres restent celles que la ligne montrait
                for d = r.matlibre_resultats
                    if d{1}.SignalID1 == s.ID
                        t = d{1}.matlibre_tolerances;
                        s.AbsTol = t(1);
                        s.RelTol = t(2);
                        s.TimeTol = t(3);
                        break
                    end
                end
            end
            s.(a{2}) = a{3};
            if ~isempty(r)
                choisi = matlibre_sdi_depot('lire', 'resultat');
                g = r.GlobalTolerance;
                Simulink.sdi.compareRuns(r.RunID1, r.RunID2, 'AbsTol', g.AbsTol, ...
                                         'RelTol', g.RelTol, 'TimeTol', g.TimeTol);
                matlibre_sdi_depot('poser', 'resultat', choisi);
            end
        otherwise
            error('MatLibre:sdi:Action', 'Action inconnue : %s.', char(action));
    end
end

function c = cible(id)
    c = matlibre_sdi_depot('passage', id);
    if isempty(c)
        c = Simulink.sdi.getSignal(id);
    end
end

% Après une comparaison, on montre le premier signal hors tolérance, ou à
% défaut le premier qui a des courbes.
function choisirPremier()
    r = Simulink.sdi.getCurrentComparison();
    choisi = 0;
    for k = numel(r.matlibre_resultats):-1:1
        d = r.matlibre_resultats{k};
        if ~isempty(d.Diff) && (choisi == 0 || strcmp(char(d.Status), 'OutOfTolerance') || ...
                 ~strcmp(char(r.matlibre_resultats{choisi}.Status), 'OutOfTolerance'))
            choisi = k;
        end
    end
    matlibre_sdi_depot('poser', 'resultat', choisi);
end
