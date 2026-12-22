classdef dictionary
%DICTIONARY Association de clés à des valeurs.
%   D = DICTIONARY(CLES,VALEURS) construit un dictionnaire à partir de
%   deux tableaux de mêmes dimensions ; une valeur seule vaut pour toutes
%   les clés. D = DICTIONARY(CLE1,VALEUR1,...,CLEN,VALEURN) les donne deux
%   par deux. D = DICTIONARY en construit un sans types ni entrées.
%
%   D(CLE) lit la valeur, D(CLE) = VALEUR l'écrit, en ajoutant l'entrée si
%   elle n'existe pas, et D(CLE) = [] la retire. Un tableau de clés rend un
%   tableau de valeurs de mêmes dimensions.
%
%   Les clés ont toutes un même type, les valeurs aussi : ceux des
%   premières entrées. Ce qu'on ajoute ensuite s'y convertit. Un vecteur de
%   caractères devient une chaîne. Des valeurs de types ou de tailles
%   divers se rangent dans des cellules : D{CLE} en rend alors le contenu.
%
%   Ce qu'on lui fait : KEYS, VALUES, TYPES, LOOKUP, INSERT, REMOVE,
%   ISKEY, NUMENTRIES, ENTRIES, ISCONFIGURED.
%
%   Le dictionnaire a remplacé CONTAINERS.MAP en R2022b. Les différences
%   qui comptent : il se copie par valeur — modifier une copie ne touche
%   pas l'original, là où CONTAINERS.MAP est une poignée —, et ses entrées
%   restent dans l'ordre où elles ont été ajoutées.
%
%   Exemple :
%      d = dictionary(["a", "b"], [1 2]);
%      d("a")                          % 1
%      d("c") = 3;
%      numEntries(d)                   % 3
%      d(["c" "a"])                    % 3  1
%      isKey(d, "b")                   % 1
%      keys(d)'                        % "a"  "b"  "c"
%
%   Voir aussi CONFIGUREDICTIONARY, CONTAINERS.MAP, KEYS, VALUES, ISKEY,
%   STRUCT.
    properties (Hidden)
        Cles = []           % une colonne du type des clés
        Valeurs = []        % une colonne du type des valeurs, ou de cases
                            % pour des poignées de fonction et des objets
                            % « handle », dont un tableau perdrait l'identité
        TypeCle = ''        % vide tant que rien n'a fixé les types
        TypeValeur = ''
    end
    methods
        function d = dictionary(varargin)
            if mod(nargin, 2) ~= 0
                error('MATLAB:dictionary:UnpairedArguments', ...
                      'Keys and values must be given in pairs.');
            end
            for k = 1:2:nargin
                d = insert(d, varargin{k}, varargin{k + 1});
            end
        end

        function n = numEntries(d)
        %NUMENTRIES Le nombre d'entrées, 0 sans types.
            n = numel(d.Valeurs);
        end

        function tf = isConfigured(d)
        %ISCONFIGURED Les types des clés et des valeurs sont-ils fixés.
            tf = ~isempty(d.TypeCle);
        end

        function [typeCle, typeValeur] = types(d)
        %TYPES Les types des clés et des valeurs, en chaînes ; <missing>
        %   tant qu'ils ne sont pas fixés.
            if isConfigured(d)
                typeCle = string(d.TypeCle);
                typeValeur = string(d.TypeValeur);
            else
                typeCle = string(missing);
                typeValeur = string(missing);
            end
        end

        function k = keys(d, forme)
        %KEYS Les clés, en colonne, dans l'ordre où elles ont été ajoutées.
        %   KEYS(D,'cell') les rend dans une cellule.
            exigerTypes(d);
            k = d.Cles;
            if nargin > 1
                exigerForme(forme);
                if ~iscell(k), k = eclater(k); end
            end
        end

        function v = values(d, forme)
        %VALUES Les valeurs, en colonne, dans l'ordre des clés.
        %   VALUES(D,'cell') les rend dans une cellule.
            exigerTypes(d);
            if nargin > 1
                exigerForme(forme);
                v = d.Valeurs;
                if ~iscell(v), v = eclater(v); end
                return
            end
            v = assembler(d, d.Valeurs, [numel(d.Valeurs) 1]);
        end

        function tf = isKey(d, cle)
        %ISKEY Le dictionnaire connaît-il ces clés : un tableau de leurs
        %   dimensions.
            exigerTypes(d);
            cles = convertir(accueillir(cle), d.TypeCle, 'key');
            tf = reshape(trouver(d.Cles, cles) > 0, size(cles));
        end

        function v = lookup(d, cle, varargin)
        %LOOKUP Lit des valeurs, avec un repli quand la clé manque.
        %   LOOKUP(D,CLE,'FallbackValue',V) rend V au lieu de lever.
            exigerTypes(d);
            aRepli = ~isempty(varargin);
            if aRepli && (numel(varargin) ~= 2 || ...
                          ~strcmpi(char(varargin{1}), 'fallbackvalue'))
                error('MATLAB:dictionary:InvalidOption', ...
                      'The only option of lookup is ''FallbackValue''.');
            end
            cles = convertir(accueillir(cle), d.TypeCle, 'key');
            rangs = trouver(d.Cles, cles);
            connues = rangs > 0;
            if all(connues)
                v = d.Valeurs(rangs);
            else
                if ~aRepli
                    error('MATLAB:dictionary:KeyNotFound', ...
                          'Key not found in dictionary.');
                end
                repli = convertir(accueillir(varargin{2}), d.TypeValeur, 'value');
                if numel(repli) ~= 1
                    error('MATLAB:dictionary:FallbackSize', ...
                          'The fallback value must be a scalar.');
                end
                % Le repli mis au bout des valeurs sert à chaque clé absente.
                toutes = [d.Valeurs; enColonne(repli)];
                rangs(~connues) = numel(toutes);
                v = toutes(rangs);
            end
            v = assembler(d, v, size(cles));
        end

        function d = insert(d, cle, valeur, varargin)
        %INSERT Ajoute ou remplace des entrées.
        %   INSERT(D,CLE,VALEUR,'Overwrite',false) laisse les clés déjà
        %   présentes comme elles sont.
            remplacer = true;
            if ~isempty(varargin)
                if numel(varargin) ~= 2 || ~strcmpi(char(varargin{1}), 'overwrite')
                    error('MATLAB:dictionary:InvalidOption', ...
                          'The only option of insert is ''Overwrite''.');
                end
                remplacer = logical(varargin{2});
            end
            cles = accueillir(cle);
            valeurs = accueillir(valeur);
            if isempty(d.TypeCle)
                d.TypeCle = class(cles);
                d.TypeValeur = class(valeurs);
                if isa(cles, 'function_handle')
                    error('MATLAB:dictionary:UnsupportedType', ...
                          'A function handle must be wrapped in a cell to be a key.');
                end
                d.Cles = reshape(cles([]), 0, 1);
                d.Valeurs = enColonne(valeurs);
                d.Valeurs = reshape(d.Valeurs([]), 0, 1);
            else
                cles = convertir(cles, d.TypeCle, 'key');
                valeurs = convertir(valeurs, d.TypeValeur, 'value');
            end
            n = numel(cles);
            seule = numel(valeurs) == 1;
            if ~seule && ~isequal(size(cles), size(valeurs))
                error('MATLAB:dictionary:SizeMismatch', ...
                      ['Keys and values must have the same size, or the value must ' ...
                       'be a scalar; wrap a nonscalar value in a cell.']);
            end
            valeurs = enColonne(valeurs);
            if seule && n ~= 1, valeurs = valeurs(ones(n, 1)); end
            cles = reshape(cles, n, 1);
            rangs = trouver(d.Cles, cles);
            connues = rangs > 0;
            if remplacer && any(connues)
                % Une clé répétée garde la dernière de ses valeurs.
                d.Valeurs(rangs(connues)) = valeurs(connues);
            end
            if any(~connues)
                nouvelles = cles(~connues);
                valeurs = valeurs(~connues);
                if n > 1
                    [nouvelles, premieres, places] = distinctes(nouvelles);
                    if remplacer
                        dernieres = zeros(numel(nouvelles), 1);
                        dernieres(places) = 1:numel(places);
                        valeurs = valeurs(dernieres);
                    else
                        valeurs = valeurs(premieres);
                    end
                end
                d.Cles = [d.Cles; nouvelles(:)];
                d.Valeurs = [d.Valeurs; valeurs(:)];
            end
        end

        function d = remove(d, cle)
        %REMOVE Retire des entrées ; une clé absente est refusée.
            exigerTypes(d);
            cles = convertir(accueillir(cle), d.TypeCle, 'key');
            rangs = trouver(d.Cles, cles);
            if any(rangs == 0)
                error('MATLAB:dictionary:KeyNotFound', 'Key not found in dictionary.');
            end
            d.Cles(rangs) = [];
            d.Valeurs(rangs) = [];
        end

        function e = entries(d, forme)
        %ENTRIES Les entrées : une table de variables Key et Value, ou,
        %   avec 'struct', une structure par entrée, ou, avec 'cell', une
        %   cellule de deux colonnes.
            exigerTypes(d);
            if nargin < 2, forme = 'table'; end
            switch lower(char(forme))
                case 'table'
                    e = table(d.Cles, values(d), 'VariableNames', {'Key', 'Value'});
                case 'struct'
                    e = struct('Key', eclater(d.Cles), 'Value', enCases(d));
                case 'cell'
                    e = [keys(d, 'cell'), values(d, 'cell')];
                otherwise
                    error('MATLAB:dictionary:InvalidFormat', ...
                          'The format of entries is "table", "struct" or "cell".');
            end
        end

        function varargout = subsref(d, s)
            switch s(1).type
                case '()'
                    exigerUneCle(s(1).subs);
                    r = lookup(d, s(1).subs{1});
                    s(1) = [];
                case '{}'
                    exigerUneCle(s(1).subs);
                    exigerCases(d);
                    r = lookup(d, s(1).subs{1});
                    if numel(s) == 1
                        varargout = reshape(r, 1, []);
                        return
                    end
                    r = r{1};
                    s(1) = [];
                case '.'
                    if numel(s) > 1 && strcmp(s(2).type, '()')
                        a = s(2).subs;
                        r = feval(s(1).subs, d, a{:});
                        s(1:2) = [];
                    else
                        r = feval(s(1).subs, d);
                        s(1) = [];
                    end
            end
            if ~isempty(s), r = subsref(r, s); end
            varargout{1} = r;
        end

        function d = subsasgn(d, s, valeur)
            if strcmp(s(1).type, '.')
                error('MATLAB:dictionary:badSubscript', ...
                      'A dictionary is indexed with parentheses or braces.');
            end
            if ~isa(d, 'dictionary'), d = dictionary; end
            exigerUneCle(s(1).subs);
            cle = s(1).subs{1};
            if numel(s) > 1
                % « d{cle}(3) = x », « d(cle).champ = x »
                ancienne = subsref(d, s(1));
                valeur = subsasgn(ancienne, s(2:end), valeur);
            elseif strcmp(s(1).type, '()') && isa(valeur, 'double') && ...
                    isequal(size(valeur), [0 0])
                d = remove(d, cle);
                return
            end
            if strcmp(s(1).type, '{}')
                if isConfigured(d), exigerCases(d); end
                valeur = {valeur};
            end
            d = insert(d, cle, valeur);
        end

        function disp(d)
            if ~isConfigured(d)
                fprintf('  dictionary with unset key and value types.\n');
                return
            end
            n = numEntries(d);
            entete = sprintf('  dictionary (%s ⟼ %s) with ', d.TypeCle, d.TypeValeur);
            if n == 0
                fprintf('%sno entries.\n', entete);
                return
            elseif n == 1
                fprintf('%s1 entry:\n\n', entete);
            else
                fprintf('%s%d entries:\n\n', entete, n);
            end
            cles = cellfun(@montrer, eclater(d.Cles), 'UniformOutput', false);
            valeurs = enCases(d);
            largeurs = cellfun(@(t) strlength(string(t)), cles);
            for k = 1:n
                fprintf('    %s%s ⟼ %s\n', cles{k}, ...
                        blanks(max(largeurs) - largeurs(k)), montrer(valeurs{k}));
            end
        end
    end
    methods (Access = private)
        function exigerTypes(d)
            if isempty(d.TypeCle)
                error('MATLAB:dictionary:UnconfiguredDictionary', ...
                      ['The dictionary has unset key and value types: add an entry, or ' ...
                       'use configureDictionary.']);
            end
        end

        function exigerCases(d)
            if ~strcmp(d.TypeValeur, 'cell')
                error('MATLAB:dictionary:BraceIndexing', ...
                      ['Brace indexing requires a dictionary whose values are cells; the ' ...
                       'values of this one are of type ''%s''.'], d.TypeValeur);
            end
        end

        function c = enCases(d)
        % Une case par valeur ; une valeur de type cell est déjà une case.
            if iscell(d.Valeurs) && ~strcmp(d.TypeValeur, 'cell')
                c = d.Valeurs;
            else
                c = eclater(d.Valeurs);
            end
        end

        function v = assembler(d, v, taille)
        % Les valeurs V rendues dans les dimensions TAILLE.
            if strcmp(d.TypeValeur, 'function_handle')
                if numel(v) ~= 1
                    error('MATLAB:dictionary:FunctionHandles', ...
                          ['Function handles do not form an array: read them one key at ' ...
                           'a time.']);
                end
                v = v{1};
            elseif iscell(v) && ~strcmp(d.TypeValeur, 'cell')
                if numel(v) == 1
                    v = v{1};
                else
                    v = reshape([v{:}], taille);
                end
            else
                v = reshape(v, taille);
            end
        end
    end
