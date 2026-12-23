% Le Simulation Data Inspector : les passages, leurs signaux, leur
% comparaison, et ce qu'une simulation y range.
%
% Les valeurs attendues de la comparaison sortent de NumPy (interp, unique,
% et la bande de tolérance écrite point par point), non de MatLibre.
Simulink.sdi.clear;
Simulink.sdi.clearPreferences;
S = 'Simulink.sdi.';

%% --- créer, lire, effacer --------------------------------------------------
t = (0:0.1:5).';
sinus = timeseries(sin(t), t, 'Name', 'Sine, T=5');
cosinus = timeseries(cos(t), t);
assert(Simulink.sdi.getRunCount == 0, 'aucun passage');
id = Simulink.sdi.createRun;
r = Simulink.sdi.getRun(id);
assert(isempty(r.Name) && r.SignalCount == 0, 'un passage vide, sans nom');
assert(isa(id, 'int32'), 'un identifiant est un int32');
[id2, rang, ids] = Simulink.sdi.createRun('Ondes', "vars", sinus, cosinus);
assert(rang == 2 && numel(ids) == 2, 'le rang et les signaux');
r2 = Simulink.sdi.getRun(id2);
assert(strcmp(r2.Name, 'Ondes') && r2.RunIndex == 2, 'nom et rang');
assert(strcmp(getSignalByIndex(r2, 1).Name, 'Sine, T=5'), 'le nom de la timeseries');
assert(strcmp(getSignalByIndex(r2, 2).Name, 'cosinus'), 'sinon celui de la variable');
assert(isequal(getAllSignalIDs(r2), ids), 'les identifiants');
assert(getSignalIDByIndex(r2, 2) == ids(2), 'un identifiant par son rang');
assert(isValidSignalID(r2, ids(1)) && ~isValidSignalID(r, ids(1)), 'isValidSignalID');
assert(r2.StartTime == 0 && r2.StopTime == 5, 'les instants communs');
id3 = Simulink.sdi.createRun(sinus);
assert(strcmp(Simulink.sdi.getRun(id3).Name, 'Sine, T=5'), 'le passage d''une timeseries');
id4 = Simulink.sdi.createRun(cosinus);
assert(strcmp(Simulink.sdi.getRun(id4).Name, 'cosinus'), 'celui d''une variable');
assert(isequal(Simulink.sdi.getAllRunIDs, [id; id2; id3; id4]), 'tous, en colonne');
Simulink.sdi.deleteRun(id2);
assert(Simulink.sdi.getRunIDByIndex(2) == id3, 'le rang des suivants diminue');
assert(Simulink.sdi.getRun(id3).RunIndex == 3, 'RunIndex reste celui de la création');
assert(~isvalid(r2), 'un passage effacé n''est plus valide');
verifierErreur(@() Simulink.sdi.getRun(id2), 'MatLibre:sdi:Passage');
verifierErreur(@() Simulink.sdi.getSignal(ids(1)), 'MatLibre:sdi:Signal');
verifierErreur(@() Simulink.sdi.getRunIDByIndex(4), 'MatLibre:sdi:RangPassage');
r4 = Simulink.sdi.Run.getLatest;
assert(r4.ID == id4, 'le dernier');
n = Simulink.sdi.getRunCount;
verifierErreur(@() Simulink.sdi.createRun('X', 'vars', 3), 'MatLibre:sdi:Donnee');
assert(Simulink.sdi.getRunCount == n, 'un import qui échoue ne laisse pas de passage');
% le dépôt survit à « clear all »
clear t sinus cosinus
clear all %#ok<CLALL>
assert(Simulink.sdi.getRunCount == 3, 'clear all garde les données');
Simulink.sdi.clear;
assert(Simulink.sdi.getRunCount == 0, 'Simulink.sdi.clear les efface');

%% --- les formes d'une variable ---------------------------------------------
r = Simulink.sdi.Run.create('Formes');
trois = timeseries([1 2 3; 4 5 6], [0 1]);
cinq = timeseries(reshape(1:10, 2, 5), [0 1]);
add(r, 'vars', trois, cinq);
noms = {getAllSignals(r).Name};
assert(isequal(noms, {'trois(1)', 'trois(2)', 'trois(3)', 'cinq'}), ...
       'moins de quatre canaux : un signal par canal');
groupe = getSignalsByName(r, 'trois');
assert(isequal(size(groupe.Children), [1 3]), 'le groupe porte ses canaux');
assert(isequal(groupe.Values.Data, [1 2 3; 4 5 6]), 'et les rend ensemble');
s = getSignalByIndex(r, 4);
assert(isequal(s.Dimensions, [1 5]), 'cinq canaux restent un signal');
avant = s.ID;
expand(s);
assert(r.SignalCount == 8 && strcmp(s.Name, 'cinq(1)') && s.Channel == 1 && s.ID == avant, ...
       'expand : l''objet devient le premier canal');
