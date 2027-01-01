function C = readcell(nomFichier, varargin)
%READCELL Lit un fichier texte ou un classeur dans un tableau de cellules.
%   C = READCELL(FICHIER) choisit le format d'après l'extension : .txt,
%   .dat ou .csv pour du texte délimité ; .xlsx, .xlsm, .xltx ou .xltm pour
%   un classeur Office Open XML. Une case numérique donne un nombre, les
%   autres donnent du texte. Rien n'est sauté : la ligne d'en-tête est la
%   première ligne de C.
%
%   D'un classeur, un logique donne un logique, une date un DATETIME, une
%   heure seule ou une durée une DURATION, et une case vide ou en erreur
%   donne MISSING.
%
%   C = READCELL(FICHIER,OPTS) suit les options de DETECTIMPORTOPTIONS.
%   C = READCELL(FICHIER,NOM,VALEUR,...) précise :
%     'NumHeaderLines'   combien de lignes sauter en tête
%     'FileType'         'text' ou 'spreadsheet'
%     'Delimiter'        texte : le séparateur, par son caractère ou par
%                        l'un des noms 'comma', 'semi', 'tab', 'space', 'bar'
%     'Sheet'            classeur : la feuille, par son nom ou son numéro
%     'Range'            classeur : 'B2', 'B2:D9', '2:9', 'B:D' ou un nom
%                        défini dans le classeur
%     'TextType'         classeur : 'char' (d'office) ou 'string'
%     'DatetimeType'     classeur : 'datetime' (d'office), 'text' ou
%                        'exceldatenum'
%     'DurationType'     classeur : 'duration' (d'office) ou 'text'
%     'TreatAsMissing'   classeur : les textes à tenir pour manquants
%     'MergedCellColumnRule', 'MergedCellRowRule'   voir READTABLE
%
%   Exemple :
%      f = fullfile(tempdir, 'essai.csv');
%      writecell({'nom', 'valeur'; 'a', 1}, f);
%      readcell(f)
%
%   Voir aussi WRITECELL, READMATRIX, READTABLE, READVARS, SHEETNAMES,
%   DETECTIMPORTOPTIONS.
    if ~isempty(varargin) && isa(varargin{1}, 'matlab.io.ImportOptions')
        t = readtable(nomFichier, varargin{:});
        C = table2cell(t);
        return
    end
    genre = '';
    for k = 1:2:numel(varargin) - 1
        if strcmpi(char(varargin{k}), 'FileType'), genre = varargin{k + 1}; end
    end
    if matlibre_est_classeur(nomFichier, genre)
        C = lireClasseur(nomFichier, varargin);
        return
    end
    delimiteur = '';
    enTete = 0;
    k = 1;
    while k + 1 <= numel(varargin)
        nom = lower(char(varargin{k}));
        switch nom
            case 'delimiter'
                delimiteur = matlibre_separateur(varargin{k+1});
            case 'numheaderlines'
                enTete = varargin{k+1};
            case {'range', 'outputtype', 'filetype', 'encoding'}
                % Acceptés et sans effet ici.
            case {'sheet', 'useexcel', 'mergedcellcolumnrule', 'mergedcellrowrule'}
                error('MATLAB:readcell:ParameterNotSupported', ...
                      'The ''%s'' option applies only to spreadsheet files.', ...
                      char(varargin{k}));
            otherwise
                error('MATLAB:readcell:UnknownOption', ...
                      'Unknown option ''%s''.', nom);
        end
        k = k + 2;
    end
    lignes = lignesDuFichier(nomFichier);
    lignes(1:min(end, enTete)) = [];
    if isempty(lignes)
        C = {};
        return;
    end
    if isempty(delimiteur)
        delimiteur = devinerSeparateur(lignes);
    end
    decoupees = cell(1, numel(lignes));
    largeur = 0;
    for i = 1:numel(lignes)
        decoupees{i} = matlibre_decouper(lignes{i}, delimiteur);
        largeur = max(largeur, numel(decoupees{i}));
    end
    C = cell(numel(lignes), largeur);
    for i = 1:numel(lignes)
        morceaux = decoupees{i};
        for j = 1:largeur
            if j <= numel(morceaux)
                C{i, j} = valeurDeCase(strtrim(morceaux{j}));
            else
                C{i, j} = '';
            end
        end
    end
end

function v = valeurDeCase(t)
% Un nombre si la case en est un, le texte sinon. Une case vide reste
% une chaîne vide : c'est ainsi que MATLAB marque un manquant textuel.
    if isempty(t)
        v = '';
        return;
    end
    x = matlibre_nombre_lu(t);
    if ~isnan(x) || strcmpi(t, 'nan')
        v = x;
    else
        v = t;
    end
end

function lignes = lignesDuFichier(nomFichier)
    texte = fileread(nomFichier);
    texte = strrep(texte, sprintf('\r\n'), sprintf('\n'));
    texte = strrep(texte, sprintf('\r'), sprintf('\n'));
    lignes = strsplit(texte, sprintf('\n'));
    lignes = lignes(~strcmp(strtrim(lignes), ''));
end

function C = lireClasseur(nomFichier, arguments)
    for k = 1:2:numel(arguments) - 1
        if any(strcmpi(char(arguments{k}), {'DataRange', 'ReadVariableNames', 'OutputType', ...
                                            'ReadRowNames', 'VariableNamesRange'}))
            error('MATLAB:readcell:UnknownOption', 'Unknown option ''%s''.', ...
                  char(arguments{k}));
        end
    end
    [o, g, s] = matlibre_detecter('readcell', nomFichier, ...
                                  [arguments {'ReadVariableNames', false}]);
    [g, lignes, colonnes] = matlibre_fusions(g, o.MergedCellColumnRule, o.MergedCellRowRule);
    lignes = ~lignes;
    if ~isempty(s.NumHeaderLines)
        lignes(1:min(end, max(0, s.NumHeaderLines + 1 - g.Ligne))) = false;
    end
    genre = g.Genre(lignes, ~colonnes);
    nombre = g.Nombre(lignes, ~colonnes);
    manquants = cellstr(s.TreatAsMissing);
    textes = g.Textes;
    vides = find(ismember(strtrim(textes), manquants(~strcmp(manquants, ''))));
    genre(genre == 2 & ismember(nombre, vides)) = 0;
    C = repmat({missing}, size(genre));
    m = genre == 1;
    C(m) = num2cell(nombre(m));
    m = genre == 2;
    if strcmp(s.TextType, 'string'), textes = num2cell(string(textes)); end
    C(m) = textes(nombre(m));
    m = genre == 3;
    C(m) = num2cell(nombre(m) ~= 0);
    m = genre == 5;
    if any(m(:))
        if strcmpi(char(s.DatetimeType), 'exceldatenum')
            C(m) = num2cell(nombre(m));
        else
            C = poserTemps(C, m, matlibre_depuis_excel(nombre(m)), s.DatetimeType, s.TextType);
        end
    end
    m = genre == 6;
    if any(m(:))
        d = days(round(nombre(m) * 86400000) / 86400000);
        d.Format = 'hh:mm:ss';
        C = poserTemps(C, m, d, s.DurationType, s.TextType);
    end
end

function C = poserTemps(C, m, t, type, texte)
    k = find(m);
    for q = 1:numel(k)
        v = t(q);
        if isdatetime(v) && timeofday(v) == 0, v.Format = 'dd-MMM-uuuu'; end
        if strcmpi(char(type), 'text')
            v = char(v);
            if strcmp(texte, 'string'), v = string(v); end
        end
        C{k(q)} = v;
    end
end

function d = devinerSeparateur(lignes)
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
