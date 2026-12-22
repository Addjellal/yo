function varargout = matlibre_sl_annotations(action, varargin)
%MATLIBRE_SL_ANNOTATIONS Les annotations d'un système : textes libres et zones.
%   Une annotation est un texte posé sur le schéma, une zone (Area) un
%   rectangle titré qui encadre une partie du schéma. Ni l'une ni l'autre
%   ne prend part à la simulation. Elles sont rangées dans le système qui
%   les porte, champ ANNOTATIONS, chacune avec un numéro qui ne change pas
%   (sa poignée dans la session en dépend), son genre, son texte et ceux
%   de ses réglages qui s'écartent du défaut.
%
%   [S,ID] = MATLIBRE_SL_ANNOTATIONS('ajouter',S,GENRE,TEXTE,NOM,VALEUR,...)
%       pose une annotation de GENRE 'note' ou 'area' et rend son numéro.
%   S = MATLIBRE_SL_ANNOTATIONS('regler',S,ID,NOM,VALEUR,...)
%   S = MATLIBRE_SL_ANNOTATIONS('ecrire',S,ID,TEXTE)  remplace le texte par
%       un texte sans mise en forme, celui que montre PlainText : une
%       annotation riche cesse de l'être, sans quoi « < » et les sauts de
%       ligne y seraient lus comme du HTML.
%   V = MATLIBRE_SL_ANNOTATIONS('lire',S,ID,NOM)
%   S = MATLIBRE_SL_ANNOTATIONS('retirer',S,ID)
%   S = MATLIBRE_SL_ANNOTATIONS('vider',S)  retire toutes les annotations.
%   S = MATLIBRE_SL_ANNOTATIONS('verser',S,DE)  copie dans S, à la suite des
%       siennes, celles du système DE, sous des numéros neufs ;
%       MATLIBRE_SL_ANNOTATIONS('verser',S,DE,[DX DY]) les décale.
%   IDS = MATLIBRE_SL_ANNOTATIONS('numeros',S)  les numéros, dans l'ordre.
%   NOMS = MATLIBRE_SL_ANNOTATIONS('proprietes')  les réglages admis.
%
%   Les réglages sont ceux de SIMULINK.ANNOTATION : Text (ou Name), la
%   police (FontName, FontSize, FontWeight, FontAngle), les couleurs
%   (BackgroundColor, ForegroundColor), DropShadow, Interpreter, TeXMode,
%   MarkupType, l'alignement (HorizontalAlignment, VerticalAlignment),
%   FixedWidth, FixedHeight, InternalMargins, Position, Description, Tag,
%   UserData, ClickFcn, UseDisplayTextAsClickCallback, LoadFcn, DeleteFcn
%   et Selected ; se lisent aussi Type ('annotation'), AnnotationType
%   ('note_annotation' ou 'area_annotation'), PlainText (le texte sans sa
%   mise en forme : ni balise, ni style, ni entité de HTML), IsImage. Le
%   numéro d'une annotation retirée n'est pas redonné : sa poignée désigne
%   une annotation qui n'est plus, jamais une autre. Position est ici en unités du schéma, comme
%   celle des blocs du modèle par valeur ; la forme de la session la dit
%   en pixels.
%
%   Fonction interne à la boîte à outils : elle n'existe pas dans MATLAB.
%   SIMULINK.ANNOTATION, ADD_BLOCK('built-in/Area',...), FIND_SYSTEM,
%   GET_PARAM et SET_PARAM s'en servent ; l'éditeur du bureau aussi.
%
%   Exemple :
%      m = new_system('notes');
%      [m, id] = matlibre_sl_annotations('ajouter', m, 'note', 'Régulateur PI');
%      m = matlibre_sl_annotations('regler', m, id, 'FontSize', 14);
%      matlibre_sl_annotations('lire', m, id, 'Text')            % 'Régulateur PI'
%      matlibre_sl_annotations('lire', m, id, 'AnnotationType')  % 'note_annotation'
%
%   Voir aussi SIMULINK.ANNOTATION, ADD_BLOCK, FIND_SYSTEM, GET_PARAM.
    switch action
        case 'ajouter'
            [varargout{1}, varargout{2}] = ajouter(varargin{:});
        case 'regler'
            varargout{1} = regler(varargin{:});
        case 'ecrire'
            varargout{1} = ecrire(varargin{:});
        case 'lire'
            varargout{1} = lire(varargin{:});
        case 'retirer'
            varargout{1} = retirer(varargin{:});
        case 'vider'
            varargout{1} = viderAnnotations(varargin{1});
        case 'verser'
            varargout{1} = verser(varargin{:});
        case 'numeros'
            varargout{1} = numeros(varargin{1});
        case 'proprietes'
            varargout{1} = fieldnames(defauts()).';
        otherwise
            error('MatLibre:annotations:Action', 'Action inconnue : %s.', char(action));
    end
