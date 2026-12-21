function varargout = matlibre_sl_pas(action, nom, varargin)
%MATLIBRE_SL_PAS La simulation de l'éditeur, que l'on suspend et reprend.
%   Les boutons « Simuler », « Pause », « Pas suivant » et « Arrêter » de
%   l'éditeur du bureau mènent une simulation qu'on peut interrompre et
%   reprendre. C'est une simulation, et une seule : SIM la suspend entre
%   deux pas et la reprend avec tout l'état du solveur. Ses pas, son
%   résultat, ses rappels InitFcn, StartFcn et StopFcn sont donc ceux de
%   SIM(MODELE), quelle que soit la façon dont on l'a découpée. Elle est
%   gardée ici, modèle par modèle ; elle n'est pas rangée dans le modèle.
%
%   E = MATLIBRE_SL_PAS('avancer',NOM,DUREE) avance la simulation du
%       modèle que porte la variable NOM de l'espace de base, en la
%       commençant s'il n'y en a pas, jusqu'au premier pas qui atteint
%       DUREE secondes de plus, sans dépasser StopTime.
%       DUREE 'pas' avance d'un pas du solveur ; le premier pas d'une
%       simulation s'arrête à StartTime. DUREE 'morceau', le pas de
%       « Simuler », avance d'un vingtième de la simulation, et de mille
%       pas au plus : la pause reste possible entre deux morceaux, même
%       quand StopTime vaut Inf.
%       À la fin — StopTime, ou un bloc Stop Simulation —, le résultat
%       est rangé dans resultatSimulink et les Scopes du modèle le
%       montrent (MATLIBRE_SL_OSCILLO). Sauf après un 'morceau', le
%       résultat partiel l'est aussi.
%       StopTime peut changer en cours de route. Le reste du modèle, non :
%       s'il a changé, la simulation en cours s'arrête et une autre
%       commence.
%   E = MATLIBRE_SL_PAS('avancer',NOM,DUREE,FIN,JETON) prend FIN pour
%       StopTime quand la simulation commence ; [] : celui du modèle.
%       JETON, un nombre, est rendu par 'etat' : l'éditeur y reconnaît la
%       réponse à sa demande, même quand elle échoue.
%   E = MATLIBRE_SL_PAS('relever',NOM) range dans resultatSimulink, dans
%       les variables des blocs To Workspace et dans leurs fichiers ce
%       que la simulation a relevé jusqu'ici, comme Simulink à la pause :
%       « the simulation writes logged data to the workspace and to
%       logging files » (« Run Simulations Interactively »).
%   E = MATLIBRE_SL_PAS('etat',NOM) l'état de la simulation en cours.
%   E = MATLIBRE_SL_PAS('arreter',NOM) l'arrête là où elle en est :
%       StopFcn, et le résultat dans resultatSimulink.
%
%   E porte les champs actif (une simulation est en cours, ou finie et
%   encore lisible), t (l'instant du dernier pas calculé), debut, fin
%   (StartTime et StopTime), termine (elle est allée à son terme), course
%   (le numéro de la simulation, propre à chacune), morceaux (le nombre
%   d'avancées qu'elle a faites), jeton (celui de la dernière demande),
%   erreur (celle de la dernière demande, ou ''), et, pour chaque port de
%   sortie de chaque bloc, ports (son nom, « bloc:numéro », le chemin du
%   bloc pris sous le modèle) et valeurs (sa valeur au dernier pas calculé,
%   écrite comme l'éditeur la montre sur le fil). Une erreur met fin à la
%   simulation : actif est alors faux.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = add_block(new_system('m'), 'constant', 'c', 'Value', 2);
%      m = add_line(add_block(m, 'integrator', 'x'), 'c', 'x');
%      m = set_param(m, 'Solver', 'ode4', 'FixedStep', 0.1);
%      e = matlibre_sl_pas('avancer', 'm', 1);
%      e.t                                    % 1
%      e.valeurs{strcmp(e.ports, 'x:1')}      % '2'
%      e = matlibre_sl_pas('arreter', 'm');
%
%   Voir aussi SIM, MATLIBRE_SL_OSCILLO.
    persistent courses demandes numero
    if isempty(courses)
        courses = containers.Map();
        demandes = containers.Map();
        numero = 0;
    end
    nom = char(nom);
    e = [];
    switch action
        case 'avancer'
            fin = [];
            demande = struct('jeton', 0, 'erreur', 'interrompue', 't', 0);
            if numel(varargin) >= 2
                fin = varargin{2};
            end
            if numel(varargin) >= 3
                demande.jeton = double(varargin{3});
            end
            % La simulation sort de la table pendant qu'elle avance : une
            % erreur, ou Ctrl+C, la laisse à mi-pas, et elle ne se reprend
            % plus. La demande, elle, a sa réponse dans tous les cas.
            s = [];
            if isKey(courses, nom)
                s = courses(nom);
                demande.t = s.t;
                remove(courses, nom);
            end
            demandes(nom) = demande;
            intacte = s;
            try
                modele = evalin('base', nom);
                if ~isempty(s) && ~memeModele(s, modele)
                    intacte = [];
                    clore(s);
                    s = [];
                end
                neuve = isempty(s);
                if neuve
                    numero = numero + 1;
                    s = commencer(modele, fin);
                    s.course = numero;
                else
                    s = prolonger(s, modele);
                end
                intacte = [];
                s = avancer(s, varargin{1}, neuve);
                s = retenirModele(s, nom, modele);
            catch err
                % Une erreur d'avant le premier calcul — un StopTime qui ne
                % s'évalue pas — laisse la simulation où elle en était.
                if ~isempty(intacte)
                    courses(nom) = intacte;
                end
                demande.erreur = err.message;
                demandes(nom) = demande;
                rethrow(err);
            end
            s.morceaux = s.morceaux + 1;
            demande.erreur = '';
            demandes(nom) = demande;
            courses(nom) = s;
            e = etatDe(s);
        case 'relever'
            if isKey(courses, nom)
                s = courses(nom);
                if ~s.conclue
                    assignin('base', 'resultatSimulink', sim(s, 'relever'));
                end
                e = etatDe(s);
            end
        case 'etat'
            if isKey(courses, nom)
                e = etatDe(courses(nom));
            end
        case 'arreter'
            if isKey(courses, nom)
                s = courses(nom);
                remove(courses, nom);
                clore(s);
            end
        otherwise
            error('MatLibre:pas:Action', 'Action inconnue : %s.', char(action));
    end
    if nargout > 0
        if isempty(e)
            e = etatDe([]);
        end
        if isKey(demandes, nom)
            demande = demandes(nom);
            e.jeton = demande.jeton;
            e.erreur = demande.erreur;
            if ~e.actif
                e.t = demande.t;
            end
        end
        varargout{1} = e;
    end
end

% Une simulation neuve, à son premier instant.
function s = commencer(modele, fin)
    reglages = {};
    if ~isempty(fin)
        reglages = {'StopTime', fin};
    end
    s = sim(struct('suspendue', []), 'ouvrir', modele, reglages);
    s.morceaux = 0;
    s.conclue = false;
end

% Le modèle tel que ce morceau le laisse, auquel se compare celui du
% suivant. InitFcn, StartFcn ou un bloc peuvent le régler : ce n'est pas
% l'utilisateur qui l'a changé, et la simulation continue avec celui
% qu'elle a lu en partant, comme SIM.
function s = retenirModele(s, nom, modele)
    try
        modele = evalin('base', nom);
    catch
        % effacé en route : le dernier connu
    end
    s.reference = modele;
    config = matlibre_sl_config('lire', modele);
    s.stopTime = config.StopTime;
end

% StopTime se change pendant la simulation : « Modify some configuration
% parameters, including the stop time » (« Run Simulations Interactively »).
function s = prolonger(s, modele)
    config = matlibre_sl_config('lire', modele);
    if s.conclue || isequal(config.StopTime, s.stopTime)
        return
    end
    s = sim(s, 'fin', config.StopTime);
    s.stopTime = config.StopTime;
end

function s = avancer(s, duree, neuve)
    if s.conclue
        return
    end
    if ischar(duree) && strcmp(duree, 'morceau')
        s = sim(s, 'avancer', s.t + (s.tFinal - s.tDebut) / 20, 1000);
    elseif ischar(duree)
        % Le premier pas s'arrête à l'instant initial : « The simulation
        % starts and pauses after calculating values for the first time
        % step in the simulation, which corresponds to the simulation start
        % time » (« Step Through Simulations Using the Simulink Editor ») ;
        % les suivants, « by one time step ».
        if ~neuve
            s = sim(s, 'avancer', Inf, 1);
        end
    else
        s = sim(s, 'avancer', s.t + double(duree), Inf);
    end
    if s.finie
        resultat = sim(s, 'achever');
        s.conclue = true;
        assignin('base', 'resultatSimulink', resultat);
        matlibre_sl_oscillo(resultat, s.modele);
    elseif ~(ischar(duree) && strcmp(duree, 'morceau'))
        assignin('base', 'resultatSimulink', sim(s, 'relever'));
    end
end

% L'arrêt avant le terme : StopFcn, et le résultat jusque-là. Une erreur de
% StopFcn ne retient pas ce qui suit l'arrêt — la modification du modèle
% qui l'a demandé — : elle devient un avertissement.
function clore(s)
    if s.conclue
        return
    end
    try
        assignin('base', 'resultatSimulink', sim(s, 'achever'));
    catch err
        warning(err.identifier, '%s', err.message);
    end
end

% Le modèle est-il celui qu'on simule ? StopTime mis à part.
function oui = memeModele(s, modele)
    oui = isequaln(sansStopTime(s.reference), sansStopTime(modele));
end

function m = sansStopTime(m)
    if isstruct(m) && isfield(m, 'parametres') && isstruct(m.parametres)
        for champ = fieldnames(m.parametres).'
            if strcmpi(champ{1}, 'StopTime')
                m.parametres = rmfield(m.parametres, champ{1});
            end
        end
    end
end

function e = etatDe(s)
    e = struct('actif', false, 't', 0, 'debut', 0, 'fin', 0, 'termine', false, ...
               'course', 0, 'morceaux', 0, 'jeton', 0, 'erreur', '', 'ports', {{}}, ...
               'valeurs', {{}});
    if isempty(s)
        return
    end
    e.actif = true;
    e.course = s.course;
    e.morceaux = s.morceaux;
    e.t = s.t;
    e.debut = s.tDebut;
    e.fin = s.tFinal;
    e.termine = s.conclue;
    c = s.c;
    for k = 1:numel(c.chemins)
        chemin = c.chemins{k};
        barre = find(chemin == '/', 1);
        chemin = chemin(barre + 1:end);
        for p = 1:c.nOut(k)
            gp = c.portDebut(k) + p - 1;
            e.ports{end + 1} = sprintf('%s:%d', chemin, p);
            e.valeurs{end + 1} = ecrire(s.V(c.vA(gp):c.vB(gp)));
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
