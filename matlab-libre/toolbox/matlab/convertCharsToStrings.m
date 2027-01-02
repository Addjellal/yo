function varargout = convertCharsToStrings(varargin)
%CONVERTCHARSTOSTRINGS Passe les textes en string, et laisse le reste.
%   B = CONVERTCHARSTOSTRINGS(A) rend une string si A est un tableau de
%   caractères ou une cellule de textes, et A inchangé sinon.
%   [B1,...,Bn] = CONVERTCHARSTOSTRINGS(A1,...,An) traite plusieurs arguments :
%   c'est commode en tête d'une fonction.
%
%   Exemple :
%      [a, b] = convertCharsToStrings('volts', 3)      % "volts" et 3
%
%   Voir aussi CONVERTSTRINGSTOCHARS, STRING, CELLSTR.
    varargout = varargin;
    for k = 1:numel(varargin)
        a = varargin{k};
        if ischar(a) && size(a, 1) > 1
            % Une matrice de caractères donne une seule string, par colonnes.
            varargout{k} = string(reshape(a, 1, []));
        elseif ischar(a) || iscellstr(a)
            varargout{k} = string(a);
        end
    end
end