end

% Les défauts de SIMULINK.ANNOTATION (page de référence, R2026b). Position
% [0 0 28 14] pixels, rangée en unités du schéma (un quarantième).
function d = defauts()
    d = struct('Interpreter', 'off', 'TeXMode', 'off', 'MarkupType', 'model', ...
               'FontName', 'auto', 'FontSize', -1, 'FontWeight', 'auto', ...
               'FontAngle', 'auto', 'BackgroundColor', 'white', ...
               'ForegroundColor', 'black', 'DropShadow', 'off', 'FixedHeight', 'off', ...
               'VerticalAlignment', 'top', 'FixedWidth', 'off', ...
               'HorizontalAlignment', 'left', 'InternalMargins', [0 0 0 0], ...
               'Position', [0 0 28 14] / 40, 'Description', '', 'Tag', '', ...
               'UserData', [], 'ClickFcn', '', 'UseDisplayTextAsClickCallback', 'off', ...
               'LoadFcn', '', 'DeleteFcn', '', 'Selected', 'off');
end

function liste = annotationsDe(systeme)
    liste = {};
    if isfield(systeme, 'annotations') && ~isempty(systeme.annotations)
        liste = systeme.annotations;
    end
end

function ids = numeros(systeme)
    liste = annotationsDe(systeme);
    ids = zeros(1, numel(liste));
    for k = 1:numel(liste)
        ids(k) = liste{k}.id;
    end
end

function k = rang(systeme, id)
    k = find(numeros(systeme) == id, 1);
    if isempty(k)
        error('Simulink:Commands:InvSimulinkObjectHandle', ...
              'The annotation %d no longer exists in this system.', id);
    end
end

function [systeme, id] = ajouter(systeme, genre, texte, varargin)
    genre = lower(char(genre));
    if ~any(strcmp(genre, {'note', 'area'}))
        error('MatLibre:annotations:Genre', 'An annotation is a ''note'' or an ''area''.');
    end
    liste = annotationsDe(systeme);
    id = dernierNumero(systeme) + 1;
    a = struct('id', id, 'genre', genre, 'texte', texteDe(texte, 'Text'), ...
               'parametres', struct());
    liste{end + 1} = a;
    systeme.annotations = liste;
    if ~isempty(varargin)
        systeme = regler(systeme, id, varargin{:});
    end
end

function systeme = retirer(systeme, id)
    k = rang(systeme, id);
    dernier = dernierNumero(systeme);
    systeme.annotations(k) = [];
    systeme = retenirNumero(systeme, dernier);
end

function systeme = viderAnnotations(systeme)
    dernier = dernierNumero(systeme);
    if isfield(systeme, 'annotations')
        systeme.annotations = {};
    end
    systeme = retenirNumero(systeme, dernier);
end

% Le plus grand numéro donné dans ce système, retraits compris. La poignée
% d'une annotation tient à son numéro : le redonner ferait désigner une
% annotation neuve par la poignée d'une annotation effacée.
function n = dernierNumero(systeme)
    n = max([0, numeros(systeme)]);
    if isfield(systeme, 'derniereAnnotation')
        n = max(n, systeme.derniereAnnotation);
    end
end

% Le compteur ne se range que si les annotations présentes ne le disent
% plus : deux systèmes bâtis pareil restent égaux.
function systeme = retenirNumero(systeme, dernier)
    if dernier > max([0, numeros(systeme)])
        systeme.derniereAnnotation = dernier;
    end
end

function systeme = verser(systeme, de, decalage)
    if nargin < 3
        decalage = [0 0];
    end
    for a = annotationsDe(de)
        id = dernierNumero(systeme) + 1;
        copie = a{1};
        copie.id = id;
        systeme.annotations = [annotationsDe(systeme), {copie}];
        if any(decalage)
            cadre = valeurDe(copie, 'Position') + decalage([1 2 1 2]);
            systeme = regler(systeme, id, 'Position', cadre);
        end
    end
end

