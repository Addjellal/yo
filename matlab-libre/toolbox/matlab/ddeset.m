function options = ddeset(varargin)
%DDESET Réglages des solveurs d'équations différentielles à retards.
%   O = DDESET(Nom,Valeur,...) crée une structure de réglages pour DDE23 et
%   DDESD ; ceux qu'on ne nomme pas restent vides, donc à leur défaut. Les
%   premières lettres d'un nom suffisent si elles ne conviennent qu'à un seul.
%   O = DDESET(ANCIENS,Nom,Valeur,...) change des réglages existants, et
%   O = DDESET(ANCIENS,NOUVEAUX) complète les uns par les autres.
%   DDESET seul affiche les noms et leurs défauts :
%      RelTol 1e-3, AbsTol 1e-6, NormControl 'off'
%      InitialStep, MaxStep      premier pas, et le plus grand
%      Events                    [V,ARRET,SENS] = f(t,y,Z), zéros à trouver
%      InitialY                  valeur de départ, si elle diffère du passé
%      Jumps                     instants où le passé ou l'équation sautent
%      OutputFcn, OutputSel      appelée après chaque pas ; composantes
%      Stats 'off'               affiche le nombre de pas et d'appels
%
%   Exemple :
%      o = ddeset('RelTol', 1e-5);
%      ddeget(o, 'RelTol')      % 1e-5
%
%   Voir aussi DDEGET, DDE23, DDESD, ODESET, DEVAL.
    defauts = {'AbsTol', 'positive scalar or vector {1e-6}'; 'Events', 'function_handle'; ...
               'InitialStep', 'positive scalar'; 'InitialY', 'vector'; 'Jumps', 'vector'; ...
               'MaxStep', 'positive scalar'; 'NormControl', 'on | {off}'; ...
               'OutputFcn', 'function_handle'; 'OutputSel', 'vector of integers'; ...
               'RelTol', 'positive scalar {1e-3}'; 'Stats', 'on | {off}'};
    noms = defauts(:, 1);
    if nargin == 0 && nargout == 0
        for k = 1:numel(noms)
            fprintf('%12s: [ %s ]\n', noms{k}, defauts{k, 2});
        end
        return
    end
    options = cell2struct(cell(numel(noms), 1), noms);
    k = 1;
    while k <= nargin && (isstruct(varargin{k}) || isempty(varargin{k}))
        if ~isempty(varargin{k})
            for c = fieldnames(varargin{k})'
                if ~isempty(varargin{k}.(c{1})), options.(c{1}) = varargin{k}.(c{1}); end
            end
        end
        k = k + 1;
    end
    if mod(nargin - k + 1, 2) ~= 0
        error('MATLAB:ddeset:ArgNameValueMismatch', 'Arguments must occur in name-value pairs.');
    end
    for k = k:2:nargin
        options.(matlibre_nom_abrege(varargin{k}, noms, 'ddeset')) = varargin{k+1};
    end
end