autre = getSignalByIndex(r, 6);
assert(isequal(autre.Values.Data, [5; 6]), 'le troisième canal');
collapse(autre);
assert(r.SignalCount == 4 && strcmp(s.Name, 'cinq') && ~isvalid(autre), 'collapse');
assert(isequal(s.Values.Data, reshape(1:10, 2, 5)), 'sans perdre de valeur');
matrice = timeseries(reshape(1:12, 2, 2, 3), 0:2);
[~, ~, ids] = Simulink.sdi.createRun('M', 'vars', matrice);
m = Simulink.sdi.getSignal(ids);
expand(m);
rm = Simulink.sdi.getRun(m.RunID);
assert(isequal({getAllSignals(rm).Name}, {'matrice(1,1)', 'matrice(2,1)', 'matrice(1,2)', ...
                                         'matrice(2,2)'}), 'les canaux d''une matrice');
assert(isequal(getSignalByIndex(rm, 3).Values.Data, [3; 7; 11]), 'matrice(1,2)');
collapse(m);
assert(isequal(m.Values.Data, reshape(1:12, 2, 2, 3)), 'la matrice recomposée');

z = timeseries([1 + 2i; 3; 4i], 0:2);
bus = struct('x', timeseries([1; 2], [0 1]), 'y', struct('z', timeseries([3; 4], [0 1])));
r = Simulink.sdi.Run.create('Bus', 'vars', z, bus);
assert(r.SignalCount == 3, 'un complexe, et deux éléments de bus');
c = getSignalByIndex(r, 1);
assert(strcmp(c.Complexity, 'complex') && numel(c.Children) == 2, 'ses deux parties');
assert(isequal(c.Children(2).Values.Data, [2; 0; 4]), 'la partie imaginaire');
b = getSignalsByName(r, 'bus');
assert(isequal({b.Children.Name}, {'bus.x', 'bus.y'}), 'les éléments d''un bus');
assert(isequal(b.Values.y.z.Data, [3; 4]), 'Values d''un bus est une structure');
assert(isempty(getSignalsByName(r, 'x')), 'un élément ne se trouve pas par son seul nom');
assert(getSignalIDsByName(r, 'bus.y.z') == getSignalByIndex(r, 3).ID, 'mais par son chemin');
verifierErreur(@() poser(b, 'Checked', true), 'MatLibre:sdi:SignalCompose');
Simulink.sdi.deleteSignal(getSignalByIndex(r, 3).ID);
assert(isequal({b.Children.Name}, {'bus.x'}), 'un sous-bus vide s''en va');
Simulink.sdi.deleteSignal(b.ID);
assert(r.SignalCount == 1, 'effacer un bus efface ses éléments');

ds = Simulink.SimulationData.Dataset;
ds = addElement(ds, timeseries([1; 2], [0 1]), 'premier');
temps = struct('time', [0; 1], 'signals', struct('values', [5; 6], 'dimensions', 1, ...
                                                 'label', 'niveau', 'blockName', 'm/B'));
id = Simulink.sdi.createRun('Autres', 'namevalue', {'A', 'B'}, {ds, temps});
r = Simulink.sdi.getRun(id);
s = getSignalByIndex(r, 1);
assert(strcmp(s.Name, 'premier') && strcmp(s.RootSource, 'A'), 'un Dataset et sa source');
s = getSignalByIndex(r, 2);
assert(strcmp(s.Name, 'niveau') && strcmp(s.BlockPath, 'm/B') && ...
       strcmp(s.DataSource, 'B.signals(1).values'), 'une structure avec le temps');
fichier = [tempname, '.mat'];
save(fichier, 'ds', 'temps');
r = Simulink.sdi.Run.create('Fichier', 'file', fichier);
assert(r.SignalCount == 2, 'un fichier .mat');
export(r, To="file", Filename=fichier);
relu = load(fichier);
assert(isequal(relu.data{2}.Values.Data, [5; 6]), 'exporter un passage');
delete(fichier);
verifierErreur(@() Simulink.sdi.createRun('X', 'file', 'a.xlsx'), 'MatLibre:sdi:Fichier');

%% --- les propriétés et les statistiques -------------------------------------
x = [3 1 4 1 5 9 2 6].';
pic = timeseries(x, 0:7);
r = Simulink.sdi.Run.create('Stat', 'vars', pic);
s = getSignalByIndex(r, 1);
proche = @(a, b) abs(a - b) < 1e-12;
assert(max(s) == 9 && min(s) == 1 && proche(mean(s), 3.875) && median(s) == 3.5, 'stat');
assert(proche(std(s), 2.748376143938713) && proche(rms(s), 4.650268809434569), 'std et rms');
assert(proche(mean(s, 2, 5), 4.75) && proche(std(s, 2, 5), 3.304037933599835), 'intervalle');
[bas, haut] = bounds(s, 6);
assert(bas == 2 && haut == 6, 'de DEBUT à la fin');
verifierErreur(@() max(s, 5, 2), 'MatLibre:sdi:Intervalle');
verifierErreur(@() poser(s, 'LineWidth', 30), 'MatLibre:sdi:Valeur');
verifierErreur(@() poser(s, 'LineDashed', 'x'), 'MatLibre:sdi:Valeur');
assert(~s.OverrideGlobalTol, 'par défaut, les tolérances globales');
s.AbsTol = 0.5;
assert(s.OverrideGlobalTol, 'poser une tolérance la fait valoir');
d = export(s, 2, 4);
assert(isequal(d.Data, [4; 1; 5]) && isequal(d.Time, [2; 3; 4]), 'export d''un intervalle');
copie = Simulink.sdi.getRun(Simulink.sdi.copyRun(r.ID));
cs = getSignalByIndex(copie, 1);
assert(cs.AbsTol == 0.5 && cs.ID ~= s.ID && isequal(cs.Values.Data, x), 'copyRun');
cs.Name = 'autre';
assert(strcmp(s.Name, 'pic'), 'la copie est à part');
deux = Simulink.sdi.exportRun([r.ID, copie.ID]);
assert(deux.numElements == 2, 'un élément par passage');