function systeme = regler(systeme, id, varargin)
    if mod(numel(varargin), 2) ~= 0
        error('Simulink:Commands:SetParamArguments', ...
              'Annotation parameters must be name-value pairs.');
    end
    k = rang(systeme, id);
    a = systeme.annotations{k};
    d = defauts();
    noms = fieldnames(d);
    for j = 1:2:numel(varargin)
        nom = char(varargin{j});
        valeur = varargin{j + 1};
        if any(strcmpi(nom, {'Text', 'Name'}))
            a.texte = texteDe(valeur, nom);
            continue
        end
        if any(strcmpi(nom, {'Type', 'AnnotationType', 'PlainText', 'IsImage', 'Handle', ...
                             'Parent', 'Path'}))
            error('Simulink:Commands:SetParamReadOnly', ...
                  'The annotation parameter ''%s'' is read-only.', nom);
        end
        i = find(strcmpi(nom, noms), 1);
        if isempty(i)
            error('Simulink:Commands:ParamUnknown', ...
                  'Annotation does not have a parameter named ''%s''.', nom);
        end
        nom = noms{i};
        valeur = valider(nom, valeur);
        if isequal(valeur, d.(nom))
            if isfield(a.parametres, nom)
                a.parametres = rmfield(a.parametres, nom);
            end
        else
            a.parametres.(nom) = valeur;
        end
    end
    systeme.annotations{k} = a;
end

function systeme = ecrire(systeme, id, texte)
    systeme = regler(systeme, id, 'Text', texte);
    if strcmp(lire(systeme, id, 'Interpreter'), 'rich')
        systeme = regler(systeme, id, 'Interpreter', 'off');
    end
end

function v = lire(systeme, id, nom)
    a = systeme.annotations{rang(systeme, id)};
    nom = char(nom);
    switch lower(nom)
        case {'text', 'name'}
            v = a.texte;
        case 'plaintext'
            v = a.texte;
            if strcmpi(valeurDe(a, 'Interpreter'), 'rich')
                v = sansMiseEnForme(v);
            end
        case 'type'
            v = 'annotation';
        case 'annotationtype'
            v = [a.genre '_annotation'];
        case 'isimage'
            v = 'off';
        otherwise
            d = defauts();
            noms = fieldnames(d);
            i = find(strcmpi(nom, noms), 1);
            if isempty(i)
                error('Simulink:Commands:ParamUnknown', ...
                      'Annotation does not have a parameter named ''%s''.', nom);
            end
            v = valeurDe(a, noms{i});
    end
end

% Le texte d'une annotation riche. Simulink la range en page HTML
% entière : l'en-tête et la feuille de style n'en sont pas le texte, et
% partent avec leur contenu. Un saut de ligne du fichier est un blanc ; ce
% sont la fin d'un paragraphe et <br> qui vont à la ligne. Les entités se
% décodent une fois les balises ôtées, l'esperluette en dernier : un « < »
% écrit &lt; est du texte, et &amp;lt; dit « &lt; ».
function t = sansMiseEnForme(t)
    t = sansMorceaux(t, '<!--', '-->');
    for element = {'head', 'style', 'script', 'title'}
        t = sansMorceaux(t, ['<' element{1}], ['</' element{1} '>']);
    end
    t = regexprep(t, '[\r\n]+', ' ');
    t = regexprep(t, '<br\s*/?>|</(p|div|li|tr|h[1-6])\s*>', char(10), 'ignorecase');
    t = regexprep(t, '<[^>]*>', '');
    [codes, morceaux] = regexp(t, '&#([xX]?[0-9a-fA-F]+);', 'tokens', 'split');
    t = morceaux{1};
    for k = 1:numel(codes)
        c = codes{k}{1};
        if any(c(1) == 'xX')
            n = hex2dec(c(2:end));
        else
            n = str2double(c);
        end
        % protégée : &#38;lt; dit « &lt; », non « < »
        lettre = strrep(utf8(n), '&', '&amp;');
        t = [t, lettre, morceaux{k + 1}]; %#ok<AGROW>
    end
    t = strrep(t, '&nbsp;', ' ');
    t = matlibre_xml_desechapper(t);
    t = strtrim(regexprep(t, ' *\n *', char(10)));
end

% T sans ce qui va de DEBUT à FIN, bornes comprises, autant de fois qu'il
% s'en trouve. DEBUT est le nom entier d'une balise : « <head » n'ouvre
% pas « <header> ».
function t = sansMorceaux(t, debut, fin)
    depuis = 1;
    while true
        bas = lower(t);
        a = strfind(bas(depuis:end), debut);
        if isempty(a)
            return
        end
        a = a(1) + depuis - 1;
        apres = a + numel(debut);
        if debut(end) ~= '-' && apres <= numel(t) && isletter(t(apres))
            depuis = apres;
            continue
        end
        b = strfind(bas(apres:end), fin);
        if isempty(b)
            return   % jamais refermé : seule la balise partira
        end
        t = [t(1:a - 1), t(apres + b(1) + numel(fin) - 1:end)];
        depuis = a;
    end
