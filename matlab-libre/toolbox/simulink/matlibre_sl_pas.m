function varargout = matlibre_sl_pas(action, nom, varargin)
%MATLIBRE_SL_PAS La simulation de l'éditeur, menée par morceaux.
%   Les boutons « Lancer », « Pause », « Pas suivant » et « Arrêter » de
%   l'éditeur du bureau mènent une simulation qu'on peut interrompre et
%   reprendre. Chaque morceau est un appel à SIM qui repart de l'état de
%   fonctionnement laissé par le précédent (SaveOperatingPoint,
%   LoadInitialState) : enchaînés, les morceaux rendent ce que rendrait
%   une seule simulation. L'état de la simulation en cours est gardé ici,
%   modèle par modèle ; il n'est pas rangé dans le modèle.
%
%   E = MATLIBRE_SL_PAS('avancer',NOM,DUREE) avance de DUREE secondes la
%       simulation du modèle que porte la variable NOM de l'espace de
%       base, en la commençant s'il n'y en a pas, sans dépasser StopTime.
%       DUREE 'pas' avance d'un pas : le pas fixe du modèle, ou son pas
%       maximal, ou, quand ils valent 'auto', (StopTime - StartTime) / 50,
%       ce que la page « Max step size » de Simulink donne pour 'auto' ;
%       le premier pas d'une simulation s'arrête à StartTime.
%       DUREE 'morceau' avance d'un vingtième de la simulation : c'est le
%       pas de « Lancer », qui laisse la pause possible entre deux.
%       Le résultat cumulé est rangé dans resultatSimulink ; à StopTime,
%       les Scopes du modèle le montrent (MATLIBRE_SL_OSCILLO).
%   E = MATLIBRE_SL_PAS('avancer',NOM,DUREE,FIN) prend FIN pour StopTime
%       quand la simulation commence.
%   E = MATLIBRE_SL_PAS('etat',NOM) l'état de la simulation en cours.
%   E = MATLIBRE_SL_PAS('arreter',NOM) l'abandonne ; le résultat cumulé
%       reste dans resultatSimulink.
%
%   E porte les champs actif (une simulation est en cours), t (l'instant
%   atteint), debut, fin (StartTime et StopTime), termine (StopTime est
%   atteint), course (le numéro de la simulation, propre à chacune),
%   morceaux (le nombre d'avancées demandées), erreur (celle du
%   dernier morceau, ou ''), et, pour chaque port de sortie de chaque bloc, ports (son
%   nom, « bloc:numéro », le chemin du bloc pris sous le modèle) et
%   valeurs (sa valeur au dernier pas calculé, écrite comme l'éditeur la
%   montre sur le fil).
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('m'), 'constant', 'c', 'Value', 2);
%      m = add_line(add_block(m, 'integrator', 'x'), 'c', 'x');
%      e = matlibre_sl_pas('avancer', 'm', 1);
%      e.t                                    % 1
%      e.valeurs{strcmp(e.ports, 'x:1')}      % '2'
%      e = matlibre_sl_pas('arreter', 'm');
%
%   Voir aussi SIM, MATLIBRE_SL_OSCILLO.
    persistent courses numero
    if isempty(courses)
        courses = containers.Map();
        numero = 0;
    end
    nom = char(nom);
    switch action
        case 'avancer'
            if isKey(courses, nom)
                s = courses(nom);
            else
                numero = numero + 1;
                s = commencer(nom, varargin(2:end));
                s.course = numero;
            end
            % Un morceau qui échoue est compté, avec son erreur ;
            % l'état de la simulation reste celui du dernier réussi.
            s.morceaux = s.morceaux + 1;
            s.erreur = '';
            try
                s = avancer(s, nom, varargin{1});
            catch err
                s.erreur = err.message;
                courses(nom) = s;
                rethrow(err);
            end
            courses(nom) = s;
            if nargout > 0
                varargout{1} = etatDe(s);
            end
        case 'etat'
            if isKey(courses, nom)
                varargout{1} = etatDe(courses(nom));
            else
                varargout{1} = etatDe([]);
            end
        case 'arreter'
            if isKey(courses, nom)
                remove(courses, nom);
            end
            if nargout > 0
                varargout{1} = etatDe([]);
            end
        otherwise
            error('MatLibre:pas:Action', 'Action inconnue : %s.', char(action));
    end
end

% Une simulation neuve : ses instants, et la correspondance entre les
% blocs et le tampon des valeurs que porte l'état de fonctionnement.
function s = commencer(nom, fin)
    modele = evalin('base', nom);
    config = matlibre_sl_config('lire', modele);
    s = struct();
    s.debut = nombre(config.StartTime);
    s.fin = nombre(config.StopTime);
    if ~isempty(fin)
        s.fin = nombre(fin{1});
    end
    s.t = s.debut;
    s.op = [];
    s.resultat = [];
    s.morceaux = 0;
    s.erreur = '';
    s.pas = (s.fin - s.debut) / 50;
    if strcmpi(matlibre_sl_config('type', config.Solver), 'Fixed-step')
        reglage = config.FixedStep;
    else
        reglage = config.MaxStep;
    end
    if ~(ischar(reglage) && strcmpi(reglage, 'auto'))
        v = nombre(reglage);
        if isfinite(v) && v > 0
            s.pas = v;
        end
    end
    s.c = [];
    try
        s.c = matlibre_sl_compiler(modele, struct('silencieux', true, 'tFinal', 0));
    catch
    end
