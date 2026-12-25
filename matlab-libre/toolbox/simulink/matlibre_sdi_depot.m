function varargout = matlibre_sdi_depot(action, varargin)
%MATLIBRE_SDI_DEPOT Les passages que garde le Simulation Data Inspector.
%   Le dépôt porte, pour toute la session, les passages (« runs ») et leurs
%   signaux, les préférences de l'inspecteur, ses curseurs, la grille de
%   ses tracés et la dernière comparaison. Il survit à CLEAR ALL (MLOCK),
%   comme celui de Simulink, et les fonctions SIMULINK.SDI.* passent par
%   lui.
%
%   N = MATLIBRE_SDI_DEPOT('numero') rend un identifiant neuf, un int32 ;
%   les passages et les signaux ne partagent jamais le leur.
%   [RANG,N] = MATLIBRE_SDI_DEPOT('ajouter',RUN) range un passage à la suite
%   des autres et rend son rang, puis le nombre de passages créés depuis le
%   début ou depuis 'recompter', effacés compris ; 'passages' les rend tous, dans une
%   cellule ; 'passage',ID rend celui de cet identifiant et 'signal',ID un
%   signal, [] s'il n'y en a pas ; 'inscrire',SIGNAL et 'rayer',ID tiennent
%   la table des signaux ; 'retirer',ID efface un passage et ses signaux.
%   'lire',NOM et 'poser',NOM,VALEUR lisent et posent un réglage ;
%   'defauts' les remet tous. 'simulation',MODELE rend l'identifiant du
%   passage de sa dernière simulation, 0 s'il n'y en a pas ;
%   'simulation',MODELE,ID le pose. 'version' rend un compteur que 'toucher'
%   avance : la fenêtre du bureau y voit que quelque chose a changé.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      regle = matlibre_sdi_depot('lire', 'regle');
%      matlibre_sdi_depot('poser', 'regle', 'essai');
%      matlibre_sdi_depot('lire', 'regle')        % 'essai'
%      matlibre_sdi_depot('poser', 'regle', regle);
%
%   Voir aussi SIMULINK.SDI.VIEW, SIMULINK.SDI.CREATERUN, SIM.
    persistent passages signaux numero version reglages simulations crees
    if isempty(version)
        mlock;
        passages = {};
        signaux = containers.Map('KeyType', 'double', 'ValueType', 'any');
        simulations = containers.Map('KeyType', 'char', 'ValueType', 'double');
        numero = 0;
        crees = 0;
        version = 0;
        reglages = reglagesParDefaut();
        reglages.comparaison = [];
    end
    switch action
        case 'numero'
            numero = numero + 1;
            varargout{1} = int32(numero);
        case 'version'
            varargout{1} = version;
        case 'toucher'
            version = version + 1;
        case 'ajouter'
            passages{end + 1} = varargin{1};
            crees = crees + 1;
            version = version + 1;
            varargout = {int32(numel(passages)), int32(crees)};
        case 'recompter'
            crees = 0;
        case 'passages'
            varargout{1} = passages;
        case 'passage'
            k = rangDe(passages, varargin{1});
            varargout{1} = [];
            if ~isempty(k)
                varargout{1} = passages{k};
            end
        case 'retirer'
            k = rangDe(passages, varargin{1});
            if ~isempty(k)
                passage = passages{k};
                passages(k) = [];
                tous = matlibre_sdi_arbre(passage.matlibre_signaux);
                for j = 1:numel(tous)
                    remove(signaux, double(tous{j}.ID));
                    delete(tous{j});
                end
                delete(passage);
                version = version + 1;
            end
        case 'inscrire'
            signaux(double(varargin{1}.ID)) = varargin{1};
            version = version + 1;
        case 'rayer'
            if isKey(signaux, double(varargin{1}))
                remove(signaux, double(varargin{1}));
                version = version + 1;
            end
        case 'signal'
            varargout{1} = [];
            if isKey(signaux, double(varargin{1}))
                varargout{1} = signaux(double(varargin{1}));
            end
        case 'simulation'
            modele = char(varargin{1});
            if numel(varargin) > 1
                simulations(modele) = double(varargin{2});
            elseif isKey(simulations, modele)
                varargout{1} = simulations(modele);
            else
                varargout{1} = 0;
            end
        case 'lire'
            varargout{1} = reglages.(varargin{1});
        case 'poser'
            reglages.(varargin{1}) = varargin{2};
            version = version + 1;
        case 'defauts'
            % « clearPreferences » : l'archive, la grille, les curseurs et le
            % nom des passages ; les données et la comparaison restent
            comparaison = reglages.comparaison;
            reglages = reglagesParDefaut();
            reglages.comparaison = comparaison;
            version = version + 1;
        otherwise
            error('MatLibre:sdi:Action', 'Action inconnue : %s.', char(action));
    end
end

function r = reglagesParDefaut()
    r = struct('regle', 'Run <run_index>: <model_name>', 'archiver', true, 'limite', 20, ...
               'grille', [1 1], 'actif', [1 1], 'curseursInspecter', [], 'curseursComparer', [], ...
               'resultat', 0);
end

function k = rangDe(passages, id)
    k = find(cellfun(@(p) double(p.ID) == double(id), passages), 1);
end
