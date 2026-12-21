function b = standardizeMissing(a, indicateurs, varargin)
%STANDARDIZEMISSING Remplace des valeurs par la marque de manquant.
%   B = STANDARDIZEMISSING(A,IND) remplace par la valeur manquante
%   propre au type — NaN, NaT, <undefined>, <missing>, '' dans une cellule
%   de textes — toutes les valeurs énumérées dans IND. C'est le pas à
%   faire avant RMMISSING quand un fichier code l'absence par -99 ou par
%   'N/A'. Un tableau d'entiers, de booléens ou de caractères, qui n'a pas
%   de valeur manquante, est rendu tel quel.
%
%   STANDARDIZEMISSING(T,IND,'DataVariables',V) ne touche, dans une
%   table, que les variables nommées.
%
%   Exemple :
%      standardizeMissing([1 2 -99], -99)          % [1 2 NaN]
%      standardizeMissing(["a" "N/A"], "N/A")      % "a"    <missing>
%
%   Voir aussi MISSING, ISMISSING, RMMISSING, FILLMISSING.
    variables = [];
    k = 1;
    while k <= numel(varargin)
        if strcmpi(char(varargin{k}), 'datavariables') && k < numel(varargin)
            variables = varargin{k+1};
            k = k + 2;
        else
            error('standardizeMissing:Option', ...
                  'Option inconnue : %s.', char(varargin{k}));
        end
    end
    if istable(a) || istimetable(a)
        b = a;
        noms = b.Properties.VariableNames;
        if isempty(variables)
            regardees = noms;
        elseif ischar(variables)
            regardees = {variables};
        else
            regardees = cellstr(variables);
        end
        for j = 1:numel(regardees)
            b.(regardees{j}) = standardizeMissing(b.(regardees{j}), indicateurs);
        end
        return;
    end
    b = a;
    if ischar(b) || islogical(b) || isinteger(b)
        return;             % des types sans valeur manquante
    end
    marque = ismissing(a, indicateurs);
    if ~any(marque(:))
        return;
    end
    if iscell(b)
        b(marque) = {''};
    else
        b(marque) = missing;
    end
end