end

function s = avancer(s, nom, duree)
    if ischar(duree) && strcmp(duree, 'morceau')
        duree = max(s.pas, (s.fin - s.debut) / 20);
    elseif ischar(duree) && isempty(s.op)
        % Le premier pas s'arrête à l'instant initial : « The simulation
        % starts and pauses after calculating values for the first time
        % step in the simulation, which corresponds to the simulation start
        % time » (« Step Through Simulations Using the Simulink Editor »).
        duree = 0;
    elseif ischar(duree)
        duree = s.pas;
    end
    if s.t >= s.fin && ~isempty(s.op)
        return
    end
    cible = min(s.t + duree, s.fin);
    if s.fin - cible < 1e-9 * max(1, abs(s.fin))
        cible = s.fin;
    end
    arguments = {'StopTime', sprintf('%.17g', cible), 'SaveFinalState', 'on', ...
                 'SaveOperatingPoint', 'on'};
    if ~isempty(s.op)
        arguments = [arguments, {'LoadInitialState', 'on', 'InitialState', s.op}];
    end
    r = sim(evalin('base', nom), arguments{:});
    s.op = r.xFinal;
    s.t = cible;
    if isempty(s.resultat)
        s.resultat = r;
    elseif isa(r, 'Simulink.SimulationOutput')
        a = struct(s.resultat);
        b = struct(r);
        s.resultat = Simulink.SimulationOutput(coudre(a, b, numel(a.tout), numel(b.tout)));
    else
        s.resultat = coudre(s.resultat, r, numel(s.resultat.tout), numel(r.tout));
    end
    assignin('base', 'resultatSimulink', s.resultat);
    if s.t >= s.fin
        matlibre_sl_oscillo(s.resultat, evalin('base', nom));
    end
end

% Le résultat d'un morceau, cousu au précédent : ce qui suit le temps
% s'allonge, sans répéter l'instant où le morceau reprend ; le reste est
% celui du dernier morceau.
function a = coudre(a, b, nA, nB)
    if isstruct(b) && isstruct(a) && isequal(size(a), size(b))
        champs = fieldnames(b);
        for k = 1:numel(b)
            for q = 1:numel(champs)
                f = champs{q};
                if isfield(a, f)
                    a(k).(f) = coudre(a(k).(f), b(k).(f), nA, nB);
                else
                    a(k).(f) = b(k).(f);
                end
            end
        end
    elseif (isnumeric(b) || islogical(b)) && (isnumeric(a) || islogical(a)) && ...
           ndims(b) == 2 && size(b, 1) == nB && size(a, 1) == nA && nB >= 1 && ...
           size(a, 2) == size(b, 2)
        a = [a; b(2:end, :)];
    else
        a = b;
    end
end

function e = etatDe(s)
    e = struct('actif', false, 't', 0, 'debut', 0, 'fin', 0, 'termine', false, ...
               'course', 0, 'morceaux', 0, 'erreur', '', 'ports', {{}}, 'valeurs', {{}});
    if isempty(s)
        return
    end
    e.actif = true;
    e.course = s.course;
    e.morceaux = s.morceaux;
    e.erreur = s.erreur;
    e.t = s.t;
    e.debut = s.debut;
    e.fin = s.fin;
    e.termine = s.t >= s.fin;
    if isempty(s.op) || isempty(s.c)
        return
    end
    c = s.c;
    V = [];
    try
        V = s.op.Etat.V;
    catch
    end
    if numel(V) ~= c.nV
        return
    end
    for k = 1:numel(c.chemins)
        chemin = c.chemins{k};
        barre = find(chemin == '/', 1);
        chemin = chemin(barre + 1:end);
        for p = 1:c.nOut(k)
            gp = c.portDebut(k) + p - 1;
            e.ports{end + 1} = sprintf('%s:%d', chemin, p);
            e.valeurs{end + 1} = ecrire(V(c.vA(gp):c.vB(gp)));
        end
    end
end

% Une valeur comme l'étiquette du fil la montre : quatre chiffres
% significatifs, un vecteur entre crochets, abrégé au-delà de quatre.
function t = ecrire(v)
    v = double(v(:)).';
    morceaux = arrayfun(@(x) sprintf('%.4g', x), v(1:min(end, 4)), 'UniformOutput', false);
    if isscalar(v)
        t = morceaux{1};
    elseif numel(v) <= 4
        t = ['[' strjoin(morceaux, ' ') ']'];
    else
        t = ['[' strjoin(morceaux, ' ') ' …] (' num2str(numel(v)) ')'];
    end
end

function v = nombre(v)
    if ischar(v) || isstring(v)
        v = evalin('base', char(v));
    end
    v = double(v);
end
