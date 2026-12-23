function d = absolu(d)
%ABSOLU Chemin absolu d'un dossier ou d'un fichier (interne).
%   D = matlab.unittest.internal.absolu(CHEMIN) complète CHEMIN depuis le
%   dossier courant, et en ôte les « . », les « .. » et le séparateur
%   final. Le chemin peut ne pas exister.
%
%   Exemple :
%      strcmp(matlab.unittest.internal.absolu('.'), pwd)    % 1
%
%   Voir aussi FULLFILE, PWD.
    d = char(d);
    if isempty(d)
        d = pwd;
    elseif ~(d(1) == '/' || d(1) == '\' || (numel(d) > 1 && d(2) == ':'))
        d = fullfile(pwd, d);
    end
    if ispc
        d = strrep(d, '/', filesep);
    end
    morceaux = strsplit(d, filesep, 'CollapseDelimiters', false);
    garder = morceaux(1);
    for k = 2:numel(morceaux)
        m = morceaux{k};
        if strcmp(m, '..')
            if numel(garder) > 1
                garder(end) = [];
            end
        elseif ~isempty(m) && ~strcmp(m, '.') || (ispc && k == 2 && isempty([m garder{1}]))
            % Un nom ; ou, sous Windows, la seconde barre de « \\serveur ».
            garder{end + 1} = m; %#ok<AGROW>
        end
    end
    if isscalar(garder)
        garder{2} = '';   % la racine, « / » ou « C:\ »
    end
    d = strjoin(garder, filesep);
end
