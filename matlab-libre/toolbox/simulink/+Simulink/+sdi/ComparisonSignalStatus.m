classdef ComparisonSignalStatus
%SIMULINK.SDI.COMPARISONSIGNALSTATUS L'issue de la comparaison d'un signal.
%   La propriété Status d'un SIMULINK.SDI.DIFFSIGNALRESULT vaut :
%      WithinTolerance    tous les points sont dans la tolérance
%      OutOfTolerance     un point au moins en sort
%      Unaligned          le signal n'a pas de pendant dans l'autre passage
%      Empty              l'un des deux signaux n'a pas de données
%      EmptySynced        ils n'ont aucun instant commun à comparer
%      Canceled           la comparaison s'est arrêtée avant lui
%      Pending            elle n'a pas commencé
%      Processing         elle est en cours
%      UnitsMismatch      les unités diffèrent
%      DataTypeMismatch   les types diffèrent
%      TimeMismatch       les instants diffèrent
%      StartStopMismatch  le début ou la fin diffère
%      Unsupported        la comparaison ne sait pas traiter ce type
%
%   Exemple :
%      char(Simulink.sdi.ComparisonSignalStatus.Unaligned)     % 'Unaligned'
%
%   Voir aussi SIMULINK.SDI.DIFFSIGNALRESULT, SIMULINK.SDI.COMPARESIGNALS.
    enumeration
        OutOfTolerance, WithinTolerance, Unaligned, UnitsMismatch, Empty, Canceled
        EmptySynced, DataTypeMismatch, TimeMismatch, StartStopMismatch, Unsupported
        Pending, Processing
    end
end
