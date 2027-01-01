function tf = isMATLABReleaseOlderThan(version, etape, miseAJour)
%ISMATLABRELEASEOLDERTHAN La version suivie est-elle plus ancienne ?
%   TF = ISMATLABRELEASEOLDERTHAN(VERSION) compare la version que rend
%   MATLABRELEASE à VERSION, écrite en entier, comme "R2023a".
%   TF = ISMATLABRELEASEOLDERTHAN(VERSION,ETAPE) précise "release" ou
%   "prerelease", et (VERSION,ETAPE,N) le numéro de mise à jour.
%
%   Exemple :
%      isMATLABReleaseOlderThan("R2014b")      % false
%
%   Voir aussi MATLABRELEASE, VERLESSTHAN, VER.
    version = char(version);
    if isempty(regexpi(version, '^R\d{4}[ab]$', 'once'))
        error('MATLAB:isMATLABReleaseOlderThan:InvalidReleaseInput', ...
              'The release must be a full release name, such as "R2020b".');
    end
    if nargin < 2, etape = "release"; end
    if nargin < 3, miseAJour = 0; end
    if ~any(strcmpi(etape, {'release', 'prerelease'}))
        error('MATLAB:isMATLABReleaseOlderThan:InvalidStageInput', ...
              'The stage must be "release" or "prerelease".');
    end
    ici = matlabRelease;
    courante = rang(char(ici.Release), ici.Stage, ici.Update);
    demandee = rang(version, etape, miseAJour);
    k = find(courante ~= demandee, 1);
    tf = ~isempty(k) && courante(k) < demandee(k);
end

function r = rang(version, etape, miseAJour)
    r = [str2double(version(2:5)), lower(version(6)) - 'a', strcmpi(etape, 'release'), miseAJour];
end
