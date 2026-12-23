function [resultats, arret] = matlibre_sdi_comparer(paires, options, globales)
%MATLIBRE_SDI_COMPARER Compare des paires de signaux de l'inspecteur.
%   [R,ARRET] = MATLIBRE_SDI_COMPARER(PAIRES,OPTIONS,GLOBALES) compare chaque
%   paire de la structure PAIRES (champs Un, Deux et Par), sous les options
%   de SIMULINK.SDI.COMPARERUNS. GLOBALES porte les tolérances globales, []
%   pour s'en tenir à celles des signaux. R est une cellule de
%   SIMULINK.SDI.DIFFSIGNALRESULT ; ARRET est celui qui a arrêté la
%   comparaison, [] si elle est allée au bout.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      ts = timeseries([1; 2], [0 1], 'Name', 'a');
%      r = Simulink.sdi.Run.create('Essai', 'vars', ts);
%      s = getSignalByIndex(r, 1);
%      o = struct('DataType', '', 'Time', '', 'StartStop', '', 'Units', '', ...
%                 'StopOnFirstMismatch', '', 'ExpandChannels', true);
%      d = matlibre_sdi_comparer(struct('Un', s, 'Deux', s, 'Par', ''), o, []);
%      char(d{1}.Status)             % 'WithinTolerance'
%      Simulink.sdi.deleteRun(r.ID);
%
%   Voir aussi SIMULINK.SDI.COMPARERUNS, SIMULINK.SDI.COMPARESIGNALS.
    options = verifier(options);
    taches = {};
    for k = 1:numel(paires)
        taches = [taches, detailler(paires(k), options, globales)]; %#ok<AGROW>
    end
    n = numel(taches);
    resultats = cell(1, n);
    arret = [];
    metadonnees = {'Unaligned', 'UnitsMismatch', 'DataTypeMismatch', 'TimeMismatch', ...
                   'StartStopMismatch'};
    if ~isempty(options.StopOnFirstMismatch)
        % un signal sans pendant arrête tout, avant même de comparer
        for k = 1:n
            if strcmp(taches{k}.issue, 'Unaligned')
                arret = rendre(taches{k}, 'Unaligned');
                break
            end
        end
    end
    for k = 1:n
        if ~isempty(taches{k}.issue)
            resultats{k} = rendre(taches{k}, taches{k}.issue);
        elseif ~isempty(arret)
            resultats{k} = rendre(taches{k}, 'Canceled');
        else
            resultats{k} = comparer(taches{k}, options);
        end
        if isempty(arret) && ~isempty(options.StopOnFirstMismatch)
            issue = char(resultats{k}.Status);
            if any(strcmp(issue, metadonnees)) || ...
               (strcmpi(options.StopOnFirstMismatch, 'any') && strcmp(issue, 'OutOfTolerance'))
                arret = resultats{k};
            end
        end
    end
end

function o = verifier(o)
    for nom = {'DataType', 'Time', 'StartStop'}
        o.(nom{1}) = choix(o.(nom{1}), nom{1}, {'MustMatch'});
    end
    o.Units = choix(o.Units, 'Units', {'Ignore'});
    o.StopOnFirstMismatch = choix(o.StopOnFirstMismatch, 'StopOnFirstMismatch', ...
                                  {'Metadata', 'Any'});
    if ~((islogical(o.ExpandChannels) || isnumeric(o.ExpandChannels)) && ...
         isscalar(o.ExpandChannels))
        error('MatLibre:sdi:Valeur', 'The ''ExpandChannels'' option must be true or false.');
    end
end

function v = choix(v, nom, admis)
    if isempty(v)
        v = '';
        return
    end
    if ~(ischar(v) || isstring(v)) || ~any(strcmpi(char(v), admis))
        error('MatLibre:sdi:Valeur', 'The ''%s'' option must be "%s".', nom, ...
              strjoin(admis, '" or "'));
    end
    v = char(v);
end