%% --- la grille et les curseurs ----------------------------------------------
s.Checked = true;
assert(isequal(s.matlibre_traces, [1 1]), 'Checked trace dans la case active');
Simulink.sdi.setSubPlotLayout(2, 2);
plotOnSubPlot(s, 2, 2, true);
Simulink.sdi.clearSubPlot(1, 1);
assert(s.Checked && isequal(s.matlibre_traces, [2 2]), 'clearSubPlot');
Simulink.sdi.clearAllSubPlots;
assert(~s.Checked, 'clearAllSubPlots');
verifierErreur(@() Simulink.sdi.setSubPlotLayout(9, 1), 'MatLibre:sdi:Valeur');
[t1, t2] = Simulink.sdi.getCursorPositions;
assert(isnan(t1) && isnan(t2), 'aucun curseur');
Simulink.sdi.setCursorPositions(Left=2);
[t1, t2] = Simulink.sdi.getCursorPositions;
assert(t1 == 2 && isnan(t2), 'Left seul en montre un');
Simulink.sdi.setCursorPositions(Right=1);
[t1, t2] = Simulink.sdi.getCursorPositions;
assert(t1 == 1 && t2 == 2, 'les curseurs échangent leurs rôles');
Simulink.sdi.setNumCursors(1);
[t1, t2] = Simulink.sdi.getCursorPositions;
assert(t1 == 1 && isnan(t2), 'setNumCursors');
assert(isnan(Simulink.sdi.getCursorPositions('compare')), 'chaque volet a les siens');
verifierErreur(@() Simulink.sdi.setNumCursors(3), 'MatLibre:sdi:Valeur');
Simulink.sdi.clearPreferences;
assert(isnan(Simulink.sdi.getCursorPositions), 'clearPreferences');

