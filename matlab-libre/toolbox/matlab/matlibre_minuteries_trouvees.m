function trouvees = matlibre_minuteries_trouvees(visibles, varargin)
%MATLIBRE_MINUTERIES_TROUVEES Le corps de TIMERFIND et de TIMERFINDALL.
%   T = MATLIBRE_MINUTERIES_TROUVEES(VISIBLES,...) cherche parmi toutes les
%   minuteries, ou les seules visibles si VISIBLES est vrai ; la suite est
%   celle de TIMERFIND.
%
%   Exemple :
%      t = timer('Tag', 'essai');
%      isequal(matlibre_minuteries_trouvees(true, 'Tag', 'essai'), t)   % 1
%      delete(t)
%
%   Voir aussi TIMERFIND, TIMERFINDALL.
    candidates = matlibre_minuterie('liste');
    if ~isempty(varargin) && isa(varargin{1}, 'timer')
        parmi = varargin{1};
        varargin(1) = [];
        candidates = candidates(cellfun(@(t) any(parmi == t), candidates));
    end
    if visibles
        candidates = candidates(cellfun(@(t) strcmp(t.ObjectVisibility, 'on'), candidates));
    end
    if isscalar(varargin) && isstruct(varargin{1})
        voulues = varargin{1};
        noms = fieldnames(voulues);
        valeurs = struct2cell(voulues);
    else
        if mod(numel(varargin), 2) ~= 0
            error('MATLAB:timer:pairs', 'Invalid parameter/value pair arguments.');
        end
        noms = varargin(1:2:end);
        valeurs = varargin(2:2:end);
    end
    for k = 1:numel(noms)
        garder = cellfun(@(t) convient(get(t, noms{k}), valeurs{k}), candidates);
        candidates = candidates(garder);
    end
    trouvees = [candidates{:}];
end

function oui = convient(actuelle, voulue)
    if isstring(voulue) && isscalar(voulue)
        voulue = char(voulue);
    end
    if isempty(voulue)
        oui = isempty(actuelle);
    else
        oui = isequal(actuelle, voulue);
    end
end
