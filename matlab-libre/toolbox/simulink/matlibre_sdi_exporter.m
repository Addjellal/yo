function sorties = matlibre_sdi_exporter(signaux, seul, varargin)
%MATLIBRE_SDI_EXPORTER Rend des signaux de l'inspecteur, ou les écrit.
%   C = MATLIBRE_SDI_EXPORTER(SIGNAUX,false) range les signaux de la
%   cellule SIGNAUX dans un Simulink.SimulationData.Dataset — des passages
%   y font chacun un élément —, que porte la cellule C ;
%   C = MATLIBRE_SDI_EXPORTER({S},true) y met les valeurs du seul S.
%   MATLIBRE_SDI_EXPORTER(...,DEBUT,FIN) ne garde que cet intervalle, et
%   MATLIBRE_SDI_EXPORTER(...,'To','file','Filename',F) écrit le résultat
%   dans un fichier .mat, sous le nom data ; C est alors vide. C est ainsi
%   le varargout de l'appelant.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      r = Simulink.sdi.Run.create('Essai', 'vars', ts);
%      d = matlibre_sdi_exporter(r.matlibre_signaux, false);
%      d{1}{1}.Name                  % 'a'
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.EXPORTRUN, SIMULINK.SDI.RUN.
    sorties = {};
    intervalle = [-Inf Inf];
    if ~isempty(varargin) && isnumeric(varargin{1})
        if numel(varargin) < 2 || ~isnumeric(varargin{2}) || ~(varargin{1} < varargin{2}) || ...
           varargin{1} < 0
            error('MatLibre:sdi:Intervalle', ...
                  'The start time must be a nonnegative scalar, less than the end time.');
        end
        intervalle = [double(varargin{1}), double(varargin{2})];
        varargin = varargin(3:end);
    end
    vers = 'variable';
    fichier = '';
    for k = 1:2:numel(varargin)
        nom = lower(char(varargin{k}));
        if k == numel(varargin)
            error('MatLibre:sdi:Option', 'Option ''%s'' has no value.', nom);
        end
        switch nom
            case 'to'
                vers = lower(char(varargin{k + 1}));
            case 'filename'
                fichier = char(varargin{k + 1});
            otherwise
                error('MatLibre:sdi:Option', ...
                      'MatLibre does not support the export option ''%s''.', char(varargin{k}));
        end
    end
    if seul
        data = couper(signaux{1}.Values, intervalle);
    else
        data = ranger(signaux, intervalle);
    end
    if strcmp(vers, 'variable')
        sorties = {data};
        return
    end
    if ~strcmp(vers, 'file')
        error('MatLibre:sdi:Option', 'The ''To'' option must be "variable" or "file".');
    end
    if ~seul && numel(signaux) == 1 && isa(signaux{1}, 'Simulink.sdi.Signal')
        data = couper(signaux{1}.Values, intervalle);   % un seul signal s'écrit nu
    end
    if isempty(fichier)
        error('MatLibre:sdi:Option', 'Exporting to a file needs the ''Filename'' option.');
    end
    [~, ~, extension] = fileparts(fichier);
    if isempty(extension)
        fichier = [fichier '.mat'];
    elseif ~strcmpi(extension, '.mat')
        error('MatLibre:sdi:Fichier', ...
              ['MatLibre exports from the Simulation Data Inspector to MAT files only, ' ...
               'not ''%s''.'], fichier);
    end
    save(fichier, 'data');
end

% Des signaux, et des passages, dans un Dataset.
function data = ranger(signaux, intervalle)
    data = Simulink.SimulationData.Dataset;
    for k = 1:numel(signaux)
        s = signaux{k};
        if isa(s, 'Simulink.sdi.Run')
            % « a Dataset with one element per run »
            data = addElement(data, ranger(s.matlibre_signaux, intervalle), s.Name);
            continue
        end
        element = Simulink.SimulationData.Signal;
        element.Name = s.Name;
        element.BlockPath = s.FullBlockPath;
        if ~isempty(s.PortIndex)
            element.PortIndex = s.PortIndex;
        end
        element.Values = couper(s.Values, intervalle);
        data = addElement(data, element);
    end
end

function v = couper(v, intervalle)
    if isstruct(v)
        for champ = fieldnames(v).'
            v.(champ{1}) = couper(v.(champ{1}), intervalle);
        end
        return
    end
    garde = v.Time >= intervalle(1) & v.Time <= intervalle(2);
    if all(garde)
        return
    end
    source = v;
    if source.IsTimeFirst
        donnees = source.Data(garde, :);
    else
        donnees = source.Data(:, :, garde);
    end
    v = timeseries(donnees, source.Time(garde), 'Name', source.Name);
    v.DataInfo = source.DataInfo;
end
