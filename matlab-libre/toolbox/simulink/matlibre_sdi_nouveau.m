function [id, rang, ids] = matlibre_sdi_nouveau(noms, varargin)
%MATLIBRE_SDI_NOUVEAU Crée un passage, de ce que l'appelant a reçu.
%   [ID,RANG,IDS] = MATLIBRE_SDI_NOUVEAU(NOMS,...) prend les arguments de
%   SIMULINK.SDI.CREATERUN ; NOMS porte le nom de la variable de chacun, ''
%   pour une expression. Un fichier de plusieurs passages en crée autant :
%   ID et RANG sont alors des colonnes, « a vector when a file contains
%   several runs » (page createRun de MathWorks). Si l'import échoue, il ne
%   reste pas de passage.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      id = matlibre_sdi_nouveau({''}, 'Essai');
%      Simulink.sdi.getRun(id).Name             % 'Essai'
%      Simulink.sdi.deleteRun(id);
%
%   Voir aussi SIMULINK.SDI.CREATERUN, SIMULINK.SDI.RUN.
    nom = '';
    suite = {};
    if ~isempty(varargin)
        if ischar(varargin{1}) || (isstring(varargin{1}) && isscalar(varargin{1}))
            nom = char(varargin{1});
            suite = varargin(2:end);
            noms = noms(2:end);
        elseif numel(varargin) == 1
            nom = noms{1};
            if isa(varargin{1}, 'timeseries') && ~isempty(varargin{1}.Name) && ...
               ~strcmp(varargin{1}.Name, 'unnamed')
                nom = char(varargin{1}.Name);
            end
            suite = {'vars', varargin{1}};
            noms = {'', noms{1}};
        else
            error('MatLibre:sdi:Forme', 'The first argument must be the name of the run.');
        end
    end
    if ~isempty(suite) && (ischar(suite{1}) || isstring(suite{1})) && ...
       strcmpi(char(suite{1}), 'file') && numel(suite) > 1
        [titres, contenus, sources] = passagesDuFichier(suite{2});
        if ~isempty(contenus)
            [id, rang, ids] = creerTous(nom, titres, contenus, sources);
            return
        end
    end
    [passage, rang] = creer(nom);
    id = passage.ID;
    ids = zeros(0, 1, 'int32');
    if isempty(suite)
        return
    end
    try
        ids = matlibre_sdi_importer(passage, '-noms', noms, suite{:});
    catch echec
        matlibre_sdi_depot('retirer', id);
        rethrow(echec);
    end
end

function [passage, rang] = creer(nom)
    passage = Simulink.sdi.Run(struct('ID', matlibre_sdi_depot('numero'), 'Name', nom));
    [rang, numero] = matlibre_sdi_depot('ajouter', passage);
    passage.matlibre_poser('RunIndex', numero);
end

% Un passage par Dataset du fichier, chacun sous son nom, NOM à défaut.
function [id, rang, ids] = creerTous(nom, titres, contenus, sources)
    n = numel(contenus);
    id = zeros(n, 1, 'int32');
    rang = zeros(n, 1, 'int32');
    ids = zeros(0, 1, 'int32');
    try
        for k = 1:n
            titre = titres{k};
            if isempty(titre)
                titre = nom;
            end
            [passage, rang(k)] = creer(titre);
            id(k) = passage.ID;
            ids = [ids; matlibre_sdi_importer(passage, 'namevalue', sources(k), ...
                                              contenus(k))]; %#ok<AGROW>
        end
    catch echec
        for k = 1:nnz(id)
            matlibre_sdi_depot('retirer', id(k));
        end
        rethrow(echec);
    end
end

% Les passages que porte un fichier .mat : les éléments d'un Dataset qui ne
% contient que des Dataset, comme SIMULINK.SDI.EXPORTRUN en écrit pour
% plusieurs passages. Vide pour tout autre fichier.
function [titres, contenus, sources] = passagesDuFichier(fichier)
    titres = {};
    contenus = {};
    sources = {};
    v = matlibre_sdi_importer('lire', fichier);
    noms = fieldnames(v);
    if numel(noms) ~= 1 || ~isa(v.(noms{1}), 'Simulink.SimulationData.Dataset')
        return
    end
    v = v.(noms{1});
    lus = cell(1, v.numElements);
    for k = 1:numel(lus)
        lus{k} = v.getElement(k);
        if ~isa(lus{k}, 'Simulink.SimulationData.Dataset')
            return
        end
        sources{k} = sprintf('%s{%d}', noms{1}, k);
    end
    contenus = lus;
    titres = v.getElementNames();
end
