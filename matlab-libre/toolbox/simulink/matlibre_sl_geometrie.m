function geometrie = matlibre_sl_geometrie(modele, racine, systeme)
%MATLIBRE_SL_GEOMETRIE Où se place chaque bloc, et par où passe chaque lien.
%   G = MATLIBRE_SL_GEOMETRIE(MODELE) rend une structure décrivant le
%   schéma : pour chaque bloc son nom, son type, son étiquette, ses signes
%   et son cadre ; pour chaque lien ses deux bouts, son port d'arrivée et
%   s'il referme une boucle.
%
%   C'est la géométrie que partagent les deux façons de montrer un
%   schéma : OPEN_SYSTEM la trace dans une figure, l'éditeur du bureau la
%   peint sur sa toile et s'en sert pour savoir où l'on a cliqué. Une
%   seule mise en place, donc, et deux dessins qui s'accordent.
%
%   Un bloc qui porte un paramètre POSITION garde la place qu'on lui a
%   donnée — c'est ainsi qu'un schéma déplacé à la souris se retient.
%   POSITION vaut [gauche haut droite bas], comme dans Simulink. Les
%   autres sont placés par couches, de la source vers la sortie.
%
%   G = MATLIBRE_SL_GEOMETRIE(MODELE,RACINE,SYSTEME) fait de même pour un
%   sous-système : RACINE est le modèle qui le contient, SYSTEME son chemin
%   dedans. L'icône d'un masque peut dépendre de ceux qui l'englobent.
%   MATLIBRE_SL_GEOMETRIE(MODELE,[]) place les blocs sans dessiner les icônes.
%
%   Les champs rendus :
%     G.blocs(k).nom, .type, .etiquette, .signes
%     G.blocs(k).noms, .valeurs                  ses réglages, en texte
%     G.blocs(k).parametres, .defauts, .choix    tous ceux que le type
%                                                accepte, avec leur valeur
%                                                et leurs choix « a|b|c »
%     G.blocs(k).entrees, .sorties               son nombre de ports
%     G.blocs(k).physG, .physD                   ses ports physiques (Simscape),
%                                                à gauche et à droite
%     G.blocs(k).gauche, .haut, .droite, .bas    le cadre du bloc
%     G.blocs(k).pose                            vrai si POSITION le fixait
%     G.blocs(k).masque                          vrai pour un sous-système
%                                                masqué : ses paramètres sont
%                                                les variables du masque
%     G.blocs(k).icone                           ce que dessinent les commandes
%                                                de son masque : voir
%                                                MATLIBRE_SL_ICONE
%     G.liens(k).source, .cible, .port, .sortie, .retour
%     G.liens(k).nom, .journal                  le nom du signal, et s'il
%                                                est journalisé
%     G.annotations(k).id, .genre, .texte       une annotation ('note') ou une
%                    .gauche, .haut, .droite,   zone ('area'), son cadre et
%                    .bas, .alignement          l'alignement de son texte
%     G.connexions(k).a, .pa, .b, .pb           une connexion physique : deux
%                                                blocs et leurs ports, +i pour
%                                                LConn i, -i pour RConn i
%     G.largeur, G.hauteur                       la taille d'un bloc par défaut
%     G.configuration                            les réglages de simulation,
%                                                en texte
%     G.solveurs.fixe, .variable                 les solveurs disponibles
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      m = new_system('c');
%      m = add_block(m, 'constant', 'u', 'Value', 1);
%      m = add_block(m, 'gain', 'k', 'Gain', 2);
%      m = add_line(m, 'u', 'k');
%      g = matlibre_sl_geometrie(m);
%      g.blocs(2).gauche > g.blocs(1).gauche      % le gain est a droite
%
%   Voir aussi OPEN_SYSTEM, MATLIBRE_SL_DISPOSITION, MATLIBRE_SL_RANGS.
    if ~isstruct(modele) || ~isfield(modele, 'blocs')
        error('Simulink:geometrie:Modele', ...
              'MATLIBRE_SL_GEOMETRIE requires a model built by NEW_SYSTEM.');
    end
    n = numel(modele.blocs);
    [rangs, retours] = matlibre_sl_rangs(modele);
    [x, y, largeur, hauteur] = matlibre_sl_disposition(modele, rangs);

    geometrie = struct();
    geometrie.nom = modele.nom;
    geometrie.largeur = largeur;
    geometrie.hauteur = hauteur;
    blocs = struct('nom', {}, 'type', {}, 'etiquette', {}, 'signes', {}, ...
                   'gauche', {}, 'haut', {}, 'droite', {}, 'bas', {}, ...
                   'pose', {}, 'noms', {}, 'valeurs', {}, 'entrees', {}, ...
                   'sorties', {}, 'parametres', {}, 'defauts', {}, 'choix', {}, ...
                   'libelles', {}, 'typeMasque', {}, 'description', {}, ...
                   'masque', {}, 'physG', {}, 'physD', {}, 'icone', {});
    if nargin < 2
        racine = modele;
    end
    if nargin < 3
        systeme = '';
    end
    [W, initialises, cheminSysteme] = espaceDesIcones(modele, racine, systeme);
    for k = 1:n
        bloc = modele.blocs{k};
        pose = false;
        if isfield(bloc.parametres, 'Position')
            cadre = double(bloc.parametres.Position);
            if numel(cadre) == 4
                pose = true;
            end
        end
        if ~pose
            % [gauche haut droite bas], comme dans Simulink : l'axe des
            % ordonnees y descend, celui du trace monte. On garde ici la
            % convention de Simulink, et le trace la retourne.
            demiL = demiLargeur(bloc.type, largeur, hauteur);
            cadre = [x(k) - demiL, -y(k) - hauteur / 2, ...
                     x(k) + demiL, -y(k) + hauteur / 2];
        end
        % Les réglages, écrits tels qu'un programme les relira : c'est ce
        % que la boîte de dialogue montre, et ce qu'elle renvoie.
        champs = fieldnames(bloc.parametres);
        noms = {};
        valeurs = {};
        for j = 1:numel(champs)
            if strcmp(champs{j}, 'Position')
                continue   % la place se règle à la souris, non au clavier
            end
            noms{end + 1} = champs{j};                          %#ok<AGROW>
            valeurs{end + 1} = ecrireReglage(bloc.parametres.(champs{j}));  %#ok<AGROW>
        end
        [entrees, sorties] = ports(bloc);
        [tous, defauts, choix, libelles] = dialogue(bloc);
        [physG, physD] = portsPhysiques(bloc);
        blocs(end + 1) = struct('nom', bloc.nom, 'type', bloc.type, ...
                                'etiquette', matlibre_sl_etiquette(bloc), ...
                                'signes', matlibre_sl_signes(bloc), ...
                                'gauche', cadre(1), 'haut', cadre(2), ...
                                'droite', cadre(3), 'bas', cadre(4), ...
                                'pose', pose, 'noms', {noms}, ...
                                'valeurs', {valeurs}, 'entrees', entrees, ...
                                'sorties', sorties, 'parametres', {tous}, ...
                                'defauts', {defauts}, 'choix', {choix}, ...
                                'libelles', {libelles}, ...
                                'typeMasque', matlibre_sl_masque('reglage', bloc, 'MaskType'), ...
                                'description', matlibre_sl_masque('reglage', bloc, ...
                                                                  'MaskDescription'), ...
                                'masque', ~isempty(matlibre_sl_masque('variables', ...
                                                                      bloc)), ...
                                'physG', physG, 'physD', physD, ...
                                'icone', matlibre_sl_icone(initialises{k}, W, ...
                                    [cheminSysteme '/' char(bloc.nom)], ...
                                    40 * [cadre(3) - cadre(1), cadre(4) - cadre(2)], ...
                                    [max(entrees, 0), sorties]));   %#ok<AGROW>
    end
    geometrie.blocs = blocs;

    liens = struct('source', {}, 'cible', {}, 'port', {}, 'sortie', {}, 'retour', {}, ...
                   'nom', {}, 'journal', {});
    tous = matlibre_sl_liens(modele);
    for l = 1:size(tous, 1)
        source = tous(l, 1);
        cible = tous(l, 2);
        port = tous(l, 3);
        estRetour = ~isempty(retours) && ...
            any(retours(:, 1) == source & retours(:, 2) == cible & ...
                retours(:, 3) == port);
        signal = matlibre_sl_signaux('reglage', modele.blocs{source}, tous(l, 4));
        liens(end + 1) = struct('source', source, 'cible', cible, ...
                                'port', port, 'sortie', tous(l, 4), ...
                                'retour', estRetour, 'nom', signal.Name, ...
                                'journal', strcmp(signal.DataLogging, 'on'));   %#ok<AGROW>
    end
    geometrie.liens = liens;
    connexions = struct('a', {}, 'pa', {}, 'b', {}, 'pb', {});
    if isfield(modele, 'connexions')
        for l = 1:size(modele.connexions, 1)
            c = modele.connexions(l, :);
            connexions(end + 1) = struct('a', c(1), 'pa', c(2), 'b', c(3), 'pb', c(4)); %#ok<AGROW>
        end
    end
    geometrie.connexions = connexions;
    % Les annotations et les zones : leur numéro, leur genre, leur texte,
    % leur cadre et l'alignement de leur texte.
    annotations = struct('id', {}, 'genre', {}, 'texte', {}, 'gauche', {}, 'haut', {}, ...
                         'droite', {}, 'bas', {}, 'alignement', {});
    for id = matlibre_sl_annotations('numeros', modele)
        p = matlibre_sl_annotations('lire', modele, id, 'Position');
        genre = strrep(matlibre_sl_annotations('lire', modele, id, 'AnnotationType'), ...
                       '_annotation', '');
        annotations(end + 1) = struct('id', id, 'genre', genre, ...
            'texte', matlibre_sl_annotations('lire', modele, id, 'PlainText'), ...
            'gauche', p(1), 'haut', p(2), 'droite', p(3), 'bas', p(4), ...
            'alignement', matlibre_sl_annotations('lire', modele, id, ...
                                                  'HorizontalAlignment')); %#ok<AGROW>
    end
    geometrie.annotations = annotations;

    % Les réglages de simulation, en texte : c'est ce que la boîte
    % « Paramètres de configuration » du bureau montre.
    configuration = matlibre_sl_config('lire', modele);
    noms = fieldnames(configuration);
    geometrie.configuration = struct();
    for k = 1:numel(noms)
        geometrie.configuration.(noms{k}) = ecrireReglage(configuration.(noms{k}));
    end
    geometrie.solveurs = matlibre_sl_config('solveurs');
