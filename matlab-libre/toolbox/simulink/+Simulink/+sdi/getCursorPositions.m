function [t1, t2] = getCursorPositions(volet)
%SIMULINK.SDI.GETCURSORPOSITIONS Les instants des curseurs.
%   [T1,T2] = SIMULINK.SDI.GETCURSORPOSITIONS rend l'instant du curseur
%   gauche et celui du droit, en secondes, NaN pour un curseur qu'on ne
%   montre pas. SIMULINK.SDI.GETCURSORPOSITIONS('compare') rend ceux du
%   volet Comparer.
%
%   Exemple :
%      Simulink.sdi.setNumCursors(0);
%      Simulink.sdi.setCursorPositions(Left=2);
%      [t1, t2] = Simulink.sdi.getCursorPositions;
%      [t1, isnan(t2)]                          % [2 1]
%      Simulink.sdi.setNumCursors(0);
%
%   Voir aussi SIMULINK.SDI.SETCURSORPOSITIONS, SIMULINK.SDI.SETNUMCURSORS.
    if nargin < 1
        volet = 'inspect';
    end
    places = [matlibre_sdi_curseurs(volet), NaN, NaN];
    t1 = places(1);
    t2 = places(2);
end