% Ce qu'il y a à comparer pour une paire : une tâche par signal scalaire.
% Un bus donne ses éléments, un vecteur ses canaux, un complexe ses deux
% parties. ISSUE est déjà connue quand il n'y a rien à calculer.
function taches = detailler(paire, options, globales)
    a = paire.Un;
    b = paire.Deux;
    t = struct('nom', a.Name, 'par', paire.Par, 'a', a, 'b', [], 'serieA', a.matlibre_serie, ...
               'serieB', [], 'tolerances', tolerancesDe(a, globales), 'issue', '');
    if isempty(b)
        t.issue = 'Unaligned';
        taches = {t};
        return
    end
    t.b = b;
    t.serieB = b.matlibre_serie;
    composes = {a.matlibre_genre, b.matlibre_genre};
    if any(strcmp(composes, 'bus')) || any(strcmp(composes, 'canaux')) || ...
       any(strcmp(composes, 'complexe'))
        if ~strcmp(composes{1}, composes{2})
            t.issue = 'Unsupported';
            taches = {t};
            return
        end
        taches = {};
        enfants = b.matlibre_enfants;
        noms = cellfun(@(e) partDe(e), enfants, 'UniformOutput', false);
        for k = 1:numel(a.matlibre_enfants)
            e = a.matlibre_enfants{k};
            j = find(strcmp(noms, partDe(e)), 1);
            pendant = [];
            if ~isempty(j)
                pendant = enfants{j};
            end
            suite = detailler(struct('Un', e, 'Deux', pendant, 'Par', paire.Par), options, ...
                              globales);
            if strcmp(composes{1}, 'complexe') && ~e.OverrideGlobalTol
                % celles du signal, tant que sa partie n'a pas les siennes
                suite{1}.tolerances = t.tolerances;
            end
            taches = [taches, suite]; %#ok<AGROW>
        end
        return
    end
    if prod(a.Dimensions) == 1 && prod(b.Dimensions) == 1
        taches = separer(t);
        return
    end
    if ~options.ExpandChannels || prod(a.Dimensions) ~= prod(b.Dimensions)
        t.issue = 'Unsupported';
        taches = {t};
        return
    end
    un = matlibre_sdi_canaux('series', a);
    deux = matlibre_sdi_canaux('series', b);
    taches = {};
    for k = 1:numel(un)
        canal = t;
        canal.nom = un(k).Name;
        canal.serieA = un(k).Serie;
        canal.serieB = deux(k).Serie;
        taches = [taches, separer(canal)]; %#ok<AGROW>
    end
end

% La tâche d'un canal, ou, s'il est complexe, celles de ses deux parties :
% un signal complexe de plusieurs canaux n'a pas d'enfants qui les portent.
function taches = separer(t)
    complexes = strcmp({t.a.Complexity, t.b.Complexity}, 'complex');
    if ~any(complexes)
        taches = {t};
        return
    end
    if ~all(complexes)
        t.issue = 'Unsupported';
        taches = {t};
        return
    end
    taches = {t, t};
    parties = {@real, @imag};
    noms = {' (real)', ' (imag)'};
    for k = 1:2
        taches{k}.nom = [t.nom, noms{k}];
        taches{k}.serieA = timeseries(parties{k}(t.serieA.Data), t.serieA.Time);
        taches{k}.serieB = timeseries(parties{k}(t.serieB.Data), t.serieB.Time);
    end
end

% Ce qui distingue un enfant de ses frères.
function n = partDe(e)
    if ~isempty(e.Channel)
        n = mat2str(e.Channel);
    else
        n = e.matlibre_nomPropre;
    end
end

function t = tolerancesDe(signal, globales)
    if isempty(globales) || signal.OverrideGlobalTol
        t = [signal.AbsTol, signal.RelTol, signal.TimeTol];
    else
        t = [globales.AbsTol, globales.RelTol, globales.TimeTol];
    end
end

function r = rendre(tache, issue)
    d = struct();
    d.Name = tache.nom;
    d.Status = Simulink.sdi.ComparisonSignalStatus(issue);
    d.AlignBy = tache.par;
    d.SignalID1 = tache.a.ID;
    if ~isempty(tache.b)
        d.SignalID2 = tache.b.ID;
    end
    d.matlibre_tolerances = tache.tolerances;
    if isfield(tache, 'calcul')
        for nom = fieldnames(tache.calcul).'
            d.(nom{1}) = tache.calcul.(nom{1});
        end
    end
    r = Simulink.sdi.DiffSignalResult(d);
end