end

% L'espace des masques qui englobent le système, et ses blocs, une fois
% exécutés les codes d'initialisation : ce que les commandes de dessin
% voient. Sans icône à dessiner, rien ne s'exécute.
function [W, blocs, chemin] = espaceDesIcones(modele, racine, systeme)
    W = struct();
    blocs = modele.blocs;
    if isempty(racine)
        chemin = '';
        for k = 1:numel(blocs)
            blocs{k} = struct('nom', blocs{k}.nom, 'parametres', struct());
        end
        return
    end
    chemin = char(racine.nom);
    if ~isempty(systeme)
        chemin = [chemin '/' systeme];
    end
    dessine = false;
    for k = 1:numel(blocs)
        dessine = dessine || (matlibre_sl_masque('masque', blocs{k}) && ...
                  ~isempty(matlibre_sl_masque('reglage', blocs{k}, 'MaskDisplay')));
    end
    if ~dessine
        return
    end
    [W, S] = matlibre_sl_masque('contexte', racine, systeme);
    noms = cellfun(@(b) char(b.nom), S.blocs, 'UniformOutput', false);
    for k = 1:numel(blocs)
        j = find(strcmp(noms, char(blocs{k}.nom)), 1);
        if ~isempty(j)
            blocs{k} = S.blocs{j};
        end
    end
