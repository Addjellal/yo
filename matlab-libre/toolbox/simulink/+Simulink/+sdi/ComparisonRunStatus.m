classdef ComparisonRunStatus
%SIMULINK.SDI.COMPARISONRUNSTATUS L'issue de la comparaison de deux passages.
%   La propriété Status d'un SIMULINK.SDI.DIFFRUNRESULT vaut Completed
%   quand tous les résultats sont calculés, Stopped quand un écart l'a
%   arrêtée (StopOnFirstMismatch), Canceled quand l'utilisateur l'a
%   interrompue.
%
%   Exemple :
%      char(Simulink.sdi.ComparisonRunStatus.Stopped)     % 'Stopped'
%
%   Voir aussi SIMULINK.SDI.DIFFRUNRESULT, SIMULINK.SDI.COMPARERUNS.
    enumeration
        Completed, Canceled, Stopped
    end
end