function r = comparer(t, options)
    ya = t.serieA.Data(:);
    yb = t.serieB.Data(:);
    ta = double(t.serieA.Time(:));
    tb = double(t.serieB.Time(:));
    ua = t.a.StoredUnits;
    ub = t.b.StoredUnits;
    if isempty(ta) || isempty(tb)
        r = rendre(t, 'Empty');
        return
    end
    if any(strcmp(class(ya), {'int64', 'uint64'})) || any(strcmp(class(yb), {'int64', 'uint64'}))
        r = rendre(t, 'Unsupported');
        return
    end
    if isempty(options.Units) && ~isempty(ua) && ~isempty(ub) && ~strcmp(ua, ub)
        r = rendre(t, 'UnitsMismatch');
        return
    end
    if ~isempty(options.DataType) && ~strcmp(class(ya), class(yb))
        r = rendre(t, 'DataTypeMismatch');
        return
    end
    if ~isempty(options.StartStop) && (ta(1) ~= tb(1) || ta(end) ~= tb(end))
        r = rendre(t, 'StartStopMismatch');
        return
    end
    if ~isempty(options.Time) && ~isequal(ta, tb)
        r = rendre(t, 'TimeMismatch');
        return
    end
    numerique = isnumeric(ya) && isnumeric(yb);
    [ta, ya] = sansReprise(ta, double(ya));
    [tb, yb] = sansReprise(tb, double(yb));
    debut = max(ta(1), tb(1));
    fin = min(ta(end), tb(end));
    if strcmp(t.a.SyncMethod, 'intersection')
        temps = intersect(ta, tb);
    else
        temps = union(ta, tb);
    end
    temps = temps(temps >= debut & temps <= fin);
    temps = temps(:);
    if isempty(temps)
        r = rendre(t, 'EmptySynced');
        return
    end
    methode = t.a.InterpMethod;
    ya = aux(ta, ya, temps, methode);
    yb = aux(tb, yb, temps, methode);
    [bas, haut] = bande(temps, ya, t.tolerances, numerique);
    ecart = yb - ya;
    egaux = isnan(ya) & isnan(yb) | ya == yb;     % deux infinis de même signe aussi
    ecart(egaux) = 0;
    dedans = egaux | (yb >= bas & yb <= haut);
    calcul = struct();
    calcul.MaxDifference = max(abs(ecart));
    calcul.Sync1 = timeseries(ya, temps, 'Name', t.nom);
    calcul.Sync2 = timeseries(yb, temps, 'Name', t.b.Name);
    calcul.Diff = timeseries(ecart, temps, 'Name', t.nom);
    calcul.matlibre_bande = [bas, haut];
    t.calcul = calcul;
    if all(dedans)
        r = rendre(t, 'WithinTolerance');
    else
        r = rendre(t, 'OutOfTolerance');
    end
end

% À un instant répété — un passage par zéro —, la dernière valeur compte.
function [t, y] = sansReprise(t, y)
    garde = [diff(t) > 0; true];
    t = t(garde);
    y = y(garde);
end

% Les valeurs d'un signal aux INSTANTS, tous dans son intervalle.
function v = aux(t, y, instants, methode)
    if numel(t) == 1
        v = repmat(y, numel(instants), 1);
        return
    end
    if strcmp(methode, 'linear')
        v = interp1(t, y, instants, 'linear');
        [present, ou] = ismember(instants, t);
        v(present) = y(ou(present));        % un point du signal reste ce qu'il est
    else
        v = interp1(t, y, instants, 'previous');
    end
    v = v(:);
end

% La bande de tolérance autour de la référence Y. TimeTol passe la première
% : elle remplace la référence par le plus petit et le plus grand de ses
% points à moins de TimeTol ; AbsTol et RelTol s'y ajoutent ensuite.
function [bas, haut] = bande(t, y, tolerances, numerique)
    bas = y;
    haut = y;
    if tolerances(3) > 0
        [bas, haut] = extremes(t, y, tolerances(3));
    end
    if numerique
        haut = haut + max(tolerances(1), tolerances(2) * abs(haut));
        bas = bas - max(tolerances(1), tolerances(2) * abs(bas));
    end
end

% Le plus petit et le plus grand Y sur [t-tol, t+tol], en chaque instant :
% des tables d'extrêmes sur 1, 2, 4... points, où deux lectures suffisent.
function [bas, haut] = extremes(t, y, tol)
    n = numel(t);
    marge = 4 * eps(max(abs(t)) + tol);     % le bord compte, à l'arrondi près
    premier = rangs(t, t - tol - marge) + 1;
    dernier = max(rangs(t, t + tol + marge), premier);
    bas = y;
    haut = y;
    largeur = dernier - premier + 1;
    minimums = y;
    maximums = y;
    taille = 1;
    while true
        ici = find(largeur >= taille & largeur < 2 * taille);
        i = premier(ici);
        j = dernier(ici) - taille + 1;
        bas(ici) = min(minimums(i), minimums(j));
        haut(ici) = max(maximums(i), maximums(j));
        if 2 * taille > max(largeur)
            break
        end
        fin = (1:n - 2 * taille + 1).';
        minimums = min(minimums(fin), minimums(fin + taille));
        maximums = max(maximums(fin), maximums(fin + taille));
        taille = 2 * taille;
    end
end

% Combien d'instants de T, croissant, ne dépassent pas chacun des SEUILS.
function k = rangs(t, seuils)
    n = numel(t);
    [~, ordre] = sort([t; seuils]);         % tri stable : T passe devant à égalité
    estT = ordre <= n;
    cumul = cumsum(estT);
    k = zeros(n, 1);
    k(ordre(~estT) - n) = cumul(~estT);
end
