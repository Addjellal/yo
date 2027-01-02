classdef pattern
%PATTERN Motif de texte, pour chercher sans écrire d'expression régulière.
%   P = PATTERN(TEXTE) cherche ce texte tel quel ; une liste de textes
%   cherche l'un ou l'autre. Le plus souvent, un motif naît d'une fonction
%   comme DIGITSPATTERN ou LETTERSPATTERN, et se compose :
%      P + Q      P suivi de Q ; l'un des deux peut être un texte
%      P | Q      P ou, à défaut, Q ; "a" | "b" convient aussi
%      ~B         partout où la borne B n'est pas
%
%   Un motif remplace le texte cherché dans CONTAINS, MATCHES, COUNT,
%   STARTSWITH, ENDSWITH, EXTRACT, REPLACE, REPLACEBETWEEN, SPLIT, ERASE,
%   ERASEBETWEEN, EXTRACTAFTER, EXTRACTBEFORE, EXTRACTBETWEEN, INSERTAFTER,
%   INSERTBEFORE et STRFIND.
%
%   Dans MatLibre, une liste de motifs n'existe pas : [P Q] est une erreur,
%   et P | Q la remplace dans une recherche.
%
%   Exemple :
%      p = "R" + digitsPattern(4) + ("a" | "b");
%      extract("Né en R2016b.", p)      % "R2016b"
%
%   Voir aussi DIGITSPATTERN, LETTERSPATTERN, WILDCARDPATTERN, EXTRACT, REGEXP.
    properties (Hidden, SetAccess = private)
        Expression = ''       % l'expression régulière équivalente
        Ecriture = '""'       % ce que l'affichage montre
        Ou = false            % l'écriture est une alternative : P | Q
        Borne = false         % un motif de longueur nulle, que ~ peut inverser
        Nommes = cell(0, 2)   % les motifs nommés qu'il emploie, et leur détail
    end
    methods
        function p = pattern(texte)
            if nargin == 0, return, end
            if isa(texte, 'pattern')
                p = texte;
                return
            end
            if ~ischar(texte) && ~isstring(texte) && ~iscellstr(texte)
                error('MATLAB:pattern:InvalidInput', ...
                      'Input must be text or a pattern.');
            end
            mots = cellstr(texte);
            ecrits = cellfun(@(m) ['"' strrep(m, '"', '""') '"'], mots, 'UniformOutput', false);
            p.Expression = strjoin(cellfun(@pattern.litteral, mots(:)', ...
                                          'UniformOutput', false), '|');
            p.Ecriture = strjoin(ecrits(:)', ' | ');
            p.Ou = numel(mots) > 1;
            if p.Ou, p.Expression = ['(?:' p.Expression ')']; end
        end

        function r = plus(a, b)
            a = pattern(a);
            b = pattern(b);
            r = pattern.faire([a.Expression b.Expression], ...
                              [pattern.entoure(a) ' + ' pattern.entoure(b)], a, b);
        end

        function r = or(a, b)
            a = pattern(a);
            b = pattern(b);
            r = pattern.faire(['(?:' a.Expression '|' b.Expression ')'], ...
                              [a.Ecriture ' | ' b.Ecriture], a, b);
            r.Ou = true;
            r.Borne = a.Borne && b.Borne;
        end

        function r = not(a)
            if ~a.Borne
                error('MATLAB:pattern:NegateNonBoundary', ...
                      'The ~ operator applies only to boundary patterns.');
            end
            r = pattern.faire(['(?!' a.Expression ')'], ['~' pattern.entoure(a)], a);
            r.Borne = true;
        end

        function r = horzcat(varargin) %#ok<STOUT>
            error('MATLAB:pattern:Concatenation', ...
                  'Arrays of patterns are not supported. Use the | operator instead.');
        end

        function r = vertcat(varargin) %#ok<STOUT>
            error('MATLAB:pattern:Concatenation', ...
                  'Arrays of patterns are not supported. Use the | operator instead.');
        end

        function disp(p)
            fprintf('  pattern\n\n  Matching:\n\n    %s\n', p.Ecriture);
            if ~isempty(p.Nommes)
                fprintf('\n  Using named patterns:\n\n');
                for k = 1:size(p.Nommes, 1)
                    fprintf('    %s: %s\n', p.Nommes{k, 1}, p.Nommes{k, 2});
                end
            end
            fprintf('\n');
        end

        % ---- chercher ----
        function tf = contains(texte, p, varargin)
            tf = pattern.trouve(texte, p, '', '', varargin);
        end

        function tf = startsWith(texte, p, varargin)
            tf = pattern.trouve(texte, p, '(?<![\s\S])', '', varargin);
        end

        function tf = endsWith(texte, p, varargin)
            tf = pattern.trouve(texte, p, '', '(?![\s\S])', varargin);
        end

        function tf = matches(texte, p, varargin)
            tf = pattern.trouve(texte, p, '(?<![\s\S])', '(?![\s\S])', varargin);
        end

        function n = count(texte, p, varargin)
            e = pattern.expression(p, varargin);
            n = reshape(cellfun(@(t) numel(pattern.passages(t, e)), cellstr(texte)), ...
                        pattern.taille(texte));
        end

        function k = strfind(texte, p, varargin)
            e = pattern.expression(p, {});
            k = cellfun(@(t) pattern.departs(t, e), cellstr(texte), 'UniformOutput', false);
            forcee = numel(varargin) == 2 && logical(varargin{2});
            if isscalar(k) && ~iscell(texte) && ~forcee, k = k{1}; end
        end

        % ---- extraire ----
        function r = extract(texte, p)
            e = pattern.expression(p, {});
            r = pattern.empiler(texte, @(t) pattern.morceaux(t, e));
        end

        function [r, trouves] = split(texte, p, varargin)
            e = pattern.expression(p, {});
            [r, trouves] = pattern.empiler(texte, @(t) pattern.restes(t, e), ...
                                           @(t) pattern.morceaux(t, e), varargin{:});
        end

        function r = extractBefore(texte, p)
            e = pattern.expression(p, {});
            r = pattern.premier(texte, e, @(t, d, f) t(1:d-1));
        end

        function r = extractAfter(texte, p)
            e = pattern.expression(p, {});
            r = pattern.premier(texte, e, @(t, d, f) t(f+1:end));
        end

        function r = extractBetween(texte, debut, fin, varargin)
            inclus = pattern.inclusif(varargin, false);
            r = pattern.empiler(texte, @(t) pattern.zones(t, debut, fin, inclus));
        end

        % ---- modifier ----
        function r = replace(texte, p, nouveau)
            e = pattern.expression(p, {});
            r = pattern.chaque(texte, @(t) strjoin(pattern.restes(t, e), ...
                                                   pattern.brut(nouveau)));
        end

        function r = erase(texte, p)
            r = replace(texte, pattern(p), '');
        end

        function r = insertAfter(texte, p, nouveau)
            e = pattern.expression(p, {});
            r = pattern.chaque(texte, @(t) pattern.inserer(t, e, nouveau, true));
        end

        function r = insertBefore(texte, p, nouveau)
            e = pattern.expression(p, {});
            r = pattern.chaque(texte, @(t) pattern.inserer(t, e, nouveau, false));
        end

        function r = replaceBetween(texte, debut, fin, nouveau, varargin)
            inclus = pattern.inclusif(varargin, false);
            r = pattern.chaque(texte, @(t) pattern.substituer(t, debut, fin, nouveau, inclus));
        end

        function r = eraseBetween(texte, debut, fin, varargin)
            inclus = pattern.inclusif(varargin, false);
            r = pattern.chaque(texte, @(t) pattern.substituer(t, debut, fin, '', inclus));
        end
    end

    methods (Static, Hidden)
        function p = faire(expression, ecriture, varargin)
        % Un motif d'après son expression ; les suivants lui donnent leurs noms.
            p = pattern;
            p.Expression = expression;
            p.Ecriture = ecriture;
            for k = 1:numel(varargin)
                for j = 1:size(varargin{k}.Nommes, 1)
                    if ~any(strcmp(varargin{k}.Nommes{j, 1}, p.Nommes(:, 1)))
                        p.Nommes(end+1, :) = varargin{k}.Nommes(j, :);
                    end
                end
            end
        end

        function p = borne(expression, ecriture, varargin)
            p = pattern.faire(expression, ecriture, varargin{:});
            p.Borne = true;
        end

        function p = nomme(p, nom, detail)
            p.Ecriture = nom;
            p.Ou = false;
            if nargin > 2
                p.Nommes = [{nom, detail}; p.Nommes];
            else
                p.Nommes = cell(0, 2);
            end
        end

        function e = litteral(texte)
            e = regexprep(texte, '[\\^$.|?*+()\[\]{}]', '\\$0');
        end

        function t = entoure(p)
            t = p.Ecriture;
            if p.Ou, t = ['(' t ')']; end
        end

        function e = expression(p, options)
            p = pattern(p);
            e = p.Expression;
            for k = 1:2:numel(options)
                if ~strcmpi(options{k}, 'IgnoreCase') || k == numel(options)
                    error('MATLAB:string:InvalidOption', 'Invalid option ''%s''.', ...
                          char(options{k}));
                end
                if options{k+1}, e = ['(?i:' e ')']; end
            end
        end

        function t = taille(texte)
            if ischar(texte), t = [1 1]; else, t = size(texte); end
        end

        function t = brut(texte)
            t = char(texte);
            if isempty(t), t = ''; end
        end

        function tf = trouve(texte, p, avant, apres, options)
            e = [avant '(?:' pattern.expression(p, options) ')' apres];
            tf = reshape(cellfun(@(t) ~isempty(regexp(t, e, 'start', 'once', 'emptymatch')), ...
                                 cellstr(texte)), pattern.taille(texte));
        end

        function r = chaque(texte, f)
        % F appliquée à chaque élément ; le genre du texte est gardé.
            c = cellfun(@(t) pattern.brut(f(t)), cellstr(texte), 'UniformOutput', false);
            if ischar(texte)
                r = c{1};
            elseif isstring(texte)
                r = reshape(string(c), size(texte));
                r(ismissing(texte)) = missing;
            else
                r = c;
            end
        end

        function r = premier(texte, e, f)
        % Ce que F garde autour du premier passage ; rien s'il n'y en a pas.
            c = cellstr(texte);
            absents = false(size(c));
            for k = 1:numel(c)
                [d, a] = regexp(c{k}, e, 'start', 'end', 'once', 'emptymatch');
                absents(k) = isempty(d);
                if absents(k), c{k} = ''; else, c{k} = pattern.brut(f(c{k}, d, a)); end
            end
            if ischar(texte)
                r = c{1};
            elseif isstring(texte)
                r = reshape(string(c), size(texte));
                r(absents) = missing;
            else
                r = c;
            end
        end

        function [d, f] = passages(t, e)
        % Où le motif passe. Un passage vide qui touche la fin du précédent
        % n'en est pas un : '.*' trouve une ligne, pas une ligne et un vide.
            [d, f] = regexp(t, e, 'start', 'end', 'emptymatch');
            n = numel(d);
            if n > 1
                colle = f(2:n) < d(2:n) & d(2:n) == f(1:n-1) + 1 & f(1:n-1) >= d(1:n-1);
                d([false colle]) = [];
                f([false colle]) = [];
            end
        end

        function k = departs(t, e)
        % Toutes les positions où un passage peut commencer, même au milieu
        % d'un passage plus long.
            k = regexp(t, ['(?=' e ')'], 'start', 'emptymatch');
            k = k(k <= numel(t));
            if isempty(k), k = []; end
        end

        function c = morceaux(t, e)
            [d, f] = pattern.passages(t, e);
            c = arrayfun(@(a, b) pattern.brut(t(a:b)), d, f, 'UniformOutput', false);
        end

        function c = restes(t, e)
            [d, f] = pattern.passages(t, e);
            c = arrayfun(@(a, b) pattern.brut(t(a:b)), [1 f+1], [d-1 numel(t)], ...
                         'UniformOutput', false);
        end

        function [r, autres] = empiler(texte, f, g, dim)
        % Les morceaux de chaque élément, le long de la première dimension
        % unité qui suit les autres, ou de DIM.
            c = cellstr(texte);
            morceaux = cellfun(f, c, 'UniformOutput', false);
            n = cellfun(@numel, morceaux);
            if any(n(:) ~= n(1))
                error('MATLAB:string:MustHaveSameNumberOfMatches', ...
                      ['All elements of the text must have the same number of matches. ' ...
                       'Element 1 has %d, and another has %d.'], n(1), n(find(n ~= n(1), 1)));
            end
            t = pattern.taille(texte);
            if nargin < 4
                dim = find(t ~= 1, 1, 'last') + 1;
                if isempty(dim), dim = 1; end
            end
            r = pattern.ranger(morceaux, n(1), t, dim, isstring(texte));
            autres = {};
            if nargin > 2 && ~isempty(g)
                autres = pattern.ranger(cellfun(g, c, 'UniformOutput', false), n(1) - 1, t, ...
                                        dim, isstring(texte));
            end
        end

        function r = ranger(morceaux, n, t, dim, chaine)
            total = prod(t);
            plat = cell(total, n);
            for k = 1:total
                plat(k, :) = reshape(morceaux{k}, 1, n);
            end
            t(end+1:dim) = 1;
            m = numel(t);
            r = reshape(plat, [t n]);
            % La dimension DIM, qui vaut 1, prend la place des morceaux.
            ordre = 1:m+1;
            ordre([dim m+1]) = [m+1 dim];
            r = permute(r, ordre);
            if chaine
                if isempty(r), r = strings(size(r)); else, r = reshape(string(r), size(r)); end
            end
        end

        function t = inserer(t, e, nouveau, apres)
            [d, f] = pattern.passages(t, e);
            if apres, ou = f; else, ou = d - 1; end
            nouveau = pattern.brut(nouveau);
            for k = numel(ou):-1:1
                t = [t(1:ou(k)) nouveau t(ou(k)+1:end)];
            end
        end

        function inclus = inclusif(options, inclus)
            if isempty(options), return, end
            if numel(options) ~= 2 || ~strcmpi(options{1}, 'Boundaries') || ...
                    ~any(strcmpi(options{2}, {'inclusive', 'exclusive'}))
                error('MATLAB:string:InvalidOption', ...
                      '''Boundaries'' must be ''inclusive'' or ''exclusive''.');
            end
            inclus = strcmpi(options{2}, 'inclusive');
        end

        function [morceaux, debuts, fins] = zones(t, debut, fin, inclus)
        % Les zones entre DEBUT et la FIN qui le suit ; chacun est un motif,
        % un texte ou une position.
            debuts = [];
            fins = [];
            suite = 1;
            while suite <= numel(t) + 1
                [d1, f1] = pattern.passage(t, debut, suite, false);
                if isempty(d1), break, end
                [d2, f2] = pattern.passage(t, fin, f1 + 1, true);
                if isempty(d2), break, end
                if inclus
                    debuts(end+1) = d1; %#ok<AGROW>
                    fins(end+1) = f2; %#ok<AGROW>
                else
                    debuts(end+1) = f1 + 1; %#ok<AGROW>
                    fins(end+1) = d2 - 1; %#ok<AGROW>
                end
                suite = max([f2, f1, suite]) + 1;
                if isnumeric(debut) || isnumeric(fin), break, end
            end
            morceaux = arrayfun(@(a, b) t(a:b), debuts, fins, 'UniformOutput', false);
        end

        function [d, f] = passage(t, p, suite, estFin)
            if isnumeric(p)
                % Une position est elle-même dans la zone.
                d = p + double(estFin);
                f = p - double(~estFin);
                return
            end
            [d, f] = pattern.passages(t, pattern.expression(p, {}));
            k = find(d >= suite, 1);
            d = d(k);
            f = f(k);
        end

        function t = substituer(t, debut, fin, nouveau, inclus)
            [~, d, f] = pattern.zones(t, debut, fin, inclus);
            nouveau = pattern.brut(nouveau);
            for k = numel(d):-1:1
                t = [t(1:d(k)-1) nouveau t(f(k)+1:end)];
            end
        end

        function [quantite, ecrit] = repetition(defaut, paresseux, valeurs)
        % Le quantificateur et l'écriture de (), (N) ou (MINI,MAXI).
            for k = 1:numel(valeurs)
                v = valeurs{k};
                if ~isnumeric(v) || ~isscalar(v) || v < 0 || v ~= fix(v)
                    error('MATLAB:pattern:InvalidCount', ...
                          'The number of characters must be a nonnegative integer.');
                end
            end
            suffixe = '';
            if paresseux, suffixe = '?'; end
            if isempty(valeurs)
                quantite = [defaut suffixe];
                ecrit = '';
            elseif isscalar(valeurs)
                quantite = sprintf('{%d}', valeurs{1});
                ecrit = sprintf('(%d)', valeurs{1});
            else
                if valeurs{2} < valeurs{1}
                    error('MATLAB:pattern:InvalidRange', ...
                          'The maximum must be greater than or equal to the minimum.');
                end
                if isinf(valeurs{2})
                    quantite = sprintf('{%d,}%s', valeurs{1}, suffixe);
                else
                    quantite = sprintf('{%d,%d}%s', valeurs{1}, valeurs{2}, suffixe);
                end
                ecrit = sprintf('(%d,%g)', valeurs{1}, valeurs{2});
            end
        end

        function c = classe(genre)
        % Les caractères d'un genre, entre crochets. Les chiffres d'autres
        % écritures comptent, comme les lettres accentuées.
            autres = char([1632 45 1641 1776 45 1785 2406 45 2415 2534 45 2543 65296 45 65305]);
            switch genre
                case 'chiffre', c = ['[\d' autres ']'];
                case 'lettre', c = ['[^\W_\d' autres ']'];
                case 'alphanumerique', c = '[^\W_]';
                case 'blanc'
                    c = ['[\s' char([11 133 160 5760 8192 45 8202 8232 8233 8239 8287 12288]) ']'];
            end
        end

        function p = entre(genre, nom, type)
        % La borne d'une suite de caractères du GENRE donné.
            c = pattern.classe(genre);
            debut = ['(?<!' c ')(?=' c ')'];
            fin = ['(?<=' c ')(?!' c ')'];
            p = pattern.borne('', '');
            p = pattern.choisir(p, nom, type, debut, fin);
        end

        function p = choisir(p, nom, type, debut, fin)
            type = lower(char(type));
            switch type
                case 'start', e = debut;
                case 'end', e = fin;
                case 'either', e = ['(?:' debut '|' fin ')'];
                otherwise
                    error('MATLAB:pattern:InvalidBoundaryType', ...
                          'Boundary type must be "start", "end", or "either".');
            end
            p.Expression = e;
            p.Ecriture = nom;
            if ~strcmp(type, 'either'), p.Ecriture = [nom '("' type '")']; end
        end
    end
end
