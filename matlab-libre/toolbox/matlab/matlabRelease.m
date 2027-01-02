function r = matlabRelease
%MATLABRELEASE La version de MATLAB dont MatLibre suit le comportement.
%   R = MATLABRELEASE rend une structure : Release, par exemple "R2024b",
%   Stage, "release" ou "prerelease", Update, le numéro de mise à jour, et
%   Date. C'est la version à laquelle un programme écrit pour MATLAB doit se
%   comparer ; celle de MatLibre se lit avec VERSION.
%
%   Dans MATLAB, R est un objet ; la structure a les mêmes champs.
%
%   Exemple :
%      r = matlabRelease;
%      r.Release      % "R2024b"
%
%   Voir aussi ISMATLABRELEASEOLDERTHAN, VERLESSTHAN, VER, VERSION.
    r = struct('Release', "R2024b", 'Stage', "release", 'Update', 0, ...
               'Date', datetime(2024, 9, 1));
end