end

% Un vecteur de caractères vaut une chaîne ; une table ne peut être ni une
% clé ni une valeur, sauf dans une cellule.
function v = accueillir(v)
    if ischar(v)
        v = string(v);
    elseif istable(v) || istimetable(v)
        error('MATLAB:dictionary:UnsupportedType', ...
              'Tables are not supported as keys or values; wrap them in a cell.');
    end
end

function v = convertir(v, type, role)
    if strcmp(class(v), type), return, end
    possible = false;
    texte = isstring(v) || isnumeric(v) || islogical(v);
    switch type
        case 'string'
            possible = ~iscell(v) && ~isstruct(v) && ~isa(v, 'function_handle');
        case {'double', 'single', 'logical', 'int8', 'int16', 'int32', 'int64', ...
              'uint8', 'uint16', 'uint32', 'uint64'}
            possible = texte;
            if isstring(v), v = double(v); end
        case {'cell', 'struct', 'function_handle'}
        otherwise
            possible = true;
    end
    if possible
        try
            v = feval(type, v);
            return
        catch
        end
    end
    error('MATLAB:dictionary:TypeMismatch', ...
          'Cannot convert a %s of type ''%s'' to ''%s'', the type of the %ss of the dictionary.', ...
          role, class(v), type, role);
end

