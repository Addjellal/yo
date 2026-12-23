function v = matlibre_sdi_vue()
%MATLIBRE_SDI_VUE Ce que montre la fenêtre du Simulation Data Inspector.
%   V = MATLIBRE_SDI_VUE rend une structure :
%     version      le compteur du dépôt
%     passages     une structure par passage : id, nom, archive, infos (un
%                  texte), debut (le rang de son premier signal) et nombre
%     signaux      une structure par signal, enfants compris : id, nom,
%                  niveau, groupe, coche (tracé dans la case active),
%                  traces (n sur 2, les cases), couleur, trait, epaisseur,
%                  infos, tolerances
%     traces       une structure par courbe : signal, nom, ligne, colonne,
%                  couleur, trait, epaisseur, mode ('linear', 'zoh' ou
%                  'none'), t et y, mis à l'échelle du tracé
%     grille, actif, curseurs, curseursComparer, archiver
%     comparaison  structure vide, ou id1, id2, nom1, nom2, tolerances,
%                  resume, resultats (rang, nom, statut, ecart, id1,
%                  tolerances, par) et choisi : le rang du résultat dont T,
%                  Y1, Y2, DIFF, BAS et HAUT portent les courbes
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      v = matlibre_sdi_vue();
%      isfield(v, 'passages')        % true
%
%   Voir aussi MATLIBRE_SDI_GESTE, SIMULINK.SDI.VIEW.
    v = struct();
    v.version = matlibre_sdi_depot('version');
    v.grille = matlibre_sdi_depot('lire', 'grille');
    v.actif = matlibre_sdi_depot('lire', 'actif');
    v.curseurs = matlibre_sdi_depot('lire', 'curseursInspecter');
    v.curseursComparer = matlibre_sdi_depot('lire', 'curseursComparer');
    v.archiver = matlibre_sdi_depot('lire', 'archiver');
    passages = {};
    signaux = {};
    traces = {};
    for p = matlibre_sdi_depot('passages')
        p = p{1}; %#ok<FXSET>
        debut = numel(signaux);
        for s = p.matlibre_signaux
            [signaux, traces] = parcourir(s{1}, 0, v.actif, p.Name, signaux, traces);
        end
        passages{end + 1} = struct('id', double(p.ID), 'nom', p.Name, ...
                                   'archive', p.matlibre_archive, 'infos', infosPassage(p), ...
                                   'debut', debut + 1, 'nombre', ...
                                   numel(signaux) - debut); %#ok<AGROW>
    end
    v.passages = [passages{:}];
    v.signaux = [signaux{:}];
    v.traces = [traces{:}];
    v.comparaison = comparaison();
end

function [signaux, traces] = parcourir(s, niveau, actif, nomPassage, signaux, traces)
    groupe = s.matlibre_groupe;
    places = s.matlibre_traces;
    signaux{end + 1} = struct('id', double(s.ID), 'nom', s.Name, 'niveau', niveau, ...
                              'groupe', groupe, 'coche', ...
                              ~isempty(places) && any(all(places == actif, 2)), ...
                              'traces', places, 'couleur', s.LineColor, 'trait', s.LineDashed, ...
                              'epaisseur', s.LineWidth, 'infos', infosSignal(s), ...
                              'tolerances', [s.AbsTol, s.RelTol, s.TimeTol]);
    if groupe
        for e = s.matlibre_enfants
            [signaux, traces] = parcourir(e{1}, niveau + 1, actif, nomPassage, signaux, traces);
        end
        return
    end
    if isempty(places)
        return
    end
    courbes = courbesDe(s);
    for k = 1:size(places, 1)
        for c = 1:numel(courbes)
            traces{end + 1} = struct('signal', double(s.ID), 'nom', courbes(c).nom, ...
                                     'passage', nomPassage, 'ligne', places(k, 1), ...
                                     'colonne', places(k, 2), 'couleur', courbes(c).couleur, ...
                                     'trait', s.LineDashed, 'epaisseur', s.LineWidth, ...
                                     'mode', s.InterpMethod, ...
                                     't', reshape(double(s.matlibre_serie.Time), 1, []), 'y', ...
                                     courbes(c).y * s.DisplayScaling + ...
                                     s.DisplayOffset); %#ok<AGROW>
        end
    end
end

