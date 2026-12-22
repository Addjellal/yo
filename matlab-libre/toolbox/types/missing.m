classdef missing
%MISSING Valeur manquante, quel que soit le type.
%   M = MISSING rend une valeur manquante, montrée <missing>. Placée dans
%   un tableau, par une affectation ou par des crochets, elle y prend la
%   valeur manquante du type : NaN pour un double, un single ou une durée,
%   NaT pour une date, <undefined> pour une catégorie, <missing> pour une
%   chaîne.
%
%   Un type qui n'a pas de valeur manquante — les entiers, les booléens,
%   les caractères — la refuse.
%
%   Une valeur manquante n'est égale à rien, pas même à une autre : c'est
%   ISMISSING qui la reconnaît.
%
%   Exemple :
%      [missing 1 2]            % [NaN 1 2]
%      ["a" missing "c"]        % "a"    <missing>    "c"
%      x = [3 4 5]; x(2) = missing          % [3 NaN 5]
%      ismissing(["a" missing ""])          % [false true false]
%
%   Voir aussi ISMISSING, STANDARDIZEMISSING, RMMISSING, FILLMISSING, NAN, NAT.
    methods
        function d = double(m)
            d = NaN(size(m));
        end
        function d = single(m)
            d = single(NaN(size(m)));
        end
        function s = string(m)
            s = string(NaN(size(m)));
        end
        function t = datetime(m)
            t = NaT(size(m));
        end
        function d = duration(m)
            d = seconds(NaN(size(m)));
        end
        function d = calendarDuration(m)
            d = caldays(NaN(size(m)));
        end
        function c = categorical(m)
            c = categorical(string(m));
        end
        function tf = ismissing(m, varargin)
            tf = true(size(m));
        end
        function tf = eq(a, b)
            tf = false(size(zeros(size(a)) + zeros(size(b))));
        end
        function tf = ne(a, b)
            tf = true(size(zeros(size(a)) + zeros(size(b))));
        end
        function tf = isequal(varargin)
            tf = false;
        end
        function tf = isequaln(a, varargin)
            tf = all(cellfun(@(b) isa(a, 'missing') && isa(b, 'missing') && ...
                                  isequal(size(a), size(b)), varargin));
        end
        function disp(m)
            for i = 1:size(m, 1)
                fprintf('%s\n', repmat('    <missing>', 1, size(m, 2)));
            end
        end
    end
end