% En colonne ; une poignée de fonction, qui ne fait pas de tableau, et un
% objet « handle » dans des cases.
function v = enColonne(v)
    if isa(v, 'function_handle')
        v = {v};
    elseif isa(v, 'handle')
        v = eclater(v);
    else
        v = reshape(v, [], 1);
    end
end

% Une case par élément, en colonne.
function c = eclater(v)
    if isnumeric(v) || islogical(v) || isstring(v)
        c = reshape(num2cell(v), [], 1);
    else
        c = cell(numel(v), 1);
        for k = 1:numel(v)
            c{k} = v(k);
        end
    end
end

% Le rang de chaque clé dans CONNUES, 0 si elle n'y est pas.
function rangs = trouver(connues, cles)
    n = numel(cles);
    if n == 1 && (isnumeric(cles) || isstring(cles) || islogical(cles))
        rangs = find(connues == cles, 1);
        if isempty(rangs), rangs = 0; end
    elseif isnumeric(cles) || isstring(cles)
        rangs = zeros(n, 1);
        if ~isempty(connues) && n > 0
            [~, rangs] = ismember(reshape(cles, n, 1), connues);
        end
    else
        rangs = zeros(n, 1);
        for k = 1:n
            for j = 1:numel(connues)
                if isequal(connues(j), cles(k))
                    rangs(k) = j;
                    break
                end
            end
        end
    end
