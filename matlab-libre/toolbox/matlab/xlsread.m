function [num, txt, raw, propre] = xlsread(nomFichier, varargin)
%XLSREAD Lit une feuille d'un classeur.
%   NUM = XLSREAD(FICHIER) rend les nombres de la première feuille. Les
%   lignes et les colonnes du bord qui n'ont aucun nombre sont enlevées ;
%   un texte au milieu des nombres devient NaN.
%   NUM = XLSREAD(FICHIER,FEUILLE) choisit la feuille, par son nom ou son
%   numéro ; NUM = XLSREAD(FICHIER,PLAGE) une plage de la première feuille,
%   qui s'écrit alors avec deux-points, comme 'B2:C9' ou 'B:B' ;
%   NUM = XLSREAD(FICHIER,FEUILLE,PLAGE) les deux. Un quatrième argument
%   'basic' est accepté : c'est toujours ainsi que MatLibre lit.
%
%   [NUM,TXT,RAW] = XLSREAD(...) rend aussi les textes, '' ailleurs, et
%   toutes les cases telles quelles, NaN pour une case vide. Une erreur
%   comme #N/A est un texte. Les dates sont des numéros de série d'Excel.
%
%   Un fichier sans extension est cherché avec .xlsx, .xlsm, .xltx, .xltm.
%   Une fonction de traitement en cinquième argument demande Excel sous
%   Windows : elle est refusée. READMATRIX, READTABLE et READCELL sont
%   recommandées à la place de XLSREAD.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      xlswrite(f, {'a', 'b'; 1, 2; 4, 'x'});
%      xlsread(f)               % [1 2; 4 NaN]
%      xlsread(f, 1, 'B2')      % 2
%      delete(f);
%
%   Voir aussi READMATRIX, READTABLE, READCELL, XLSWRITE, SHEETNAMES.
    nomFichier = char(nomFichier);
    [~, ~, ext] = fileparts(nomFichier);
    if isempty(ext)
        for ext = {'.xlsx', '.xlsm', '.xltx', '.xltm'}
            if isfile([nomFichier ext{1}])
                nomFichier = [nomFichier ext{1}];
                break
            end
        end
    end
    if ~isfile(nomFichier)
        error('MATLAB:xlsread:FileNotFound', ...
              'XLSREAD unable to open file ''%s''.\nFile not found.', ...
              nomFichier);
    end
    if numel(varargin) > 3 && ~isempty(varargin{4})
        error('MATLAB:xlsread:Incompatible', ...
              'Processing functions require Excel for Windows and are not supported.');
    end
    if numel(varargin) > 2 && ~isempty(varargin{3}) && ~strcmpi(char(varargin{3}), 'basic')
        error('MATLAB:xlsread:InvalidMode', 'The fourth argument must be ''basic''.');
    end
    feuille = '';
    plage = '';
    if isscalar(varargin) || (numel(varargin) > 1 && isempty(varargin{2}))
        feuille = varargin{1};
        if (ischar(feuille) || isstring(feuille)) && any(char(feuille) == ':')
            plage = feuille;
            feuille = '';
        elseif isequal(feuille, -1)
            error('MATLAB:xlsread:Incompatible', ...
                  'Interactive selection requires Excel for Windows and is not supported.');
        end
    elseif numel(varargin) > 1
        feuille = varargin{1};
        plage = varargin{2};
        % La feuille donnée, une plage sans deux-points est une seule case.
        seule = regexp(char(plage), '^\$?[A-Za-z]{1,3}\$?\d+$', 'once');
        if ~isempty(seule), plage = [char(plage) ':' char(plage)]; end
    end
    matlibre_est_classeur(nomFichier, 'spreadsheet');
    g = matlibre_classeur_lire(nomFichier, char2(feuille), char2(plage));
    nombres = g.Genre ~= 0 & g.Genre ~= 2 & g.Genre ~= 4;
    num = NaN(size(g.Genre));
    num(nombres) = g.Nombre(nombres);
    num = num(bornes(any(nombres, 2)), bornes(any(nombres, 1)));
    if isempty(num), num = []; end
    textes = g.Genre == 2 | g.Genre == 4;
    txt = repmat({''}, size(g.Genre));
    txt(textes) = g.Textes(g.Nombre(textes));
    raw = num2cell(NaN(size(g.Genre)));
    raw(nombres) = num2cell(g.Nombre(nombres));
    raw(g.Genre == 3) = num2cell(g.Nombre(g.Genre == 3) ~= 0);
    raw(textes) = txt(textes);
    txt = txt(bornes(any(textes, 2)), bornes(any(textes, 1)));
    if isempty(txt), txt = {}; end
    propre = {};
end

function v = char2(v)
    if isstring(v), v = char(v); end
end

function k = bornes(plein)
    k = find(plein, 1):find(plein, 1, 'last');
end
