function varargout = convertStringsToChars(varargin)
%CONVERTSTRINGSTOCHARS Passe les string en caractères, et laisse le reste.
%   B = CONVERTSTRINGSTOCHARS(A) rend un texte ordinaire si A est une string,
%   une cellule de textes si A en compte plusieurs, et A inchangé sinon.
%   [B1,...,Bn] = CONVERTSTRINGSTOCHARS(A1,...,An) traite plusieurs arguments.
%
%   Exemple :
%      convertStringsToChars(["Venus" "Terre"])      % {'Venus', 'Terre'}
%
%   Voir aussi CONVERTCHARSTOSTRINGS, CHAR, CELLSTR.
    varargout = varargin;
    for k = 1:numel(varargin)
        a = varargin{k};
        if isstring(a)
            if isscalar(a), varargout{k} = char(a); else, varargout{k} = cellstr(a); end
        end
    end
end
