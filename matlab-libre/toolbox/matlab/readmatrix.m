function M = readmatrix(nomFichier, varargin)
%READMATRIX Lit un fichier texte ou un classeur et rend une matrice.
%   M = READMATRIX(FICHIER) choisit le format d'après l'extension : .txt,
%   .dat ou .csv pour du texte délimité ; .xlsx, .xlsm, .xltx ou .xltm pour
%   un classeur Office Open XML. Les lignes d'en-tête, celles qui ne portent
%   aucun nombre, sont sautées ; une case vide ou non numérique devient NaN.
%   Dans un classeur, une date vaut son numéro de série d'Excel, et une
%   formule sa dernière valeur calculée.
%
%   M = READMATRIX(FICHIER,OPTS) suit les options de DETECTIMPORTOPTIONS.
%   M = READMATRIX(FICHIER,NOM,VALEUR,...) précise :
%     'NumHeaderLines'   combien de lignes sauter, au lieu de les deviner
%     'Range'            'B2' commence là ; dans un classeur, aussi 'B2:D9',
%                        exact, '2:9', 'B:D', [l1 c1 l2 c2] ou un nom défini
%     'OutputType'       'double' (d'office), un autre type numérique,
%                        'char', 'string', 'datetime', 'duration',
%                        'categorical'
%     'TreatAsMissing'   les textes à tenir pour manquants
%     'FileType'         'text' ou 'spreadsheet'
%     'Delimiter'        texte : un caractère, ou 'comma', 'semi', 'tab',
%                        'space', 'bar' ; deviné d'office
%     'Sheet'            classeur : la feuille, par son nom ou son numéro
%     'MergedCellColumnRule', 'MergedCellRowRule'
%                        classeur : 'duplicate' recopie la valeur dans
%                        toutes les cases fusionnées
%
%   Exemple :
%      f = fullfile(tempdir, 'essai.csv');
%      writematrix([1 2; 3 4], f);
%      readmatrix(f)      % [1 2; 3 4]
%      g = [tempname '.xlsx'];
%      writecell({'x', 'y'; 1, 2; 3, []}, g);
%      readmatrix(g)      % [1 2; 3 NaN]
%      delete(g);
%
%   Voir aussi WRITEMATRIX, READTABLE, READCELL, DETECTIMPORTOPTIONS,
%   SHEETNAMES, DLMREAD, LOAD.
    if ~isempty(varargin) && isa(varargin{1}, 'matlab.io.ImportOptions')
        o = varargin{1};
        g = matlibre_grille_options(nomFichier, o, varargin(2:end));
        M = enMatrice(matlibre_importer(g, o), o);
        return
    end
    genre = '';
    for k = 1:2:numel(varargin) - 1
        if strcmpi(char(varargin{k}), 'FileType'), genre = varargin{k + 1}; end
    end
    if matlibre_est_classeur(nomFichier, genre)
        M = lireClasseur(nomFichier, varargin);
        return
    end
    delimiteur = '';
    enTete = -1;             % -1 : reconnaître les lignes d'en-tête
    premiereLigne = 1;
    premiereColonne = 1;
    k = 1;
    while k + 1 <= numel(varargin)
        nom = lower(char(varargin{k}));
        valeur = varargin{k + 1};
        switch nom
            case 'delimiter'
                delimiteur = matlibre_separateur(valeur);
            case 'numheaderlines'
                enTete = double(valeur);
            case 'range'
                [premiereLigne, premiereColonne] = coinDePlage(char(valeur));
            case {'outputtype', 'expectednumvariables', 'variablenamingrule'}
                % Acceptés et sans effet : la sortie est numérique.
            case {'filetype', 'encoding'}
                % Le genre est déjà décidé ; l'encodage est reconnu.
            case {'sheet', 'useexcel', 'mergedcellcolumnrule', 'mergedcellrowrule'}
                error('MATLAB:readmatrix:ParameterNotSupported', ...
                      'The ''%s'' option applies only to spreadsheet files.', ...
                      char(varargin{k}));
            otherwise
                error('MATLAB:readmatrix:UnknownOption', ...
                      'Unknown option ''%s''.', nom);
        end
        k = k + 2;
    end

    texte = fileread(nomFichier);
    texte = strrep(texte, sprintf('\r\n'), sprintf('\n'));
    texte = strrep(texte, sprintf('\r'), sprintf('\n'));
    lignes = strsplit(texte, sprintf('\n'));
    lignes = lignes(~strcmp(strtrim(lignes), ''));
    if isempty(lignes)
        M = [];
        return
    end
    if isempty(delimiteur)
        delimiteur = devinerSeparateur(lignes);
    end
    if enTete < 0
        enTete = 0;
        while enTete < numel(lignes) && ~porteUnNombre(lignes{enTete + 1}, delimiteur)
            enTete = enTete + 1;
        end
    end
    debut = enTete + premiereLigne;
    if debut > numel(lignes)
        M = [];
        return
    end
    lignes = lignes(debut:end);

    cellules = {};
    largeur = 0;
    for i = 1:numel(lignes)
        morceaux = matlibre_decouper(lignes{i}, delimiteur);
        if premiereColonne > 1
            if premiereColonne > numel(morceaux)
                morceaux = {};
            else
                morceaux = morceaux(premiereColonne:end);
            end
        end
        cellules{i} = morceaux;   %#ok<AGROW>
        largeur = max(largeur, numel(morceaux));
    end
    M = NaN(numel(cellules), largeur);
    for i = 1:numel(cellules)
        morceaux = cellules{i};
        for j = 1:numel(morceaux)
            valeur = matlibre_nombre_lu(strtrim(morceaux{j}));
            M(i, j) = valeur;
        end
    end
end

function M = lireClasseur(nomFichier, arguments)
    for k = 1:2:numel(arguments) - 1
        if any(strcmpi(char(arguments{k}), {'DataRange', 'ReadVariableNames', ...
                                            'ReadRowNames', 'VariableNamesRange'}))
            error('MATLAB:readmatrix:UnknownOption', 'Unknown option ''%s''.', ...
                  char(arguments{k}));
        end
    end
    [o, g, s] = matlibre_detecter('readmatrix', nomFichier, ...
                                  [arguments {'ReadVariableNames', false}]);
    n = size(g.Genre, 1);
    debut = 1;
    if ~isempty(s.NumHeaderLines)
        debut = max(1, s.NumHeaderLines + 2 - g.Ligne);
    elseif isempty(s.Range)
        % Les lignes d'en-tête : celles sans rien que du texte au-dessus.
        porteuses = find(any(g.Genre ~= 0 & g.Genre ~= 2 & g.Genre ~= 4, 2), 1);
        if ~isempty(porteuses), debut = porteuses; end
    end
    type = 'double';
    if ~isempty(s.OutputType), type = char(s.OutputType); end
    m = size(g.Genre, 2);
    if n == 0 || m == 0 || debut > n
        M = zeros(0, 0);
        return
    end
    if strcmp(type, 'double') && isempty(char(s.TreatAsMissing)) && ...
            ~any(g.Genre(:) == 2) && isempty(g.Fusions)
        M = g.Nombre(debut:n, :);
        g = g.Genre(debut:n, :);
        M(g == 0 | g == 4) = NaN;
        return
    end
    for j = 1:numel(o.Variables), o = poserType(o, j, type); end
    o.DataRange = [g.Ligne + debut - 1, g.Ligne + n - 1];
    M = enMatrice(matlibre_importer(g, o), o);
end

function M = enMatrice(t, o)
% Les variables d'une table, côte à côte : au type qu'elles ont en commun,
% ou en nombres si elles n'en ont pas.
    if width(t) == 0
        M = zeros(height(t), 0);
        return
    end
    types = o.VariableTypes(o.Choisies);
    colonnes = cell(1, width(t));
    for j = 1:numel(colonnes), colonnes{j} = t{:, j}; end
    if ~all(strcmp(types, types{1}))
        for j = 1:numel(colonnes)
            v = colonnes{j};
            if isdatetime(v)
                v = matlibre_vers_excel(v);
            elseif isduration(v)
                v = days(v);
            elseif isnumeric(v) || islogical(v)
                v = double(v);
            else
                v = str2double(cellstr(string(v)));
            end
            colonnes{j} = v;
        end
    end
    M = [colonnes{:}];
end

function d = devinerSeparateur(lignes)
%DEVINERSEPARATEUR Celui qui découpe le plus régulièrement les lignes.
%   On essaie chaque séparateur sur les premières lignes : le bon est
%   celui qui donne le même nombre de colonnes partout, et le plus.
    candidats = {',', ';', sprintf('\t'), ' '};
    d = ',';
    meilleur = 0;
    for c = 1:numel(candidats)
        nombres = zeros(1, min(numel(lignes), 10));
        for i = 1:numel(nombres)
            nombres(i) = numel(matlibre_decouper(lignes{i}, candidats{c}));
        end
        colonnes = max(nombres);
        if colonnes > 1 && all(nombres == colonnes) && colonnes > meilleur
            meilleur = colonnes;
            d = candidats{c};
        end
    end
end

function oui = porteUnNombre(ligne, delimiteur)
%PORTEUNNOMBRE Vrai si la ligne contient au moins une case numérique.
    oui = false;
    for morceau = matlibre_decouper(ligne, delimiteur)
        if ~isnan(matlibre_nombre_lu(strtrim(morceau{1})))
            oui = true;
            return
        end
    end
end

function [ligne, colonne] = coinDePlage(plage)
%COINDEPLAGE Le coin haut-gauche d'une plage écrite « A2 » ou « B3:D9 ».
    coin = strtok(plage, ':');
    lettres = regexp(coin, '^[A-Za-z]+', 'match');
    chiffres = regexp(coin, '\d+', 'match');
    colonne = 1;
    if ~isempty(lettres)
        mot = upper(lettres{1});
        colonne = 0;
        for k = 1:numel(mot)
            colonne = colonne * 26 + (double(mot(k)) - double('A') + 1);
        end
    end
    ligne = 1;
    if ~isempty(chiffres)
        ligne = str2double(chiffres{1});
    end
end
