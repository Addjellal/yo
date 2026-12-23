function setCursorPositions(varargin)
%SIMULINK.SDI.SETCURSORPOSITIONS Place les curseurs de l'inspecteur.
%   SIMULINK.SDI.SETCURSORPOSITIONS(Left=T1,Right=T2) place les deux
%   curseurs aux instants T1 et T2, en secondes, et les montre. Donner Left
%   seul, quand il n'y a pas de curseur, en montre un. Le curseur gauche est
%   toujours le plus tôt : en passer un par-dessus l'autre échange leurs
%   rôles. View="compare" vise le volet Comparer.
%
%   Exemple :
%      Simulink.sdi.setCursorPositions(Left=3, Right=1);
%      [t1, t2] = Simulink.sdi.getCursorPositions;
%      [t1, t2]                                 % [1 3]
%      Simulink.sdi.setNumCursors(0);
%
%   Voir aussi SIMULINK.SDI.GETCURSORPOSITIONS, SIMULINK.SDI.SETNUMCURSORS.
    o = matlibre_sdi_options(varargin, struct('Left', [], 'Right', [], 'View', 'inspect'));
    for v = {o.Left, o.Right}
        if ~isempty(v{1}) && ~(isnumeric(v{1}) && isscalar(v{1}) && isfinite(v{1}))
            error('MatLibre:sdi:Valeur', 'A cursor position must be a finite scalar.');
        end
    end
    places = matlibre_sdi_curseurs(o.View);
    if ~isempty(o.Left)
        places(1) = double(o.Left);
    end
    if ~isempty(o.Right)
        places(min(numel(places), 1) + 1) = double(o.Right);
    end
    matlibre_sdi_curseurs(o.View, sort(places));
end
