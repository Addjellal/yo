classdef Annotation
%SIMULINK.ANNOTATION Une annotation d'un modèle : un texte libre, ou une zone.
%   A = SIMULINK.ANNOTATION(SYSTEME,TEXTE) pose dans SYSTEME — un modèle
%   de la session ou l'un de ses sous-systèmes — une annotation qui dit
%   TEXTE, avec les réglages par défaut, et rend l'objet qui la désigne.
%   A = SIMULINK.ANNOTATION('modele/texte',NOM,VALEUR,...) la pose avec
%   ses réglages : SIMULINK.ANNOTATION('m/Note','BackgroundColor','yellow').
%
%   Les réglages se lisent et se posent par le point — A.FontSize = 18,
%   A.Text —, ou par GET_PARAM et SET_PARAM sur sa poignée, A.Handle.
%   Ce sont Text (ou Name), FontName, FontSize, FontWeight, FontAngle,
%   BackgroundColor, ForegroundColor, DropShadow, Interpreter, TeXMode,
%   MarkupType, HorizontalAlignment, VerticalAlignment, FixedWidth,
%   FixedHeight, InternalMargins, Position (en pixels, [gauche haut droite
%   bas]), Description, Tag, UserData, ClickFcn,
%   UseDisplayTextAsClickCallback, LoadFcn, DeleteFcn, Selected ; et, en
%   lecture seule, Type, AnnotationType, PlainText, IsImage, Handle,
%   Parent et Path.
%
%   L'objet ne fait que désigner l'annotation, qui vit dans le modèle :
%   deux objets sur la même annotation voient les mêmes réglages.
%   FIND_SYSTEM(SYSTEME,'FindAll','on','Type','annotation') rend les
%   poignées des annotations et des zones, GET_PARAM(H,'Object') l'objet.
%   DELETE(A) retire l'annotation du modèle ; VIEW(A) ne fait rien ici
%   (Simulink la fait clignoter dans l'éditeur). Une zone se pose par
%   ADD_BLOCK('built-in/Area','modele/Titre de la zone','Position',P).
%
%   Ce qui manque : les annotations faites d'une image (SETIMAGE), et la
%   mise en forme du texte riche (Interpreter 'rich') : PlainText en rend
%   le texte, sans ses balises ni sa feuille de style, un paragraphe par
%   ligne, et l'éditeur du bureau montre ce texte.
%
%   Exemple :
%      bdclose('all');
%      new_system('notes');
%      a = Simulink.Annotation('notes', 'Régulateur PI');
%      a.FontSize = 18;
%      a.BackgroundColor = 'yellow';
%      h = find_system('notes', 'FindAll', 'on', 'Type', 'annotation');
%      get_param(h, 'PlainText')                 % 'Régulateur PI'
%      get_param(h, 'FontSize')                  % 18
%      bdclose('all');
%
%   Voir aussi FIND_SYSTEM, GET_PARAM, SET_PARAM, ADD_BLOCK.
    properties (Access = private)
        Poignee = []
    end
    methods
        function obj = Annotation(varargin)
            if nargin == 0
                error('Simulink:Annotation:Arguments', ...
                      ['Simulink.Annotation(SYS,NAME) or Simulink.Annotation(PATH,NAME,VALUE,...) ' ...
                       'creates an annotation.']);
            end
            if nargin == 1 && isnumeric(varargin{1})
                % l'objet d'une annotation qui existe : GET_PARAM(H,'Object')
                h = varargin{1};
                [~, ~, genre] = matlibre_sl_nomme('systeme', h);
                if ~strcmp(genre, 'annotation')
                    error('Simulink:Commands:InvSimulinkObjectHandle', ...
                          'Handle %s is not an annotation.', num2str(h, 10));
                end
                obj.Poignee = double(h);
                return
            end
            if nargin == 2
                systeme = texte(varargin{1}, 'system');
                nom = texte(varargin{2}, 'name');
                couples = {};
            else
                if mod(nargin, 2) == 0
                    error('Simulink:Annotation:Arguments', ...
                          'Properties of a new annotation must be name-value pairs.');
                end
                chemin = texte(varargin{1}, 'path');
                barre = find(chemin == '/', 1, 'last');
                if isempty(barre)
                    error('Simulink:Annotation:Arguments', ...
                          ['The path of a new annotation is ''model/annotation'': ''%s'' ' ...
                           'names no system.'], chemin);
                end
                systeme = chemin(1:barre - 1);
                nom = chemin(barre + 1:end);
                couples = varargin(2:end);
            end
            obj.Poignee = matlibre_sl_nomme('annotation', systeme, 'note', nom, couples{:});
        end

        function delete(obj)
            matlibre_sl_nomme('retirerAnnotation', obj.Poignee);
        end

        function view(~)
            % Simulink la fait clignoter dans l'éditeur : rien à montrer ici.
        end

        function setImage(~, ~)
            error('MatLibre:Annotation:Image', ...
                  'Image annotations are not supported by MatLibre.');
        end

        function varargout = subsref(obj, s)
            switch s(1).type
                case '.'
                    nom = s(1).subs;
                    reste = s(2:end);
                    switch nom
                        case {'delete', 'view', 'setImage'}
                            % Aucune de ces méthodes n'a de sortie, et
                            % l'instruction « a.delete » en demande une ici
                            % (NARGOUT vaut 1) : ne pas la leur demander.
                            arguments = {};
                            if ~isempty(reste) && strcmp(reste(1).type, '()')
                                arguments = reste(1).subs;
                            end
                            feval(nom, obj, arguments{:});
                            varargout = {};
                            return
                        otherwise
                            v = get_param(obj.Poignee, nom);
                    end
                case '()'
                    v = builtin('subsref', obj, s(1));
                    reste = s(2:end);
                otherwise
                    error('MATLAB:cellRefFromNonCell', ...
                          'Brace indexing is not supported for variables of this type.');
            end
            if isempty(reste)
                varargout{1} = v;
            else
                [varargout{1:max(1, nargout)}] = subsref(v, reste);
            end
        end

        function obj = subsasgn(obj, s, valeur)
            if ~strcmp(s(1).type, '.') || numel(s) > 1
                error('Simulink:Annotation:Assignment', ...
                      'Set an annotation property by its name: A.FontSize = 18.');
            end
            set_param(obj.Poignee, s(1).subs, valeur);
        end

        function disp(obj)
            proprietes = [{'Text'}, matlibre_sl_annotations('proprietes'), ...
                          {'AnnotationType', 'Handle', 'Parent'}];
            fprintf('  Simulink.Annotation:\n');
            largeur = max(cellfun(@numel, proprietes)) + 4;
            for k = 1:numel(proprietes)
                v = get_param(obj.Poignee, proprietes{k});
                if isnumeric(v)
                    v = mat2str(v, 6);
                elseif ~ischar(v)
                    v = class(v);
                end
                fprintf('%*s: %s\n', largeur, proprietes{k}, v);
            end
            fprintf('\n');
        end
    end
end

function t = texte(v, quoi)
    if isstring(v) && isscalar(v)
        v = char(v);
    end
    if ~(ischar(v) && isrow(v))
        error('Simulink:Annotation:Arguments', 'The annotation %s must be text.', quoi);
    end
    t = v;
end