end

% Le caractère de numéro N, dans l'encodage des textes de la session.
function t = utf8(n)
    if ~(n >= 1 && n <= 1114111)
        t = '';
    elseif n < 128
        t = char(n);
    elseif n < 2048
        t = char([192 + floor(n / 64), 128 + mod(n, 64)]);
    elseif n < 65536
        t = char([224 + floor(n / 4096), 128 + mod(floor(n / 64), 64), 128 + mod(n, 64)]);
    else
        t = char([240 + floor(n / 262144), 128 + mod(floor(n / 4096), 64), ...
                  128 + mod(floor(n / 64), 64), 128 + mod(n, 64)]);
    end
end

function v = valeurDe(a, nom)
    if isfield(a.parametres, nom)
        v = a.parametres.(nom);
    else
        d = defauts();
        v = d.(nom);
    end
end

function t = texteDe(v, nom)
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    if ~(ischar(v) && (isrow(v) || isempty(v)))
        error('Simulink:Commands:SetParamInvalidArgumentType', ...
              'The annotation %s must be text.', nom);
    end
    t = v;
    if isempty(t)
        t = '';
    end
end

% Ce que chaque réglage admet, d'après la page de SIMULINK.ANNOTATION.
function v = valider(nom, v)
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    switch nom
        case {'TeXMode', 'DropShadow', 'FixedHeight', 'FixedWidth', ...
              'UseDisplayTextAsClickCallback', 'Selected'}
            v = surOff(v, nom);
        case 'Interpreter'
            v = parmi(v, {'off', 'rich', 'tex'}, nom);
        case 'MarkupType'
            v = parmi(v, {'model', 'markup'}, nom);
        case 'FontWeight'
            v = parmi(v, {'auto', 'normal', 'bold', 'light', 'demi'}, nom);
        case 'FontAngle'
            v = parmi(v, {'auto', 'normal', 'italic', 'oblique'}, nom);
        case 'VerticalAlignment'
            v = parmi(v, {'top', 'middle', 'bottom', 'cap', 'baseline'}, nom);
        case 'HorizontalAlignment'
            v = parmi(v, {'left', 'center', 'right'}, nom);
        case 'FontSize'
            if ~(isnumeric(v) && isscalar(v) && isreal(v))
                error('Simulink:Commands:SetParamInvalidArgumentType', ...
                      'FontSize must be a number of points, -1 for the default.');
            end
            v = double(v);
        case {'Position', 'InternalMargins'}
            if ischar(v)
                v = str2num(v); %#ok<ST2NM>
            end
            if ~(isnumeric(v) && numel(v) == 4 && isreal(v))
                error('Simulink:Commands:SetParamInvalidArgumentType', ...
                      '%s must be a vector [left top right bottom].', nom);
            end
            v = double(v(:).');
        case {'BackgroundColor', 'ForegroundColor'}
            if isnumeric(v) && numel(v) == 3
                v = sprintf('[%g, %g, %g]', v);
            end
            if ~ischar(v)
                error('Simulink:Commands:SetParamInvalidArgumentType', ...
                      '%s must be a color name or ''[r,g,b]''.', nom);
            end
        case 'UserData'
            % toute valeur
        otherwise
            if ~(ischar(v) && (isrow(v) || isempty(v)))
                error('Simulink:Commands:SetParamInvalidArgumentType', ...
                      'The annotation parameter %s must be text.', nom);
            end
            if isempty(v)
                v = '';
            end
    end
end

function v = surOff(v, nom)
    if islogical(v) || isnumeric(v)
        if ~isscalar(v)
            error('Simulink:Commands:SetParamInvalidArgumentType', ...
                  '%s must be ''on'' or ''off''.', nom);
        end
        if v
            v = 'on';
        else
            v = 'off';
        end
        return
    end
    v = parmi(v, {'on', 'off'}, nom);
end

function v = parmi(v, admis, nom)
    if ~ischar(v) || ~any(strcmpi(v, admis))
        error('Simulink:Commands:SetParamInvalidArgumentType', ...
              '%s must be one of: %s.', nom, strjoin(admis, ', '));
    end
    v = admis{strcmpi(v, admis)};
end
