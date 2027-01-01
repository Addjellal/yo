function matlibre_ecrire_classeur(contenu, o, completer, formats)
%MATLIBRE_ECRIRE_CLASSEUR Écrit une matrice ou des cellules dans un .xlsx.
%   MATLIBRE_ECRIRE_CLASSEUR(CONTENU,O) écrit CONTENU — nombres, logiques,
%   chaînes, dates, durées, catégories ou cellules de ceux-ci — selon les
%   options O de MATLIBRE_ECRIRE_OPTIONS. Un troisième argument vrai
%   complète par #N/A une plage plus grande que les données (XLSWRITE). Un
%   quatrième dit le format de chaque case d'une cellule dont les dates sont
%   déjà des numéros de série (voir MATLIBRE_VERS_EXCEL).
%
%   Les dates s'écrivent en dates d'Excel, sauf celles d'avant 1900, que
%   son calendrier ne connaît pas : elles s'écrivent en texte. Une durée
%   s'écrit en fraction de jour, au format [h]:mm:ss.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%
%   Exemple :
%      f = [tempname '.xlsx'];
%      o = matlibre_ecrire_options('writematrix', f, {});
%      matlibre_ecrire_classeur([1 2; 3 4], o);
%      readmatrix(f)      % [1 2; 3 4]
%      delete(f);
%
%   Voir aussi WRITEMATRIX, WRITECELL, WRITETABLE, XLSWRITE.
    if nargin < 3
        completer = false;
    end
    if nargin < 4
        formats = [];
    end
    if iscell(contenu)
        if isempty(formats), formats = zeros(size(contenu)); end
        for k = 1:numel(contenu)
            v = contenu{k};
            if isnumeric(v) && isscalar(v) && isreal(v), continue, end
            if (ischar(v) && (isrow(v) || isempty(v))), continue, end
            if (islogical(v) || isstring(v)) && isscalar(v), continue, end
            [contenu{k}, f] = uneCase(v);
            if f, formats(k) = f; end
        end
    elseif ischar(contenu)
        contenu = cellstr(contenu);
    elseif isdatetime(contenu) || isduration(contenu)
        [contenu, formats] = matlibre_vers_excel(contenu);
    elseif iscategorical(contenu) || iscalendarduration(contenu)
        contenu = string(contenu);
    elseif isnumeric(contenu) && ~isreal(contenu)
        contenu = string(contenu);
    end
    dates = formats == 1 | formats == 2;
    if any(dates(:)) && ~strcmp(o.WriteMode, 'replacefile') && isfile(o.Fichier)
        [~, mac] = matlibre_classeur_noms(o.Fichier);
        if mac, [contenu, formats] = versMac(contenu, formats, dates); end
    end
    options = struct('Mode', o.WriteMode, 'Plage', o.Range, 'Completer', completer, ...
                     'GarderFormat', logical(o.PreserveFormat), ...
                     'AjusterLargeur', logical(o.AutoFitWidth));
    feuille = o.Sheet;
    if isstring(feuille), feuille = char(feuille); end
    if isnumeric(feuille) && ~isempty(feuille) && ~isscalar(feuille)
        error('MATLAB:spreadsheet:book:openSheetIndex', ...
              'The worksheet must be a name or a positive integer.');
    end
    [ajoutee, perdues] = matlibre_classeur_ecrire(o.Fichier, feuille, contenu, formats, options);
    % Les pages : WRITEMATRIX avertit d'une feuille ajoutée par son numéro,
    % XLSWRITE dans tous les cas.
    if ajoutee && (completer || isnumeric(feuille))
        warning('MATLAB:xlswrite:AddSheet', 'Added specified worksheet.');
    end
    if perdues > 0
        warning('MATLAB:spreadsheet:sheet:sharedFormulas', ...
                ['The written range held a formula shared with %d other cells; ' ...
                 'these cells now hold their last computed value.'], perdues);
    end
end

function [contenu, formats] = versMac(contenu, formats, dates)
% Dans un classeur du calendrier 1904, un jour a 1462 de moins ; ceux
% d'avant 1904 s'écrivent en texte (page de WRITETABLE).
    if ~iscell(contenu), contenu = num2cell(contenu); end
    for k = reshape(find(dates), 1, [])
        v = contenu{k};
        if ~isnumeric(v) || isempty(v), continue, end
        if v < 1462
            contenu{k} = char(matlibre_depuis_excel(v));
            formats(k) = 0;
        else
            contenu{k} = v - 1462;
        end
    end
end

function [v, f] = uneCase(v)
% Une case de cellule qui n'est ni un nombre, ni un texte, ni un logique.
    f = 0;
    if isempty(v) || (isa(v, 'missing') && isscalar(v))
        v = [];
    elseif ~isscalar(v)
        % « If the contents are other than numeric, logical, character, or
        % categorical, a single empty field » (page de WRITETABLE).
        v = [];
    elseif isdatetime(v) || isduration(v)
        [v, f] = matlibre_vers_excel(v);
        if iscell(v), v = v{1}; end
    elseif iscategorical(v) || isnumeric(v) || iscalendarduration(v)
        v = string(v);
    elseif iscell(v)
        [v, f] = uneCase(v{1});
    elseif isstring(v) || islogical(v)
        return
    else
        v = [];
    end
end
