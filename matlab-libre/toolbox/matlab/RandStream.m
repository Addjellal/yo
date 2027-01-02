classdef RandStream < handle
%RANDSTREAM Flux de nombres aléatoires, à part du flux global.
%   S = RANDSTREAM('mt19937ar') crée un flux, et (...,'Seed',GRAINE) choisit
%   sa graine : un entier de 0 à 2^32-1, ou 'shuffle'. Le flux donne les mêmes
%   nombres que RNG(GRAINE) suivi de RAND.
%   RAND(S,...), RANDN(S,...), RANDI(S,...) et RANDPERM(S,...) tirent de ce
%   flux, sans toucher à celui dont RAND se sert d'ordinaire.
%
%   RANDSTREAM(...,'NormalTransform','Inversion') tire les nombres de RANDN
%   par l'inverse de la loi normale ; 'Ziggurat' est le choix par défaut.
%
%   S.State se lit et s'écrit pour rejouer une suite. RESET(S) revient au
%   début, RESET(S,GRAINE) avec une autre graine.
%   RANDSTREAM.GETGLOBALSTREAM rend le flux global, et
%   RANDSTREAM.SETGLOBALSTREAM(S) fait de S ce flux.
%
%   MatLibre n'a que le générateur 'mt19937ar', aussi nommé 'twister', celui
%   que MATLAB emploie par défaut ; les autres, et avec eux les sous-flux,
%   sont refusés.
%
%   Exemple :
%      s = RandStream('mt19937ar', 'Seed', 1);
%      rand(s)      % 0.4170
%
%   Voir aussi RNG, RAND, RANDN, RANDI, RANDPERM.
    properties (SetAccess = private)
        Type = 'mt19937ar'
        NumStreams = 1
        StreamIndex = 1
    end
    properties (Dependent, SetAccess = private)
        Seed
    end
    properties (Dependent)
        State
        Substream
    end
    properties
        NormalTransform = 'Ziggurat'
        FullPrecision = true
    end
    properties (Access = private)
        Etat = []          % ce que RNG rend, quand le flux n'est pas le global
        Global = false
    end
    methods
        function s = RandStream(generateur, varargin)
            narginchk(1, Inf);
            if isa(generateur, 'RandStream')
                s.NormalTransform = generateur.NormalTransform;
                s.Etat = generateur.lire();
                return
            end
            s.Type = RandStream.nomDe(generateur);
            graine = 0;
            for k = 1:2:numel(varargin)
                if k == numel(varargin)
                    error('MATLAB:RandStream:InvalidNumArgs', ...
                          'Name-value arguments must come in pairs.');
                end
                switch lower(char(varargin{k}))
                    case 'seed', graine = varargin{k+1};
                    case {'normaltransform', 'randnalg'}, s.NormalTransform = varargin{k+1};
                    case 'fullprecision', s.FullPrecision = varargin{k+1};
                    otherwise
                        error('MATLAB:RandStream:InvalidParameter', ...
                              'Unknown parameter name ''%s''.', char(varargin{k}));
                end
            end
            s.Etat = RandStream.germer(graine);
        end

        function g = get.Seed(s)
            e = s.lire();
            g = uint32(e.Seed);
        end

        function e = get.State(s)
            e = s.lire();
            e = e.State;
        end

        function set.State(s, etat)
            e = s.lire();
            e.State = etat;
            s.ecrire(e);
        end

        function n = get.Substream(s) %#ok<MANU>
            n = 1;
        end

        function set.Substream(s, n) %#ok<INUSL>
            if ~isequal(n, 1)
                error('MATLAB:RandStream:SubstreamNotSupported', ...
                      'The mt19937ar generator does not support substreams.');
            end
        end

        function set.NormalTransform(s, nom)
            noms = {'Ziggurat', 'Inversion'};
            k = find(strcmpi(nom, noms));
            if isempty(k)
                error('MATLAB:RandStream:InvalidNormalTransform', ...
                      'NormalTransform must be ''Ziggurat'' or ''Inversion'' in MatLibre.');
            end
            s.NormalTransform = noms{k};
        end

        function r = rand(s, varargin)
            r = s.tirer(@() rand(varargin{:}));
        end

        function r = randn(s, varargin)
            if strcmp(s.NormalTransform, 'Inversion')
                u = s.tirer(@() rand(varargin{:}));
                r = -sqrt(2) * erfcinv(2 * u);
            else
                r = s.tirer(@() randn(varargin{:}));
            end
        end

        function r = randi(s, varargin)
            r = s.tirer(@() randi(varargin{:}));
        end

        function r = randperm(s, varargin)
            r = s.tirer(@() randperm(varargin{:}));
        end

        function reset(s, graine)
            if nargin < 2, graine = s.Seed; end
            s.ecrire(RandStream.germer(graine));
        end

        function c = copy(s)
            c = RandStream(s);
        end

        function v = get(s, nom)
            if nargin > 1
                v = s.(char(nom));
                return
            end
            v = struct('Type', s.Type, 'NumStreams', s.NumStreams, 'StreamIndex', s.StreamIndex, ...
                       'Substream', s.Substream, 'Seed', s.Seed, 'State', s.State, ...
                       'NormalTransform', s.NormalTransform, 'FullPrecision', s.FullPrecision);
        end

        function set(s, varargin)
            if isscalar(varargin)
                noms = fieldnames(varargin{1});
                valeurs = struct2cell(varargin{1});
            else
                noms = varargin(1:2:end);
                valeurs = varargin(2:2:end);
            end
            for k = 1:numel(noms)
                switch lower(char(noms{k}))
                    case 'state', s.State = valeurs{k};
                    case 'substream', s.Substream = valeurs{k};
                    case 'normaltransform', s.NormalTransform = valeurs{k};
                    case 'fullprecision', s.FullPrecision = valeurs{k};
                    case {'type', 'numstreams', 'streamindex', 'seed'}
                        % En lecture seule : set(s, get(s)) les repasse.
                    otherwise
                        error('MATLAB:RandStream:InvalidProperty', ...
                              'Unknown property ''%s''.', char(noms{k}));
                end
            end
        end

        function disp(s)
            suite = '';
            if s.Global, suite = ' (current global stream)'; end
            fprintf('%s random stream%s\n             Seed: %d\n  NormalTransform: %s\n\n', ...
                    s.Type, suite, s.Seed, s.NormalTransform);
        end
    end

    methods (Access = private)
        function e = lire(s)
            if s.Global, e = rng; else, e = s.Etat; end
        end

        function ecrire(s, e)
            if s.Global, rng(e); else, s.Etat = e; end
        end

        function r = tirer(s, tirage)
        % Le flux global prend le temps du tirage l'état de celui-ci.
            if s.Global
                r = tirage();
                return
            end
            dehors = rng;
            retour = onCleanup(@() rng(dehors));
            rng(s.Etat);
            r = tirage();
            s.Etat = rng;
        end
    end

    methods (Static)
        function s = getGlobalStream()
            s = RandStream.courant();
        end

        function ancien = setGlobalStream(s)
            if ~isa(s, 'RandStream')
                error('MATLAB:RandStream:setglobalstream:InvalidInput', ...
                      'The input must be a RandStream object.');
            end
            ancien = RandStream.courant();
            if ancien == s, return, end
            ancien.Etat = rng;
            ancien.Global = false;
            rng(s.Etat);
            s.Global = true;
            RandStream.courant(s);
        end

        function varargout = create(generateur, varargin)
            nombre = 1;
            k = 1;
            reste = {};
            while k <= numel(varargin)
                if any(strcmpi(varargin{k}, {'NumStreams', 'StreamIndices', 'CellOutput'}))
                    if strcmpi(varargin{k}, 'NumStreams'), nombre = varargin{k+1}; end
                else
                    reste(end+1:end+2) = varargin(k:k+1);
                end
                k = k + 2;
            end
            if nombre > 1 || nargout > 1
                error('MATLAB:RandStream:create:MultipleStreamsNotSupported', ...
                      'The %s generator does not support multiple streams.', ...
                      RandStream.nomDe(generateur));
            end
            varargout = {RandStream(generateur, reste{:})};
        end

        function list()
            fprintf('\nThe following random number generator algorithms are available:\n\n');
            fprintf('mt19937ar:  Mersenne Twister\n\n');
        end
    end

    methods (Static, Access = private)
        function s = courant(nouveau)
            persistent flux
            if nargin > 0
                flux = nouveau;
            elseif isempty(flux)
                flux = RandStream('mt19937ar');
                flux.Global = true;
            end
            s = flux;
        end

        function e = germer(graine)
            dehors = rng;
            retour = onCleanup(@() rng(dehors));
            rng(graine);
            e = rng;
        end

        function nom = nomDe(generateur)
            nom = char(generateur);
            if ~any(strcmpi(nom, {'mt19937ar', 'twister'}))
                autres = {'dsfmt19937', 'simdTwister', 'mcg16807', 'v4', 'mlfg6331_64', ...
                          'multFibonacci', 'mrg32k3a', 'combRecursive', 'philox4x32_10', ...
                          'philox', 'shr3cong', 'v5normal', 'swb2712', 'v5uniform', ...
                          'threefry4x64_20', 'threefry'};
                if any(strcmpi(nom, autres))
                    error('MatLibre:RandStream:Generateur', ...
                          'MatLibre only provides the ''mt19937ar'' generator, not ''%s''.', nom);
                end
                error('MATLAB:RandStream:UnknownRNGType', ...
                      'Unknown random number generator algorithm ''%s''.', nom);
            end
            nom = 'mt19937ar';
        end
    end
end