end

% Les clés distinctes, dans leur ordre d'arrivée.
function [cles, premieres, places] = distinctes(cles)
    if isnumeric(cles) || isstring(cles)
        [cles, premieres, places] = unique(cles, 'stable');
        return
    end
    premieres = [];
    places = zeros(numel(cles), 1);
    for k = 1:numel(cles)
        rang = trouver(cles(premieres), cles(k));
        if rang == 0
            premieres(end + 1) = k; %#ok<AGROW>
            rang = numel(premieres);
        end
        places(k) = rang;
    end
    cles = cles(premieres);
end

function exigerForme(forme)
    if ~strcmpi(char(forme), 'cell')
        error('MATLAB:dictionary:InvalidFormat', 'The only output format is "cell".');
    end
end

function exigerUneCle(indices)
    if numel(indices) ~= 1
        error('MATLAB:dictionary:badSubscript', ...
              'Index a dictionary with one array of keys.');
    end
end

% Une clé ou une valeur telle qu'on l'écrit dans la fenêtre de commande.
function t = montrer(v)
    if isstring(v)
        t = strtrim(evalc('disp(v)'));
        if ~startsWith(t, '"') && ~startsWith(t, '<'), t = ['"' char(v) '"']; end
    elseif isstruct(v) || isa(v, 'handle')
        t = ['1×1 ' class(v)];
    else
        t = strtrim(evalc('disp(v)'));
        if any(t == newline)     % rien qui tienne sur une ligne
            t = ['1×1 ' class(v)];
        end
    end
end
