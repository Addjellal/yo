classdef DiffRunResult
%SIMULINK.SDI.DIFFRUNRESULT La comparaison de deux passages.
%   SIMULINK.SDI.COMPARERUNS en rend un. Ses propriétés se lisent seulement :
%      RunID1, RunID2   le passage de référence et le passage comparé
%      Count            nombre de signaux qui ont trouvé leur pendant
%      Summary          structure : combien de signaux ont chaque issue
%      GlobalTolerance  structure à champs AbsTol, RelTol et TimeTol
%      Options          les options de la comparaison, une cellule n sur 2
%      Status           Completed, ou Stopped si un écart l'a arrêtée
%      StopReason       le résultat du signal qui l'a arrêtée
%      DateCreated, MatlabVersion
%
%   Méthodes
%      getResultByIndex - Le résultat d'un rang donné ; les signaux sans
%                         pendant viennent après les autres
%      getResultsByName - Ceux d'un nom donné, vide s'il n'y en a pas
%
%   Exemple :
%      a = timeseries([1; 2; 3], 0:2, 'Name', 'a');
%      b = timeseries([1; 2; 5], 0:2, 'Name', 'a');
%      idA = Simulink.sdi.createRun('Avant', 'vars', a);
%      idB = Simulink.sdi.createRun('Apres', 'vars', b);
%      d = Simulink.sdi.compareRuns(idA, idB, 'Align', Simulink.sdi.AlignType.SignalName);
%      d.Summary.OutOfTolerance      % 1
%      getResultByIndex(d, 1).MaxDifference     % 2
%      Simulink.sdi.deleteRun(idA);
%      Simulink.sdi.deleteRun(idB);
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS, SIMULINK.SDI.DIFFSIGNALRESULT,
%   SIMULINK.SDI.GETCURRENTCOMPARISON.
    properties (SetAccess = private)
        MatlabVersion = ''
        RunID1 = int32(0)
        RunID2 = int32(0)
        Count = int32(0)
        DateCreated = []
        GlobalTolerance = struct('AbsTol', 0, 'RelTol', 0, 'TimeTol', 0)
        Summary = struct()
        Options = {}
        Status = Simulink.sdi.ComparisonRunStatus.Completed
        StopReason = []
    end
    properties (Hidden, SetAccess = private)
        matlibre_resultats = {}
    end
    methods
        function obj = DiffRunResult(d)
            if nargin == 0
                return
            end
            for nom = fieldnames(d).'
                obj.(nom{1}) = d.(nom{1});
            end
        end
        function r = getResultByIndex(obj, rang)
            tous = obj.matlibre_resultats;
            if ~(isnumeric(rang) && isscalar(rang) && rang == round(rang) && rang >= 1 && ...
                 rang <= numel(tous))
                error('MatLibre:sdi:RangResultat', ...
                      'The result index must be an integer between 1 and %d.', numel(tous));
            end
            r = tous{rang};
        end
        function r = getResultsByName(obj, nom)
            r = Simulink.sdi.DiffSignalResult.empty;
            for k = 1:numel(obj.matlibre_resultats)
                if strcmp(obj.matlibre_resultats{k}.Name, char(nom))
                    r(1, end + 1) = obj.matlibre_resultats{k}; %#ok<AGROW>
                end
            end
        end
    end
end