%% --- comparer deux signaux ---------------------------------------------------
Simulink.sdi.clear;
ref = timeseries([0; 2; -1; 3; 3], [0 1 2.5 4 5]);
mes = timeseries([1; 2.2; 0; 0.5; 3; 9], [0.5 1 2 3 4.5 6]);
[~, ~, ids] = Simulink.sdi.createRun('Comparer', 'vars', ref, mes);
sr = Simulink.sdi.getSignal(ids(1));
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(isequal(d.Diff.Time.', [0.5 1 2 2.5 3 4 4.5 5]), 'union sur le recouvrement');
attendu = [0, 0.2, 0, 1.25, 1/6, -5/6, 0, 2];
assert(max(abs(d.Diff.Data.' - attendu)) < 1e-12, 'le comparé moins la référence');
assert(proche(d.MaxDifference, 2) && isempty(d.AlignBy), 'le plus grand écart');
assert(d.Status == Simulink.sdi.ComparisonSignalStatus.OutOfTolerance, 'hors tolérance');
% [AbsTol RelTol TimeTol], puis les points que la bande admet
cas = {[0.3 0 0], [1 1 1 0 1 0 1 0]; [0 0.4 0], [1 1 1 0 0 1 1 0]; ...
       [0 0 0.5], [1 0 1 1 0 0 1 0]; [0.1 0.1 1], [1 1 1 1 1 1 1 0]; ...
       [0 0 1.5], [1 0 1 1 1 1 1 0]};
for k = 1:size(cas, 1)
    sr.AbsTol = cas{k, 1}(1);
    sr.RelTol = cas{k, 1}(2);
    sr.TimeTol = cas{k, 1}(3);
    d = Simulink.sdi.compareSignals(ids(1), ids(2));
    dedans = d.Sync2.Data >= d.matlibre_bande(:, 1) - 1e-12 & ...
             d.Sync2.Data <= d.matlibre_bande(:, 2) + 1e-12;
    assert(isequal(double(dedans.'), cas{k, 2}), sprintf('bande, cas %d', k));
end
sr.AbsTol = 2;
sr.RelTol = 0;
sr.TimeTol = 0;
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(d.Status == Simulink.sdi.ComparisonSignalStatus.WithinTolerance, 'le bord est dedans');
sr.InterpMethod = 'zoh';
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(max(abs(d.Diff.Data.' - [1 0.2 -2 1 1.5 -2.5 0 0])) < 1e-12, 'zoh pour les deux');
sr.SyncMethod = 'intersection';
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(isequal(d.Diff.Time, 1), 'intersection : les seuls instants communs');
% un retard : TimeTol le rattrape
T = (0:500).' * 0.01;
avance = timeseries(sin(2 * T), T);
retard = timeseries(sin(2 * (T - 0.05)), T);
[~, ~, ids] = Simulink.sdi.createRun('Retard', 'vars', avance, retard);
sa = Simulink.sdi.getSignal(ids(1));
% (à 0.05 les deux courbes se touchent, au dernier bit de SIN près : d'où la
% marge ; restent dehors les cinq premiers points, que rien ne précède)
for paire = [0.02 0.04 0.05 0.06; 495 489 5 5]
    sa.TimeTol = paire(1);
    d = Simulink.sdi.compareSignals(ids(1), ids(2));
    dehors = d.Sync2.Data < d.matlibre_bande(:, 1) - 1e-12 | ...
             d.Sync2.Data > d.matlibre_bande(:, 2) + 1e-12;
    assert(sum(dehors) == paire(2), sprintf('TimeTol = %g', paire(1)));
end
assert(abs(d.MaxDifference - 0.09995697562781479) < 1e-14, 'son écart');

%% --- comparer deux passages --------------------------------------------------
% l'exemple de la page compareRuns de MathWorks
t = 0:0.1:20;
t2 = 0:0.1:22;
a = Simulink.sdi.createRun('Baseline', 'vars', timeseries(sin(2*pi/5*t), t, ...
                                                          'Name', 'Wave Data'));
b = Simulink.sdi.createRun('CompareTo', 'vars', timeseries(single(0.98*sin(2*pi/5*t2)), t2, ...
                                                           'Name', 'Wave Data'));
d = Simulink.sdi.compareRuns(a, b);
assert(d.Summary.OutOfTolerance == 1 && d.Count == 1, 'par défaut');
assert(isequal(fieldnames(d.Summary).', {'OutOfTolerance', 'WithinTolerance', 'Unaligned', ...
       'UnitsMismatch', 'Empty', 'Canceled', 'EmptySynced', 'DataTypeMismatch', ...
       'TimeMismatch', 'StartStopMismatch', 'Unsupported'}), 'les champs de Summary');
assert(strcmp(getResultByIndex(d, 1).AlignBy, 'Signal Name'), 'apparié par le nom');
assert(isequal(d.Options, {'Units', 'MustMatch'}), 'Options');
d = Simulink.sdi.compareRuns(a, b, DataType="MustMatch");
assert(d.Summary.DataTypeMismatch == 1 && d.Summary.OutOfTolerance == 0, 'le type');
d = Simulink.sdi.compareRuns(a, b, StartStop="MustMatch");
assert(d.Summary.StartStopMismatch == 1, 'le début et la fin');
d = Simulink.sdi.compareRuns(a, b, Time="MustMatch");
assert(d.Summary.TimeMismatch == 1, 'les instants');
d = Simulink.sdi.compareRuns(a, b, RelTol=0.0201);
assert(d.Summary.WithinTolerance == 1 && d.GlobalTolerance.RelTol == 0.0201, 'RelTol global');
cible = getSignalByIndex(Simulink.sdi.getRun(a), 1);
cible.OverrideGlobalTol = true;
d = Simulink.sdi.compareRuns(a, b, RelTol=0.0201);
assert(d.Summary.OutOfTolerance == 1, 'OverrideGlobalTol garde celles du signal');
courant = Simulink.sdi.getCurrentComparison;
assert(courant.RunID2 == b && courant.Summary.OutOfTolerance == 1, 'getCurrentComparison');
assert(isempty(getResultsByName(d, 'rien')) && ...
       numel(getResultsByName(d, 'Wave Data')) == 1, 'getResultsByName');

p = timeseries([1; 2], [0 1]);
q = timeseries([1; 3], [0 1]);
u = timeseries([5; 5], [0 1]);
v = timeseries(int64([1; 2]), [0 1]);
large = timeseries([1 2 3 4; 5 6 7 8], [0 1]);
a = Simulink.sdi.createRun('A', 'vars', u, p, q, v, large);
large.Data(2, 3) = 0;
qq = q;
q = p;
b = Simulink.sdi.createRun('B', 'vars', p, q, v, large);
d = Simulink.sdi.compareRuns(a, b);
r = d.Summary;
assert(r.Unaligned == 1 && r.Unsupported == 1 && r.WithinTolerance == 4 && ...
       r.OutOfTolerance == 2, 'chaque issue');
assert(d.Count == 7, 'Count compte les signaux appariés');
assert(strcmp(getResultByIndex(d, 8).Name, 'u'), 'un signal sans pendant passe après');
assert(getResultsByName(d, 'large(3)').MaxDifference == 7, 'un résultat par canal');
d = Simulink.sdi.compareRuns(a, b, ExpandChannels=false);
assert(d.Summary.Unsupported == 2, 'sans éclater les canaux');
d = Simulink.sdi.compareRuns(a, b, StopOnFirstMismatch="Metadata");
assert(d.Status == Simulink.sdi.ComparisonRunStatus.Stopped && ...
       strcmp(d.StopReason.Name, 'u') && d.Summary.Canceled == 7, 'arrêtée');
Simulink.sdi.deleteSignal(getSignalIDsByName(Simulink.sdi.getRun(a), 'u'));
d = Simulink.sdi.compareRuns(a, b, StopOnFirstMismatch="Any");
assert(strcmp(d.StopReason.Name, 'q') && d.Summary.WithinTolerance == 1, 'au premier écart');
% les unités
p.DataInfo.Units = 'm';
qq.DataInfo.Units = 's';
[~, ~, ids] = Simulink.sdi.createRun('U', 'vars', p, qq);
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(d.Status == Simulink.sdi.ComparisonSignalStatus.UnitsMismatch, 'les unités');
d = Simulink.sdi.compareSignals(ids(1), ids(2), Units="Ignore");
assert(d.Status == Simulink.sdi.ComparisonSignalStatus.OutOfTolerance, 'Units="Ignore"');
% un complexe rend deux résultats
[~, ~, ids] = Simulink.sdi.createRun('Z', 'vars', timeseries([1i; 2], [0 1], 'Name', 'z'), ...
                                     timeseries([1i; 2 + 3i], [0 1], 'Name', 'y'));
d = Simulink.sdi.compareSignals(ids(1), ids(2));
assert(isequal({d.Name}, {'z (real)', 'z (imag)'}) && d(1).MaxDifference == 0 && ...
       d(2).MaxDifference == 3, 'les parties réelle et imaginaire');

% les canaux d'un vecteur complexe aussi, éclatés (moins de quatre) ou non
for n = [2 5]
    v = repmat([1i; 2], 1, n);
    w = v;
    w(2, 2) = 2 + 3i;
    [~, ~, ids] = Simulink.sdi.createRun('ZZ', 'vars', timeseries(v, [0 1], 'Name', 'v'), ...
                                         timeseries(w, [0 1], 'Name', 'w'));
    if n == 2
        d = Simulink.sdi.compareSignals(ids(2), ids(4));
        rangs = 1:2;
    else
        d = Simulink.sdi.compareSignals(ids(1), ids(2), ExpandChannels=true);
        assert(numel(d) == 10, 'deux résultats par canal');
        rangs = 3:4;
    end
    assert(isequal({d(rangs).Name}, {'v(2) (real)', 'v(2) (imag)'}) && ...
           d(rangs(1)).MaxDifference == 0 && d(rangs(2)).MaxDifference == 3 && ...
           strcmp(char(d(rangs(2)).Status), 'OutOfTolerance'), 'un vecteur complexe');
end
% un canal complexe trace ses deux parties
s = Simulink.sdi.getSignal(ids(1));
s.Checked = true;
vue = matlibre_sdi_vue();
assert(numel(vue.traces) == 10 && strcmp(vue.traces(2).nom, 'v(1) (imag)') && ...
       isequal(vue.traces(2).y, [1 0]), 'le tracé d''un canal complexe');

%% --- les canaux, l'échelle, les fichiers de plusieurs passages --------------
Simulink.sdi.clear;
[~, ~, id] = Simulink.sdi.createRun('V', 'vars', timeseries(reshape(1:10, 2, 5), [0 1], ...
                                                            'Name', 'v'));
s = Simulink.sdi.getSignal(id);
s.DisplayScaling = 10;
s.DisplayOffset = 1;
expand(s);
r = Simulink.sdi.Run.getLatest;
c = getAllSignals(r);
assert(isequal([c.DisplayScaling], repmat(10, 1, 5)) && isequal([c.DisplayOffset], ones(1, 5)), ...
       'l''échelle va à tous les canaux');
% un canal supprimé, puis le signal replié : ses dimensions suivent
Simulink.sdi.deleteSignal(c(2).ID);
collapse(c(1));
s = getAllSignals(r);
assert(isscalar(s) && isequal(s.Dimensions, [1 4]) && ...
       isequal(s.Values.Data, [1 5 7 9; 2 6 8 10]), 'les canaux qui restent');
s.Checked = true;
assert(numel(matlibre_sdi_vue().traces) == 4, 'la vue les montre');
expand(s);
assert(numel(getAllSignals(r)) == 4, 'et ils s''éclatent encore');
% une matrice, entière puis privée d'un canal
[idm, ~, id] = Simulink.sdi.createRun('M', 'vars', timeseries(reshape(1:12, 2, 2, 3), 0:2, ...
                                                              'Name', 'm'));
r = Simulink.sdi.getRun(idm);
expand(Simulink.sdi.getSignal(id));
collapse(getSignalByIndex(r, 1));
s = getSignalByIndex(r, 1);
assert(isequal(s.Dimensions, [2 2]) && isequal(s.Values.Data, reshape(1:12, 2, 2, 3)), 'matrice');
expand(s);
Simulink.sdi.deleteSignal(getSignalByIndex(r, 4).ID);
collapse(getSignalByIndex(r, 1));
s = getSignalByIndex(r, 1);
assert(isequal(s.Dimensions, [1 3]) && isequal(s.Values.Data, [1 2 3; 5 6 7; 9 10 11]), ...
       'la matrice incomplète fait un vecteur');
% plusieurs passages dans un fichier, et l'intervalle de l'export
Simulink.sdi.clear;
t = (0:4).';
a = Simulink.sdi.createRun('A', 'vars', timeseries(t, t, 'Name', 'x'));
b = Simulink.sdi.createRun('B', 'vars', timeseries(2 * t, t, 'Name', 'x'), ...
                           timeseries(3 * t, t, 'Name', 'y'));
ds = Simulink.sdi.exportRun([a b], 1, 3);
assert(isequal(ds{2}{1}.Values.Time, (1:3).') && isequal(ds{1}{1}.Values.Data, (1:3).'), ...
       'l''intervalle vaut pour chaque passage');
fichier = [tempname '.mat'];
Simulink.sdi.exportRun([a b], To="file", Filename=fichier);
[idr, rang, ids] = Simulink.sdi.createRun('Relus', 'file', fichier);
assert(numel(idr) == 2 && isequal(rang, int32([3; 4])) && numel(ids) == 3, 'deux passages');
assert(isequal(arrayfun(@(k) Simulink.sdi.getRun(k).Name, idr.', 'UniformOutput', false), ...
               {'A', 'B'}), 'chacun sous son nom');
assert(isequal(Simulink.sdi.getSignal(ids(3)).Values.Data, 3 * t), 'et ses valeurs');
r = Simulink.sdi.Run.create('Relus', 'file', fichier);
assert(isequal(size(r), [1 2]) && r(2).SignalCount == 2, 'Run.create les rend tous');
r = Simulink.sdi.Run.create('Un seul');
add(r, 'file', fichier);
assert(r.SignalCount == 3, 'ajoutés à un passage, ils s''y rangent tous');
delete(fichier);
% sans sortie, la valeur va dans ans
Simulink.sdi.exportRun(a);
assert(isa(ans, 'Simulink.SimulationData.Dataset'), 'ans'); %#ok<NOANS>

%% --- ce qu'une simulation y range --------------------------------------------
Simulink.sdi.clear;
new_system('inspecte');
add_block('simulink/Sources/Sine Wave', 'inspecte/Onde', 'SampleTime', '0');
add_block('simulink/Math Operations/Gain', 'inspecte/G', 'Gain', '[1;2]');
add_block('simulink/Sinks/Out1', 'inspecte/S');
add_block('simulink/Discrete/Unit Delay', 'inspecte/R', 'SampleTime', '0.5');
add_block('simulink/Sinks/To Workspace', 'inspecte/W', 'VariableName', 'versEspace');
add_line('inspecte', 'Onde/1', 'G/1');
add_line('inspecte', 'G/1', 'S/1');
add_line('inspecte', 'Onde/1', 'R/1');
add_line('inspecte', 'R/1', 'W/1');
Simulink.sdi.markSignalForStreaming('inspecte/Onde', 1, 'on');
Simulink.sdi.markSignalForStreaming('inspecte/R', 1, 'on');
ports = get_param('inspecte/Onde', 'PortHandles');
set_param(ports.Outport(1), 'Name', 'onde');
out = sim('inspecte');
assert(Simulink.sdi.getRunCount == 1, 'une simulation, un passage');
r = Simulink.sdi.getCurrentSimulationRun('inspecte');
assert(strcmp(r.Name, 'Run 1: inspecte') && strcmp(r.Model, 'inspecte') && ...
       strcmp(r.SolverType, 'Variable-Step') && strcmp(r.Status, 'ReachedStopTime'), ...
       'ce qu''on sait de la simulation');
tous = getAllSignals(r);
assert(isequal(sort({tous.Name}), sort({'onde', 'inspecte/R', 'inspecte/S(1)', ...
                                        'inspecte/S(2)', 'versEspace'})), 'ses signaux');
s = getSignalsByName(r, 'onde');
assert(isequal(s.Values.Data, out.logsout.getElement('onde').Values.Data), 'ceux de logsout');
assert(strcmp(s.Domain, 'Signals') && strcmp(s.BlockPath, 'inspecte/Onde') && ...
       strcmp(s.InterpMethod, 'linear'), 'un signal continu');
s2 = getSignalsByName(r, 'inspecte/R');
assert(strcmp(s2.InterpMethod, 'zoh') && strcmp(s2.SampleTime, '0.5'), 'un signal discret');
assert(~isempty(getSignalsByName(r, 'inspecte.Onde.onde')), 'par le chemin de son bloc');
y = getSignalsByName(r, 'inspecte/S(2)');
assert(strcmp(y.Domain, 'Outports') && isequal(y.Values.Data, 2 * s.Values.Data), 'une sortie');
% le passage suivant reprend les tracés, et le précédent s'archive
s.Checked = true;
s.LineColor = [1 0 0];
sim('inspecte');
r2 = Simulink.sdi.Run.getLatest;
n = getSignalsByName(r2, 'onde');
assert(n.Checked && isequal(n.LineColor, [1 0 0]) && ~s.Checked, 'les tracés suivent');
assert(r.matlibre_archive && ~r2.matlibre_archive, 'le précédent est archivé');
d = Simulink.sdi.compareRuns(r.ID, r2.ID);
assert(d.Summary.WithinTolerance == 5 && strcmp(getResultByIndex(d, 1).AlignBy, 'Path'), ...
       'deux simulations égales');
Simulink.sdi.setArchiveRunLimit(1);
assert(Simulink.sdi.getRunCount == 2, 'la limite compte les archives');
sim('inspecte');
assert(Simulink.sdi.getRunCount == 2 && ~isvalid(r), 'la plus ancienne s''en va');
Simulink.sdi.setAutoArchiveMode(false);
sim('inspecte');
r4 = Simulink.sdi.Run.getLatest;
assert(~getSignalsByName(r4, 'onde').Checked && Simulink.sdi.getRunCount == 3, 'sans archive');
Simulink.sdi.setRunNamingRule('<model_name> (<sim_mode>)');
sim('inspecte');
assert(strcmp(Simulink.sdi.Run.getLatest().Name, 'inspecte (normal)'), 'la règle de nom');
Simulink.sdi.clearPreferences;
% une simulation muette n'en crée pas
new_system('muet');
add_block('simulink/Sources/Constant', 'muet/C');
sim('muet');
assert(isempty(Simulink.sdi.getCurrentSimulationRun('muet')), 'rien de journalisé');
% un format autre que Dataset, demandé, n'y va pas
n = Simulink.sdi.getRunCount;
new_system('tableau');
add_block('simulink/Sources/Constant', 'tableau/C');
add_block('simulink/Sinks/Out1', 'tableau/S');
add_line('tableau', 'C/1', 'S/1');
sim('tableau', 'SaveFormat', 'Array');
assert(Simulink.sdi.getRunCount == n, 'le format Array');
sim('tableau');
assert(Simulink.sdi.getRunCount == n + 1, 'le format Dataset');
entree = setModelParameter(Simulink.SimulationInput('tableau'), 'StopTime', '2');
entree.UserString = 'essai';
sim(entree);
assert(strcmp(Simulink.sdi.Run.getLatest().UserString, 'essai'), 'UserString');
% un lot qui n'enregistre rien ne touche pas au passage d'avant
muette = setModelParameter(Simulink.SimulationInput('tableau'), 'SaveOutput', 'off');
muette.UserString = 'muette';
sim(muette);
assert(strcmp(Simulink.sdi.Run.getLatest().UserString, 'essai'), 'UserString du précédent');
% le numéro d'un passage ne se répète pas quand l'archive se vide
Simulink.sdi.clear;
Simulink.sdi.setArchiveRunLimit(1);
for k = 1:4
    sim('tableau');
end
r = Simulink.sdi.Run.getLatest;
assert(Simulink.sdi.getRunCount == 2 && strcmp(r.Name, 'Run 4: tableau') && r.RunIndex == 4, ...
       'Run 4');
Simulink.sdi.clear;
sim('tableau');
assert(strcmp(Simulink.sdi.Run.getLatest().Name, 'Run 1: tableau'), 'clear recommence à 1');
Simulink.sdi.clearPreferences;
% une recherche d'équilibre qui échoue ne laisse pas l'inspecteur muet
n = Simulink.sdi.getRunCount;
new_system('casse');
add_block('simulink/Sources/Constant', 'casse/C', 'Value', 'inconnue_ici');
add_block('simulink/Sinks/Out1', 'casse/S');
add_line('casse', 'C/1', 'S/1');
try
    findop('casse', 1);
    error('test:pasDErreur', 'findop devait échouer');
catch e
    assert(~strcmp(e.identifier, 'test:pasDErreur'), e.message);
end
close_system('casse', 0);
sim('tableau');
assert(Simulink.sdi.getRunCount == n + 1, 'après un findop en erreur');
% une simulation suspendue remplit un seul passage
Simulink.sdi.clear;
m = matlibre_sl_modele('inspecte');
s = sim(struct('suspendue', []), 'ouvrir', m, {});
s = sim(s, 'avancer', 2, Inf);
sim(s, 'relever');
r = Simulink.sdi.getCurrentSimulationRun('inspecte');
onde = getSignalsByName(r, 'onde');
assert(strcmp(r.Status, 'PauseCommand') && r.StopTime < 3, 'à la pause');
s = sim(s, 'avancer', Inf, Inf);
sim(s, 'achever');
assert(Simulink.sdi.getRunCount == 1 && r.StopTime == 10 && isvalid(onde) && ...
       onde.Values.Time(end) == 10 && strcmp(r.Status, 'ReachedStopTime'), 'à la fin');
% pendant la pause : un canal supprimé, un signal supprimé, et une autre
% simulation du même modèle
Simulink.sdi.clear;
set_param('inspecte/G', 'Gain', '[1;2;3]');
m = matlibre_sl_modele('inspecte');
s = sim(struct('suspendue', []), 'ouvrir', m, {});
s = sim(s, 'avancer', 2, Inf);
sim(s, 'relever');
r = Simulink.sdi.getCurrentSimulationRun('inspecte');
Simulink.sdi.deleteSignal(getSignalsByName(r, 'inspecte/S(1)').ID);
Simulink.sdi.deleteSignal(getSignalsByName(r, 'versEspace').ID);
onde = getSignalsByName(r, 'onde');
sim('inspecte');
s = sim(s, 'avancer', Inf, Inf);
sim(s, 'achever');
assert(Simulink.sdi.getRunCount == 2 && isvalid(r) && r.StopTime == 10, 'le même passage');
for k = 2:3
    y = getSignalsByName(r, sprintf('inspecte/S(%d)', k));
    assert(isequal(y.Values.Data, k * onde.Values.Data), 'chaque canal garde ses données');
end
assert(r.SignalCount == 4 && isempty(getSignalsByName(r, 'versEspace')), ...
       'un signal supprimé ne revient pas');
close_system('inspecte', 0);
close_system('muet', 0);
close_system('tableau', 0);

%% --- ce que la fenêtre montre et demande --------------------------------------
Simulink.sdi.clear;
t = (0:0.1:1).';
a = Simulink.sdi.createRun('A', 'vars', timeseries(t, t, 'Name', 'x'));
b = Simulink.sdi.createRun('B', 'vars', timeseries(2 * t, t, 'Name', 'x'));
sa = getSignalByIndex(Simulink.sdi.getRun(a), 1);
matlibre_sdi_geste('cocher', sa.ID, true);
sa.DisplayScaling = 10;
matlibre_sdi_geste('comparer', a, b, [0 0 0]);
vue = matlibre_sdi_vue();
assert(numel(vue.passages) == 2 && numel(vue.signaux) == 2 && numel(vue.traces) == 1, 'la vue');
assert(max(abs(vue.traces.y - 10 * t.')) < 1e-12, 'DisplayScaling ne touche que le tracé');
assert(vue.comparaison.choisi == 1 && max(abs(vue.comparaison.diff - t.')) < 1e-12, 'l''écart');
matlibre_sdi_geste('tolerance', sa.ID, 'RelTol', 1);
vue = matlibre_sdi_vue();
assert(strcmp(vue.comparaison.resultats.statut, 'WithinTolerance'), 'une tolérance changée');
% éditer une tolérance garde les deux autres, celles de la comparaison
sa.OverrideGlobalTol = false;
matlibre_sdi_geste('comparer', a, b, [0.25 0.5 0.125]);
matlibre_sdi_geste('tolerance', sa.ID, 'RelTol', 2);
vue = matlibre_sdi_vue();
assert(isequal(vue.comparaison.resultats.tolerances, [0.25 2 0.125]), 'les deux autres restent');
% la partie imaginaire d'un signal complexe a sa tolérance propre
a = Simulink.sdi.createRun('C', 'vars', timeseries([1; 2 + 1i], [0 1], 'Name', 'z'));
b = Simulink.sdi.createRun('D', 'vars', timeseries([1; 2 + 2i], [0 1], 'Name', 'z'));
matlibre_sdi_geste('comparer', a, b, [0.5 0 0]);
vue = matlibre_sdi_vue();
assert(strcmp(vue.comparaison.resultats(2).statut, 'OutOfTolerance'), 'hors tolérance');
matlibre_sdi_geste('tolerance', vue.comparaison.resultats(2).id1, 'AbsTol', 1);
vue = matlibre_sdi_vue();
assert(strcmp(vue.comparaison.resultats(2).statut, 'WithinTolerance') && ...
       vue.comparaison.resultats(2).tolerances(1) == 1 && ...
       vue.comparaison.resultats(1).tolerances(1) == 0.5, 'une partie, et elle seule');
% les curseurs du volet Comparer se posent dans les données comparées
a = Simulink.sdi.createRun('E', 'vars', timeseries([1; 2], [100 200], 'Name', 'e'));
matlibre_sdi_geste('comparer', a, a, [0 0 0]);
Simulink.sdi.setNumCursors(2, 'compare');
assert(isequal(matlibre_sdi_curseurs('compare'), [125 175]), 'dans les données comparées');
Simulink.sdi.setNumCursors(0, 'compare');
Simulink.sdi.deleteRun(a);
a = Simulink.sdi.getRunIDByIndex(3);
Simulink.sdi.deleteRun(a);
Simulink.sdi.deleteRun(Simulink.sdi.getRunIDByIndex(3));
texte = evalc('Simulink.sdi.view');
assert(contains(texte, '2 passage(s)') && contains(texte, '* '), 'view, en console');
Simulink.sdi.clear;
disp('inspecteur : toutes les verifications passent');

function poser(objet, nom, valeur)
    objet.(nom) = valeur;
end

function verifierErreur(f, identifiant)
    try
        f();
    catch e
        assert(strcmp(e.identifier, identifiant), ...
               sprintf('%s attendu, %s reçu : %s', identifiant, e.identifier, e.message));
        return
    end
    error('test:pasDErreur', 'l''erreur %s n''est pas venue', identifiant);
end
