function p = wildcardPattern(varargin)
%WILDCARDPATTERN Motif : des caractères quelconques, le moins possible.
%   P = WILDCARDPATTERN en prend aussi peu que le reste du motif le permet,
%   même aucun.
%   P = WILDCARDPATTERN(N) en prend exactement N, et (MINI,MAXI) entre MINI et
%   MAXI, le moins possible ; MAXI peut être Inf.
%   P = WILDCARDPATTERN(...,'Except',Q) s'arrête devant ce que Q décrit.
%
%   Exemple :
%      extract("aa aba a123a", "a" + wildcardPattern + "a")      % ["aa"; "aba"; "a123a"]
%
%   Voir aussi PATTERN, ASFEWOFPATTERN, CHARACTERLISTPATTERN.
    sauf = '';
    excepte = '';
    k = find(cellfun(@(v) ischar(v) || isstring(v), varargin), 1);
    if ~isempty(k)
        if ~strcmpi(varargin{k}, 'Except') || k + 1 ~= numel(varargin)
            error('MATLAB:pattern:InvalidOption', 'The only option is ''Except'', and a pattern.');
        end
        q = pattern(varargin{k+1});
        sauf = ['(?!' q.Expression ')'];
        excepte = ['Except=' q.Ecriture];
        varargin = varargin(1:k-1);
    end
    if numel(varargin) > 2
        error('MATLAB:TooManyInputs', 'Too many input ecrit.');
    end
    [quantite, ecrit] = pattern.repetition('*', true, varargin);
    if ~isempty(excepte)
        if isempty(ecrit)
            ecrit = ['(' excepte ')'];
        else
            ecrit = [ecrit(1:end-1) ',' excepte ')'];
        end
    end
    p = pattern.faire(['(?:' sauf '[\s\S])' quantite], ['wildcardPattern' ecrit]);
end
