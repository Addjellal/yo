function r = compareSignals(id1, id2, varargin)
%SIMULINK.SDI.COMPARESIGNALS Compare deux signaux de l'inspecteur.
%   D = SIMULINK.SDI.COMPARESIGNALS(ID1,ID2) compare le signal ID2 au signal
%   ID1, la référence, et rend un SIMULINK.SDI.DIFFSIGNALRESULT. Les deux
%   signaux sont mis aux mêmes instants, ceux de l'un et de l'autre là où
%   ils se recouvrent, par la méthode InterpMethod de la référence ; chaque
%   écart est tenu contre la tolérance que donnent ses propriétés AbsTol,
%   RelTol et TimeTol.
%
%   D est un tableau quand ID1 est un signal complexe — les parties réelle
%   puis imaginaire —, un bus ou un vecteur éclaté.
%
%   Options
%      DataType="MustMatch"   refuse deux types numériques différents
%      Time="MustMatch"       refuse des instants différents
%      StartStop="MustMatch"  refuse un début ou une fin différents
%      Units="Ignore"         ne regarde pas les unités
%      ExpandChannels=true    compare un signal à plusieurs canaux canal par
%                             canal ; sinon, son issue est Unsupported
%      StopOnFirstMismatch    "Metadata" ou "Any" : s'arrête au premier
%                             canal qui diffère
%
%   Exemple :
%      t = (0:0.1:5).';
%      a = timeseries(sin(t), t, 'Name', 'a');
%      b = timeseries(sin(t) + 0.05, t, 'Name', 'b');
%      [id, ~, ids] = Simulink.sdi.createRun('Essai', 'vars', a, b);
%      d = Simulink.sdi.compareSignals(ids(1), ids(2));
%      char(d.Status)                % 'OutOfTolerance'
%      reference = Simulink.sdi.getSignal(ids(1));
%      reference.AbsTol = 0.1;
%      d = Simulink.sdi.compareSignals(ids(1), ids(2));
%      char(d.Status)                % 'WithinTolerance'
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS, SIMULINK.SDI.DIFFSIGNALRESULT,
%   SIMULINK.SDI.SIGNAL.
    defauts = struct('DataType', '', 'Time', '', 'StartStop', '', 'Units', '', ...
                     'StopOnFirstMismatch', '', 'ExpandChannels', false);
    options = matlibre_sdi_options(varargin, defauts);
    paires = struct('Un', Simulink.sdi.getSignal(id1), 'Deux', Simulink.sdi.getSignal(id2), ...
                    'Par', '');
    liste = matlibre_sdi_comparer(paires, options, []);
    r = Simulink.sdi.DiffSignalResult.empty;
    for k = 1:numel(liste)
        r(1, k) = liste{k};
    end
end