end

% Un réglage tel qu'on le relira : le texte tel quel — c'est une
% expression, et l'écrire entre apostrophes la ferait lire deux fois —,
% les nombres par MAT2STR.
function t = ecrireReglage(v)
    if ischar(v) || isstring(v)
        t = char(v);
    elseif isnumeric(v) || islogical(v)
        t = mat2str(v);
    elseif isstruct(v)
        t = texteStructure(v);   % SampleTimeProperty
    else
        t = ['<' class(v) '>'];
    end
end

% Un tableau de structures de nombres, en l'expression qui le refait.
function t = texteStructure(s)
    t = '<struct>';
    noms = fieldnames(s);
    morceaux = cell(1, numel(noms));
    for i = 1:numel(noms)
        valeurs = cell(1, numel(s));
        for j = 1:numel(s)
            x = s(j).(noms{i});
            if ~(isnumeric(x) || islogical(x)) || ndims(x) > 2
                return
            end
            valeurs{j} = mat2str(double(x));
        end
        if numel(s) == 1
            morceaux{i} = sprintf('''%s'', %s', noms{i}, valeurs{1});
        else
            morceaux{i} = sprintf('''%s'', {%s}', noms{i}, strjoin(valeurs, ', '));
        end
    end
    t = ['struct(' strjoin(morceaux, ', ') ')'];
end

function d = demiLargeur(type, largeur, hauteur)
% Une sommation est ronde : son cadre est carré, de la hauteur des autres.
    if strcmp(type, 'sum')
        d = hauteur / 2;
    else
        d = largeur / 2;
    end
end

% Le nombre de ports d'un bloc, tel que ses paramètres le fixent. Un
% nombre que seule la simulation connaîtra — une expression — ou un type
% inconnu laissent l'éditeur deviner : -1 entrée, une sortie.
function [entrees, sorties] = ports(bloc)
    entrees = -1;
    sorties = 1;
    try
        [ne, ns] = matlibre_sl_ports(bloc);
    catch
        return
    end
    if isfinite(ne)
        entrees = ne;
    end
    if isfinite(ns)
        sorties = ns;
    end
end

% Les ports physiques d'un bloc Simscape, à gauche et à droite.
function [g, d] = portsPhysiques(bloc)
    g = 0;
    d = 0;
    try
        entree = matlibre_sl_catalogue('type', bloc.type);
        [g, d] = matlibre_sl_physique('ports', entree.type);
    catch
    end
end

% Tous les paramètres du type, avec la valeur que le bloc porte — ou, à
% défaut, celle par défaut — et, pour un choix, les valeurs admises. C'est
% ce que la boîte de réglages du bureau montre, comme celle de Simulink.
function [tous, valeurs, choix, libelles] = dialogue(bloc)
    tous = {};
    valeurs = {};
    choix = {};
    libelles = {};       % ce qui s'écrit devant le champ ; vide : le nom
    % Un sous-système masqué montre les variables de son masque, comme un
    % bloc de la bibliothèque montre ses paramètres.
    P = matlibre_sl_masque('decrire', bloc);
    if ~isempty(P)
        % Un paramètre caché ou en lecture seule ne se règle pas là ;
        % « Hidden » le cache, « Visible » aussi.
        for p = P(strcmp({P.Hidden}, 'off') & strcmp({P.Visible}, 'on') & ...
                  strcmp({P.ReadOnly}, 'off') & strcmp({P.Enabled}, 'on'))
            tous{end + 1} = p.Name;                                            %#ok<AGROW>
            valeurs{end + 1} = p.Value;                                        %#ok<AGROW>
            choix{end + 1} = '';                                               %#ok<AGROW>
            libelles{end + 1} = p.Prompt;                                      %#ok<AGROW>
            if strcmp(p.Type, 'checkbox')
                choix{end} = 'on|off';
            elseif any(strcmp(p.Type, {'popup', 'radiobutton'}))
                choix{end} = strjoin(p.TypeOptions, '|');
            end
        end
        return
    end
    try
        entree = matlibre_sl_catalogue('type', bloc.type);
    catch
        return
    end
    for k = 1:size(entree.params, 1)
        nom = entree.params{k, 1};
        nature = entree.params{k, 3};
        if strcmp(nom, 'NombreDePorts') || strcmp(nature, 'modele')
            continue   % l'un est interne, l'autre s'ouvre au lieu de se régler
        end
        valeur = entree.params{k, 2};
        if isfield(bloc.parametres, nom)
            valeur = bloc.parametres.(nom);
        end
        tous{end + 1} = nom;                          %#ok<AGROW>
        valeurs{end + 1} = ecrireReglage(valeur);     %#ok<AGROW>
        if iscell(nature)
            choix{end + 1} = strjoin(nature, '|');    %#ok<AGROW>
        else
            choix{end + 1} = '';                      %#ok<AGROW>
        end
    end
end
