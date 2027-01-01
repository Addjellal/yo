classdef matlibre_sl_vue < handle
%MATLIBRE_SL_VUE Ce que partagent les objets de bloc, de modèle, de ligne et de port.
%   Un objet de SIMULINK.BLOCK, SIMULINK.BLOCKDIAGRAM, SIMULINK.LINE ou
%   SIMULINK.PORT ne garde que la poignée de ce qu'il désigne : O.Param se
%   lit par GET_PARAM, O.Param = V se pose par SET_PARAM, et deux objets de
%   même poignée sont égaux. MATLIBRE_SL_VUE est leur classe mère.
%
%   Classe interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      new_system('vueEssai');
%      add_block('built-in/Gain', 'vueEssai/g');
%      o = get_param('vueEssai/g', 'Object');
%      isa(o, 'matlibre_sl_vue')          % 1
%      close_system('vueEssai', 0);
%
%   Voir aussi GET_PARAM, SIMULINK.BLOCK, SIMULINK.BLOCKDIAGRAM,
%   SIMULINK.LINE, SIMULINK.PORT.
    properties (Hidden, SetAccess = protected)
        Poignee = []
    end
    methods
        function o = matlibre_sl_vue(h)
            if nargin > 0
                o.Poignee = h;
            end
        end

        function chemin = getFullName(o)
            chemin = getfullname(o.Poignee);
        end

        function p = getParent(o)
            p = [];
            parent = get_param(o.Poignee, 'Parent');
            if ~isempty(parent)
                p = get_param(parent, 'Object');
            end
        end

        function enfants = getChildren(o)
            enfants = [];
            genre = get_param(o.Poignee, 'Type');
            if ~any(strcmp(genre, {'block', 'block_diagram'})) || (strcmp(genre, 'block') && ...
               ~strcmp(get_param(o.Poignee, 'BlockType'), 'SubSystem'))
                return
            end
            h = find_system(o.Poignee, 'LookUnderMasks', 'all', 'IncludeCommented', 'on', ...
                            'SearchDepth', 1, 'Type', 'block');
            h = h(h ~= o.Poignee);
            for k = 1:numel(h)
                enfants = [enfants; get_param(h(k), 'Object')]; %#ok<AGROW>
            end
        end

        % FIND cherche dans un modèle, ses diagrammes Stateflow compris :
        % voir STATEFLOW.CHART.
        function trouves = find(o, varargin)
            trouves = matlibre_sf_api('trouver', o, varargin);
        end

        function v = get(o, nom)
            if nargin < 2
                nom = 'ObjectParameters';
            end
            v = get_param(o.Poignee, nom);
        end

        function set(o, varargin)
            set_param(o.Poignee, varargin{:});
        end

        function oui = eq(a, b)
            oui = comparer(a, b);
        end

        function oui = ne(a, b)
            oui = ~comparer(a, b);
        end

        function oui = isequal(a, b, varargin)
            oui = isa(b, class(a)) && isequal(size(a), size(b)) && all(reshape(a == b, 1, []));
            if oui && ~isempty(varargin)
                oui = isequal(b, varargin{:});
            end
        end

        function n = numArgumentsFromSubscript(o, s, contexte) %#ok<INUSD>
            n = 1;
        end

        function varargout = subsref(o, s)
            reste = s(2:end);
            switch s(1).type
                case '()'
                    v = builtin('subsref', o, s(1));
                case '.'
                    if numel(o) ~= 1
                        error('Simulink:Commands:ObjectArrayIndexing', ...
                              'Index the array of Simulink objects first: O(k).%s.', s(1).subs);
                    end
                    nom = s(1).subs;
                    methodes = {'getFullName', 'getParent', 'getChildren', 'find', 'get', 'set'};
                    if any(strcmp(methodes, nom))
                        arguments = {};
                        if ~isempty(reste) && strcmp(reste(1).type, '()')
                            arguments = reste(1).subs;
                            reste = reste(2:end);
                        end
                        if strcmp(nom, 'set')
                            set(o, arguments{:});
                            varargout = {};
                            return
                        end
                        v = feval(nom, o, arguments{:});
                    else
                        v = get_param(o.Poignee, nom);
                    end
                otherwise
                    error('MATLAB:cellRefFromNonCell', ...
                          'Brace indexing is not supported for variables of this type.');
            end
            if isempty(reste)
                varargout{1} = v;
            else
                [varargout{1:max(1, nargout)}] = subsref(v, reste);
            end
        end

        function o = subsasgn(o, s, v)
            if strcmp(s(1).type, '()') && numel(s) == 1
                o = builtin('subsasgn', o, s, v);   % o(k) = autre
                return
            elseif strcmp(s(1).type, '()')
                subsasgn(builtin('subsref', o, s(1)), s(2:end), v);   % o(k).Param = v
                return
            elseif ~strcmp(s(1).type, '.') || numel(o) ~= 1
                error('Simulink:Commands:ObjectAssignment', ...
                      'Set a Simulink object by its properties: O.Param = value.');
            end
            nom = s(1).subs;
            if strcmpi(nom, 'Handle')
                error('Simulink:Commands:SetParamReadOnly', ...
                      'The Handle of a Simulink object is read-only.');
            end
            if numel(s) > 1
                v = subsasgn(get_param(o.Poignee, nom), s(2:end), v);
            end
            set_param(o.Poignee, nom, v);
        end

        function disp(o)
            h = poignees(o);
            for k = 1:numel(h)
                try
                    nom = getfullname(h(k));
                catch
                    nom = '(deleted)';
                end
                fprintf('  %s : %s\n', class(o), nom);
            end
            fprintf('\n');
        end
    end
    methods (Hidden)
        % Deux objets sont le même s'ils désignent la même chose ; un seul
        % se compare à tout un tableau, et à rien d'autre qu'un objet.
        function oui = comparer(a, b)
            if isa(a, 'matlibre_sl_vue') && isa(b, 'matlibre_sl_vue')
                oui = poignees(a) == poignees(b);
            elseif isa(a, 'matlibre_sl_vue')
                oui = false(size(a));
            else
                oui = false(size(b));
            end
        end

        function h = poignees(o)
            h = zeros(size(o));
            for k = 1:numel(o)
                un = builtin('subsref', o, struct('type', '()', 'subs', {{k}}));
                h(k) = un.Poignee;
            end
        end
    end
end
