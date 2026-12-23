function n = niveau(v, minimum)
%NIVEAU Le nombre d'un niveau de détail (interne).
%   N = matlab.unittest.internal.niveau(V, MINIMUM) rend, de MINIMUM à 4,
%   le niveau V : un nombre, un membre de matlab.automation.Verbosity, ou
%   le nom de l'un d'eux ("None", "Terse", "Concise", "Detailed",
%   "Verbose"), sans égard à la casse.
%
%   Exemple :
%      matlab.unittest.internal.niveau("Detailed", 0)    % 3
%
%   Voir aussi MATLAB.AUTOMATION.VERBOSITY.
    noms = {'None', 'Terse', 'Concise', 'Detailed', 'Verbose'};
    n = [];
    if ischar(v) || (isstring(v) && isscalar(v))
        n = find(strcmpi(noms, char(v)), 1) - 1;
    elseif isscalar(v) && (isnumeric(v) || islogical(v) || isa(v, 'matlab.automation.Verbosity'))
        n = double(v);
    end
    if isempty(n) || ~any(n == minimum:4)
        error('MatLibre:unittest:niveau', ...
              'The verbosity level must be %d to 4, or one of %s.', minimum, ...
              strjoin(noms(minimum + 1:end), ', '));
    end
end
