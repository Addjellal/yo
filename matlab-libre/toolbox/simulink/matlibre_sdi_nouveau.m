function [id, rang, ids] = matlibre_sdi_nouveau(noms, varargin)
%MATLIBRE_SDI_NOUVEAU Crée un passage, de ce que l'appelant a reçu.
%   [ID,RANG,IDS] = MATLIBRE_SDI_NOUVEAU(NOMS,...) prend les arguments de
%   SIMULINK.SDI.CREATERUN ; NOMS porte le nom de la variable de chacun, ''
%   pour une expression. Si l'import échoue, il ne reste pas de passage.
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
    passage = Simulink.sdi.Run(struct('ID', matlibre_sdi_depot('numero'), 'Name', nom));
    rang = matlibre_sdi_depot('ajouter', passage);
    passage.matlibre_poser('RunIndex', rang);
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