% Les courbes d'un signal : une par canal, et pour un complexe celles que
% dit ComplexFormat, la seconde éclaircie.
function courbes = courbesDe(s)
    donnees = s.matlibre_serie.Data;
    if strcmp(s.matlibre_genre, 'complexe')
        donnees = double(donnees(:));
        switch s.ComplexFormat
            case 'magnitude'
                parts = {'(magnitude)', abs(donnees)};
            case 'magnitude-phase'
                parts = {'(magnitude)', abs(donnees); '(phase)', angle(donnees)};
            case 'phase'
                parts = {'(phase)', angle(donnees)};
            otherwise
                parts = {'(real)', real(donnees); '(imag)', imag(donnees)};
        end
        courbes = struct('nom', {}, 'y', {}, 'couleur', {});
        for k = 1:size(parts, 1)
            couleur = s.LineColor;
            if k == 2
                couleur = 1 - (1 - couleur) / 2;
            end
            courbes(k) = struct('nom', [s.Name, ' ', parts{k, 1}], ...
                                'y', reshape(parts{k, 2}, 1, []), 'couleur', couleur);
        end
        return
    end
    if prod(s.Dimensions) == 1
        courbes = struct('nom', s.Name, 'y', reshape(double(donnees), 1, []), ...
                         'couleur', s.LineColor);
        return
    end
    courbes = struct('nom', {}, 'y', {}, 'couleur', {});
    canaux = matlibre_sdi_canaux('series', s);
    for k = 1:numel(canaux)
        courbes(k) = struct('nom', canaux(k).Name, ...
                            'y', reshape(double(real(canaux(k).Serie.Data)), 1, []), ...
                            'couleur', s.LineColor);
    end
end

function t = infosPassage(p)
    lignes = {sprintf('Identifiant : %d', p.ID), ['Créé le ', char(p.DateCreated)], ...
              sprintf('%d signal(aux)', p.SignalCount)};
    if ~isempty(p.Model)
        lignes = [lignes, {['Modèle : ', p.Model], ...
                           ['Solveur : ', p.SolverName, ' (', p.SolverType, ')'], ...
                           ['État : ', p.Status]}];
    end
    if ~isempty(p.Description)
        lignes{end + 1} = p.Description;
    end
    t = strjoin(lignes, newline);
end

function t = infosSignal(s)
    lignes = {s.Name};
    if ~isempty(s.BlockPath)
        lignes{end + 1} = ['Bloc : ', s.BlockPath];
    end
    if ~s.matlibre_groupe
        lignes{end + 1} = sprintf('%s, %d points', s.DataType, s.NumPoints);
    end
    if ~isempty(s.DisplayUnits)
        lignes{end + 1} = ['Unité : ', s.DisplayUnits];
    end
    if ~isempty(s.SampleTime)
        lignes{end + 1} = ['Période : ', s.SampleTime];
    end
    if ~isempty(s.DataSource)
        lignes{end + 1} = ['Source : ', s.DataSource];
    end
    t = strjoin(lignes, newline);
end

function v = comparaison()
    v = [];
    r = matlibre_sdi_depot('lire', 'comparaison');
    if isempty(r)
        return
    end
    resultats = cell(1, numel(r.matlibre_resultats));
    for k = 1:numel(resultats)
        d = r.matlibre_resultats{k};
        ecart = NaN;
        if ~isempty(d.MaxDifference)
            ecart = d.MaxDifference;
        end
        resultats{k} = struct('nom', d.Name, 'statut', char(d.Status), 'ecart', ecart, ...
                              'id1', double(d.SignalID1), 'tolerances', d.matlibre_tolerances, ...
                              'par', d.AlignBy);
    end
    v = struct('id1', double(r.RunID1), 'id2', double(r.RunID2), 'nom1', nomDuPassage(r.RunID1), ...
               'nom2', nomDuPassage(r.RunID2), 'tolerances', ...
               [r.GlobalTolerance.AbsTol, r.GlobalTolerance.RelTol, r.GlobalTolerance.TimeTol]);
    v.resultats = [resultats{:}];
    v.choisi = matlibre_sdi_depot('lire', 'resultat');
    if v.choisi < 1 || v.choisi > numel(resultats)
        v.choisi = 0;
        return
    end
    d = r.matlibre_resultats{v.choisi};
    v.t = [];
    if ~isempty(d.Diff)
        v.t = reshape(d.Diff.Time, 1, []);
        v.y1 = reshape(d.Sync1.Data, 1, []);
        v.y2 = reshape(d.Sync2.Data, 1, []);
        v.diff = reshape(d.Diff.Data, 1, []);
        v.bas = reshape(d.matlibre_bande(:, 1), 1, []) - v.y1;
        v.haut = reshape(d.matlibre_bande(:, 2), 1, []) - v.y1;
    end
end

function n = nomDuPassage(id)
    n = '';
    p = matlibre_sdi_depot('passage', id);
    if ~isempty(p)
        n = p.Name;
    end
end
