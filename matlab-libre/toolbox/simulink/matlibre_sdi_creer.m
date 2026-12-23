function signal = matlibre_sdi_creer(passage, nom, valeurs, infos)
%MATLIBRE_SDI_CREER Ajoute un signal à un passage de l'inspecteur.
%   S = MATLIBRE_SDI_CREER(PASSAGE,NOM,VALEURS,INFOS) range dans le
%   SIMULINK.SDI.RUN PASSAGE un signal de nom NOM. VALEURS est une
%   timeseries, ou une structure de timeseries — un bus, qui peut en porter
%   d'autres. INFOS donne, par leur nom, les propriétés qui se savent :
%   Domain, Model, BlockPath, PortIndex, SampleTime, InterpMethod,
%   DataSource... S est le signal, un SIMULINK.SDI.SIGNAL.
%
%   Un bus porte ses éléments dans Children, nommés « bus.élément » ; un
%   signal complexe, ses parties réelle et imaginaire. Un signal de moins
%   de quatre canaux s'éclate aussitôt, « because it contains fewer than
%   four channels » (page expand de MathWorks).
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      r = Simulink.sdi.Run.create('Essai');
%      ts = timeseries([1 2; 3 4], [0 1]);
%      s = matlibre_sdi_creer(r, 'v', ts, struct());
%      s.Children(2).Name            % 'v(2)'
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.CREATERUN, SIMULINK.SDI.SIGNAL.
    couleur = numel(matlibre_sdi_arbre(passage.matlibre_signaux, true));
    signal = creer(passage.ID, nom, '', valeurs, infos, couleur);
    passage.matlibre_poser('matlibre_signaux', [passage.matlibre_signaux, {signal}]);
end

function signal = creer(idPassage, nom, nomPropre, valeurs, infos, couleur)
    d = infos;
    d.RunID = idPassage;
    d.Name = nom;
    d.nomPropre = nomPropre;
    if isfield(d, 'BlockPath') && ~isempty(d.BlockPath)
        if ~isfield(d, 'FullBlockPath')
            d.FullBlockPath = d.BlockPath;
        end
        morceaux = strsplit(d.BlockPath, '/');
        d.BlockName = morceaux{end};
    end
    if isstruct(valeurs)
        d.ID = matlibre_sdi_depot('numero');
        d.genre = 'bus';
        d.DataType = '';
        d.enfants = {};
        for champ = fieldnames(valeurs).'
            suite = infos;
            for source = {'TimeSource', 'DataSource'}
                if isfield(infos, source{1}) && ~isempty(infos.(source{1}))
                    suite.(source{1}) = [infos.(source{1}), '.', champ{1}];
                end
            end
            rang = couleur + numel(matlibre_sdi_arbre(d.enfants, true));
            d.enfants{end + 1} = creer(idPassage, [nom, '.', champ{1}], champ{1}, ...
                                       valeurs.(champ{1}), suite, rang);
        end
        signal = Simulink.sdi.Signal(d);
        matlibre_sdi_depot('inscrire', signal);
        return
    end
    if ~isa(valeurs, 'timeseries')
        error('MatLibre:sdi:Donnee', ...
              ['The data of signal ''%s'' cannot be shown: a signal is a timeseries, or a ' ...
               'structure of timeseries.'], nom);
    end
    if isstring(valeurs.Data) || iscell(valeurs.Data)
        error('MatLibre:sdi:Donnee', ...
              'The Simulation Data Inspector of MatLibre does not hold text signals (''%s'').', ...
              nom);
    end
    d.ID = matlibre_sdi_depot('numero');
    d.serie = valeurs;
    d.DataType = class(valeurs.Data);
    d.Dimensions = dimensionsDe(valeurs);
    if ~isfield(d, 'StoredUnits')
        d.StoredUnits = '';
        if isfield(valeurs.DataInfo, 'Units') && ischar(valeurs.DataInfo.Units)
            d.StoredUnits = valeurs.DataInfo.Units;
        end
    end
    if ~isfield(d, 'DisplayUnits')
        d.DisplayUnits = d.StoredUnits;
    end
    if ~isfield(d, 'InterpMethod')
        d.InterpMethod = 'linear';
        if isfield(valeurs.DataInfo, 'Interpolation') && ...
           strcmpi(char(valeurs.DataInfo.Interpolation), 'zoh')
            d.InterpMethod = 'zoh';
        end
    end
    if ~isfield(d, 'LineColor')
        d.LineColor = matlibre_sdi_couleur(couleur);
    end
    if isnumeric(valeurs.Data) && ~isreal(valeurs.Data)
        d.Complexity = 'complex';
        if prod(d.Dimensions) == 1
            d.genre = 'complexe';
            d.enfants = parties(d, valeurs);
        end
    end
    signal = Simulink.sdi.Signal(d);
    matlibre_sdi_depot('inscrire', signal);
    canaux = prod(d.Dimensions);
    if canaux > 1 && canaux < 4
        % le signal éclaté est un groupe, qu'on rend à sa place
        signal = matlibre_sdi_canaux('grouper', signal);
    end
end

% Les parties réelle et imaginaire d'un signal complexe.
function enfants = parties(d, valeurs)
    noms = {'(real)', '(imag)'};
    donnees = {real(valeurs.Data), imag(valeurs.Data)};
    enfants = cell(1, 2);
    d = rmfield(d, intersect(fieldnames(d), {'enfants', 'Complexity'}));
    d.genre = 'partie';
    nom = d.Name;
    for k = 1:2
        d.ID = matlibre_sdi_depot('numero');
        d.Name = [nom, ' ', noms{k}];
        d.nomPropre = noms{k};
        d.serie = timeseries(donnees{k}, valeurs.Time);
        d.serie.DataInfo = valeurs.DataInfo;
        enfants{k} = Simulink.sdi.Signal(d);
        matlibre_sdi_depot('inscrire', enfants{k});
    end
end

% Les dimensions d'un échantillon : 1, [1 w] ou [m n].
function d = dimensionsDe(serie)
    taille = size(serie.Data);
    if serie.IsTimeFirst
        d = taille(2:end);
        if numel(d) == 1 && d > 1
            d = [1 d];
        end
    elseif numel(serie.Time) == 1 && numel(taille) == 2
        d = taille;
    else
        d = taille(1:end - 1);
    end
    if prod(d) == 1
        d = 1;
    end
end
