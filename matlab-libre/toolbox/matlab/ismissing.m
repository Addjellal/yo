function tf = ismissing(a, indicateurs)
%ISMISSING Repère les valeurs manquantes.
%   TF = ISMISSING(A) rend un tableau de booléens, de la taille de A,
%   marquant les valeurs manquantes propres au type : NaN pour un double,
%   un single ou une durée, NaT pour une date, <undefined> pour une
%   catégorie, <missing> pour une chaîne, '' pour une cellule de textes.
%   La chaîne vide "" n'est pas manquante. Les entiers, les booléens et
%   les caractères n'ont pas de valeur manquante.
%
%   TF = ISMISSING(A,IND) cherche à la place les valeurs de IND : un
%   scalaire, un tableau, ou une cellule mêlant nombres et textes. Elles
%   remplacent les valeurs manquantes du type ; pour garder celles-ci,
%   ajoutez-les à IND.
%
%   Pour une table, TF a une colonne par variable, et un indicateur ne
%   vaut que pour les variables de son type.
%
%   Exemple :
%      ismissing([1 NaN 3])          % [false true false]
%      ismissing([1 NaN -99], -99)   % [false false true]
%      ismissing(["a" "" missing])   % [false false true]
%      ismissing(["a" "Unset" missing], ["Unset" missing])   % [false true true]
%
%   Voir aussi MISSING, RMMISSING, STANDARDIZEMISSING, FILLMISSING, ISNAN, ISNAT.
    if istable(a) || istimetable(a)
        noms = a.Properties.VariableNames;
        tf = false(height(a), numel(noms));
        for k = 1:numel(noms)
            if nargin < 2
                marque = ismissing(a.(noms{k}));
            else
                marque = ismissing(a.(noms{k}), indicateurs);
            end
            tf(:, k) = any(marque, 2);
        end
        return;
    end
    if nargin < 2
        tf = manquantes(a);
    else
        tf = correspond(a, enListe(indicateurs, a));
    end
end

function tf = manquantes(a)
% Les valeurs manquantes propres au type de A.
    if isfloat(a) || isduration(a)
        tf = isnan(a);
    elseif isdatetime(a)
        tf = isnat(a);
    elseif iscategorical(a)
        tf = isundefined(a);
    elseif isstring(a)
        tf = a ~= a;          % <missing> n'est égal à rien, pas même à lui
    elseif iscell(a)
        tf = false(size(a));
        for k = 1:numel(a)
            v = a{k};
            tf(k) = (ischar(v) && isempty(v)) || isa(v, 'missing') || ...
                    (isstring(v) && isscalar(v) && v ~= v);
        end
    elseif isa(a, 'missing')
        tf = true(size(a));
    elseif iscalendarduration(a)
        tf = isnan(a);
    else
        tf = false(size(a));
    end
end

function liste = enListe(indicateurs, a)
% Les indicateurs, un par case. Un texte entre apostrophes en est un seul,
% sauf face à un tableau de caractères, où chaque caractère compte.
    if ischar(indicateurs)
        if ischar(a)
            liste = num2cell(indicateurs(:)');
        else
            liste = cellstr(indicateurs);
        end
    elseif iscell(indicateurs)
        liste = {};
        for k = 1:numel(indicateurs)
            ajout = enListe(indicateurs{k}, a);
            liste = [liste, reshape(ajout, 1, [])]; %#ok<AGROW>
        end
    else
        liste = cell(1, numel(indicateurs));
        for k = 1:numel(indicateurs)
            liste{k} = indicateurs(k);
        end
    end
end

function tf = correspond(a, liste)
    tf = false(size(a));
    for k = 1:numel(liste)
        w = liste{k};
        texte = ischar(w) || isstring(w);
        if isa(w, 'missing') || (~ischar(w) && isscalar(w) && manquantes(w))
            % NaN, NaT, <missing>… : la valeur manquante du type
            if isa(w, 'missing') || strcmp(class(w), class(a)) || (isnumeric(w) && isnumeric(a))
                tf = tf | manquantes(a);
            end
        elseif iscell(a)
            if texte
                tf = tf | cellfun(@(v) (ischar(v) || isstring(v)) && strcmp(v, w), a);
            end
        elseif isstring(a) || iscategorical(a)
            if texte || iscategorical(w)
                tf = tf | (a == w);
            end
        elseif ischar(a)
            if texte && isscalar(char(w))
                tf = tf | (a == char(w));
            end
        elseif isnumeric(a) || islogical(a)
            if isnumeric(w) || islogical(w)
                tf = tf | (a == w);
            end
        elseif strcmp(class(a), class(w))
            tf = tf | (a == w);
        end
    end
end
