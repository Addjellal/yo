classdef GUITabType
%SIMULINK.SDI.GUITABTYPE Les volets du Simulation Data Inspector.
%   SIMULINK.SDI.VIEW(VOLET) ouvre l'inspecteur sur l'un d'eux :
%   InspectSignals, pour regarder les signaux, ou CompareRuns, pour
%   comparer deux passages.
%
%   Exemple :
%      char(Simulink.sdi.GUITabType.CompareRuns)     % 'CompareRuns'
%
%   Voir aussi SIMULINK.SDI.VIEW.
    enumeration
        InspectSignals, CompareRuns
    end
end
