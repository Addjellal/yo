classdef matlibre_sf_vue < handle & matlab.mixin.Heterogeneous
%MATLIBRE_SF_VUE Ce que partagent les objets d'un diagramme Stateflow.
%   Un objet de Stateflow.Chart, State, Transition, Junction, Data ou Event
%   ne garde que la poignée de son bloc et son numéro dans le diagramme :
%   MATLIBRE_SF_API lit et écrit ses propriétés dans le bloc. Deux objets
%   du même élément sont égaux. MATLIBRE_SF_VUE est leur classe mère.
%
%   DELETE y prend VARARGIN exprès : MATLAB n'appelle pas une telle méthode
%   quand la dernière variable disparaît, ce qui retirerait du diagramme
%   un état qu'on cesse seulement de tenir.
%
%   Classe interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      sfnew vueFlux
%      ch = find(sfroot, '-isa', 'Stateflow.Chart', 'Path', 'vueFlux/Chart');
%      isa(ch, 'matlibre_sf_vue')         % 1
%      close_system('vueFlux', 0);
%
%   Voir aussi MATLIBRE_SF_API, STATEFLOW.CHART, STATEFLOW.STATE.
    properties (Hidden, SetAccess = protected)
        Bloc = []
        Numero = 0
    end
    methods
        % (PARENT) crée un élément dans PARENT ; (BLOC,NUMERO) montre
        % celui qui existe.
        function o = matlibre_sf_vue(classe, varargin)
            if numel(varargin) == 2
                o.Bloc = varargin{1};
                o.Numero = varargin{2};
                return
            end
            if numel(varargin) ~= 1 || ~(isa(varargin{1}, 'Stateflow.Chart') || ...
                                         isa(varargin{1}, 'Stateflow.State')) || ...
               numel(varargin{1}) ~= 1
                error('Stateflow:API:InvalidParent', ...
                      ['Stateflow.%s(PARENT): the parent is a Stateflow.Chart or ' ...
                       'Stateflow.State.'], classe);
            end
            parent = varargin{1};
            o.Bloc = parent.Bloc;
            o.Numero = matlibre_sf_api('creer', parent.Bloc, parent.Numero, classe);
        end
    end
    methods (Sealed)
        function v = get(o, nom)
            if nargin < 2
                v = struct();
                f = matlibre_sf_api('proprietes', strrep(class(o), 'Stateflow.', ''));
                for k = 1:size(f, 1)
                    v.(f{k, 1}) = matlibre_sf_api('lire', o.Bloc, o.Numero, f{k, 1});
                end
                return
            end
            v = cell(numel(o), 1);
            for k = 1:numel(o)
                v{k} = matlibre_sf_api('lire', o(k).Bloc, o(k).Numero, nom);
            end
            if numel(o) == 1
                v = v{1};
            end
        end

        function set(o, varargin)
            if isempty(varargin) || mod(numel(varargin), 2) ~= 0
                error('Stateflow:API:InvalidValue', 'SET(O,NAME,VALUE,...) takes pairs.');
            end
            for k = 1:numel(o)
                for q = 1:2:numel(varargin)
                    matlibre_sf_api('poser', o(k).Bloc, o(k).Numero, varargin{q:q + 1});
                end
            end
        end

        function view(~)
            % Simulink ouvre l'éditeur sur l'objet : rien à montrer ici.
        end

        function fitToView(~)
        end

        function oui = eq(a, b)
            oui = comparer(a, b);
        end

        function oui = ne(a, b)
            oui = ~comparer(a, b);
        end

        function oui = isequal(a, b)
            oui = isa(a, 'matlibre_sf_vue') && isa(b, 'matlibre_sf_vue') && ...
                  isequal(size(a), size(b)) && all(reshape(comparer(a, b), 1, []));
        end

        function r = setdiff(a, b)
            garde = true(size(a));
            for k = 1:numel(b)
                garde = garde & ~comparer(a, b(k));
            end
            r = a(garde);
        end

        function n = numArgumentsFromSubscript(o, s, contexte) %#ok<INUSD>
            n = 1;
            if strcmp(s(1).type, '()')
                v = builtin('subsref', o, s(1));
                n = 1;
                if numel(s) > 1
                    n = numel(v);
                end
            elseif numel(s) == 1
                n = numel(o);
            end
        end

        function varargout = subsref(o, s)
            reste = s(2:end);
            if strcmp(s(1).type, '()')
                v = builtin('subsref', o, s(1));
                if isempty(reste)
                    varargout{1} = v;
                else
                    [varargout{1:max(1, nargout)}] = subsref(v, reste);
                end
                return
            elseif ~strcmp(s(1).type, '.')
                error('MATLAB:cellRefFromNonCell', ...
                      'Brace indexing is not supported for variables of this type.');
            end
            nom = s(1).subs;
            if any(strcmp(nom, {'Bloc', 'Numero'}))
                varargout{1} = builtin('subsref', o, s);
                return
            end
            if any(strcmp(methods(o), nom))
                arguments_ = {};
                if ~isempty(reste) && strcmp(reste(1).type, '()')
                    arguments_ = reste(1).subs;
                    reste = reste(2:end);
                end
                if any(strcmp(nom, {'set', 'view', 'fitToView', 'delete', 'disp'}))
                    feval(nom, o, arguments_{:});   % sans sortie
                    varargout = {};
                    return
                end
                v = {feval(nom, o, arguments_{:})};
            else
                v = cell(1, numel(o));
                for k = 1:numel(o)
                    v{k} = matlibre_sf_api('lire', o(k).Bloc, o(k).Numero, nom);
                end
            end
            if isempty(reste)
                varargout = v;
            elseif numel(v) == 1
                [varargout{1:max(1, nargout)}] = subsref(v{1}, reste);
            else
                error('Stateflow:API:ArrayIndexing', ...
                      'Index the array of Stateflow objects first: O(k).%s.', nom);
            end
        end

        function o = subsasgn(o, s, v)
            if strcmp(s(1).type, '()')
                if numel(s) == 1
                    o = builtin('subsasgn', o, s, v);
                else
                    subsasgn(builtin('subsref', o, s(1)), s(2:end), v);
                end
                return
            elseif ~strcmp(s(1).type, '.') || numel(o) ~= 1
                error('Stateflow:API:ArrayIndexing', ...
                      'Index the array of Stateflow objects first: O(k).Name = value.');
            end
            if numel(s) > 1
                % D.Props.InitialValue = '0' : le champ, dans la valeur lue
                avant = matlibre_sf_api('lire', o.Bloc, o.Numero, s(1).subs);
                if isobject(avant)
                    subsasgn(avant, s(2:end), v);
                    return
                end
                v = poserDedans(avant, s(2:end), v, s(1).subs);
            end
            matlibre_sf_api('poser', o.Bloc, o.Numero, s(1).subs, v);
        end

        function disp(o)
            for k = 1:numel(o)
                x = o(k);
                try
                    nom = matlibre_sf_api('lire', x.Bloc, x.Numero, 'Path');
                    f = matlibre_sf_api('proprietes', strrep(class(x), 'Stateflow.', ''));
                    for champ = {'Name', 'LabelString'}
                        if x.Numero ~= 0 && any(strcmp(f(:, 1), champ{1}))
                            nom = [nom ' : ' matlibre_sf_api('lire', x.Bloc, x.Numero, ...
                                                            champ{1})]; %#ok<AGROW>
                            break
                        end
                    end
                catch
                    nom = '(deleted)';
                end
                fprintf('  %s  %s\n', class(x), strrep(nom, newline, ' / '));
            end
            fprintf('\n');
        end
    end
    methods (Sealed, Hidden)
        function oui = comparer(a, b)
            if ~(isa(a, 'matlibre_sf_vue') && isa(b, 'matlibre_sf_vue'))
                if isa(a, 'matlibre_sf_vue')
                    oui = false(size(a));
                else
                    oui = false(size(b));
                end
                return
            end
            oui = reperes(a) == reperes(b);
        end

        function r = reperes(o)
            r = zeros(size(o));
            for k = 1:numel(o)
                x = o(k);
                r(k) = x.Bloc * 1e5 + x.Numero;
            end
        end
    end
end

% Un champ que la valeur n'a pas ne s'y ajoute pas.
function v = poserDedans(avant, s, v, nom)
    x = avant;
    for k = 1:numel(s)
        if strcmp(s(k).type, '.')
            if ~isstruct(x) || ~isfield(x, s(k).subs)
                error('Stateflow:API:UnknownProperty', ...
                      'Property ''%s'' has no field ''%s'', or MatLibre does not support it.', ...
                      nom, s(k).subs);
            end
            x = x.(s(k).subs);
        end
    end
    v = subsasgn(avant, s, v);
end
