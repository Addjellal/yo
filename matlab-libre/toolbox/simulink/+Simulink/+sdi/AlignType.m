classdef AlignType
%SIMULINK.SDI.ALIGNTYPE Ce qui rapproche les signaux de deux passages.
%   SIMULINK.SDI.COMPARERUNS prend, par son option Align, un vecteur de ces
%   valeurs, de la plus à la moins importante :
%      DataSource  la source des données importées (DataSource)
%      BlockPath   le chemin du bloc, son port et son canal
%      SID         l'identifiant Simulink du bloc ; MatLibre n'en tient pas,
%                  il ne rapproche donc aucun signal
%      SignalName  le nom du signal
%
%   Exemple :
%      a = [Simulink.sdi.AlignType.SignalName, Simulink.sdi.AlignType.BlockPath];
%      numel(a)                      % 2
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS.
    enumeration
        DataSource, BlockPath, SID, SignalName
    end
end
