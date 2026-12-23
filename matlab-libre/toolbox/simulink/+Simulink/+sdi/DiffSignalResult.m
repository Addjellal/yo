classdef DiffSignalResult
%SIMULINK.SDI.DIFFSIGNALRESULT La comparaison de deux signaux.
%   SIMULINK.SDI.COMPARESIGNALS en rend un, et GETRESULTBYINDEX celui d'un
%   signal d'une comparaison de passages. Ses propriétés se lisent seulement :
%      Name           nom du signal de référence
%      Status         une SIMULINK.SDI.COMPARISONSIGNALSTATUS
%      AlignBy        ce qui a apparié les deux signaux ('Data Source',
%                     'Path', 'Signal Name'), vide pour COMPARESIGNALS
%      SignalID1      identifiant du signal de référence
%      SignalID2      identifiant du signal comparé
%      MaxDifference  le plus grand écart, en valeur absolue
%      Sync1, Sync2   les deux signaux aux mêmes instants, des TIMESERIES
%      Diff           leur différence, le comparé moins la référence
%
%   Exemple :
%      a = timeseries([1; 2; 3], 0:2, 'Name', 'a');
%      b = timeseries([1; 2; 5], 0:2, 'Name', 'b');
%      [id, ~, ids] = Simulink.sdi.createRun('Essai', 'vars', a, b);
%      d = Simulink.sdi.compareSignals(ids(1), ids(2));
%      d.MaxDifference               % 2
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.COMPARESIGNALS, SIMULINK.SDI.DIFFRUNRESULT.
    properties (SetAccess = private)
        Name = ''
        Status = Simulink.sdi.ComparisonSignalStatus.Pending
        AlignBy = ''
        SignalID1 = int32(0)
        SignalID2 = int32(0)
        MaxDifference = []
        Sync1 = []
        Sync2 = []
        Diff = []
    end
    properties (Hidden, SetAccess = private)
        matlibre_bande = []       % [bas haut], la bande de tolérance
        matlibre_tolerances = [0 0 0]
    end
    methods
        function obj = DiffSignalResult(d)
            if nargin == 0
                return
            end
            for nom = fieldnames(d).'
                obj.(nom{1}) = d.(nom{1});
            end
        end
    end
end
