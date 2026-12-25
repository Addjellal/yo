classdef Style
%STYLE Style d'une partie d'un tableau, d'un arbre ou d'une liste.
%   S = matlab.ui.style.Style, ou UISTYLE, crée un style vide ; ses
%   propriétés se règlent ensuite. ADDSTYLE le pose sur un composant. Une
%   propriété vide laisse l'aspect du composant.
%
%   BackgroundColor, FontColor - une couleur : [r v b], '#RRGGBB' ou un nom
%   FontName                   - une police
%   FontWeight                 - 'normal' ou 'bold'
%   FontAngle                  - 'normal' ou 'italic'
%   HorizontalAlignment        - 'left', 'right' ou 'center' (un tableau)
%   HorizontalClipping         - 'left' ou 'right' : où couper un texte long
%   Interpreter                - 'none', 'tex', 'latex' ou 'html'
%   Icon                       - 'question', 'info', 'success', 'warning',
%                                'error', 'none', un fichier ou une image
%   IconAlignment              - 'left', 'right', 'center', 'leftmargin' ou
%                                'rightmargin' (un tableau)
%
%   Exemple :
%      s = matlab.ui.style.Style;
%      s.BackgroundColor = 'red';
%      s.BackgroundColor               % [1 0 0]
%
%   Voir aussi UISTYLE, ADDSTYLE, REMOVESTYLE.
    properties
        BackgroundColor = []
        FontColor = []
        FontName = ''
        FontWeight = ''
        FontAngle = ''
        HorizontalAlignment = ''
        HorizontalClipping = ''
        Interpreter = ''
        Icon = ''
        IconAlignment = ''
    end
    methods
        function s = set.BackgroundColor(s, v)
            s.BackgroundColor = matlab.ui.style.Style.couleur('BackgroundColor', v);
        end
        function s = set.FontColor(s, v)
            s.FontColor = matlab.ui.style.Style.couleur('FontColor', v);
        end
        function s = set.FontName(s, v)
            s.FontName = matlab.ui.style.Style.texte('FontName', v);
        end
        function s = set.FontWeight(s, v)
            s.FontWeight = matlab.ui.style.Style.mot('FontWeight', v, {'normal', 'bold'});
        end
        function s = set.FontAngle(s, v)
            s.FontAngle = matlab.ui.style.Style.mot('FontAngle', v, {'normal', 'italic'});
        end
        function s = set.HorizontalAlignment(s, v)
            s.HorizontalAlignment = matlab.ui.style.Style.mot('HorizontalAlignment', v, ...
                {'left', 'right', 'center'});
        end
        function s = set.HorizontalClipping(s, v)
            s.HorizontalClipping = matlab.ui.style.Style.mot('HorizontalClipping', v, ...
                {'left', 'right'});
        end
        function s = set.Interpreter(s, v)
            s.Interpreter = matlab.ui.style.Style.mot('Interpreter', v, ...
                {'none', 'tex', 'latex', 'html'});
        end
        function s = set.Icon(s, v)
            if ~(isnumeric(v) || islogical(v))
                v = matlab.ui.style.Style.texte('Icon', v);
            elseif isempty(v)
                v = '';
            elseif ~(ndims(v) == 2 || (ndims(v) == 3 && size(v, 3) == 3))
                error('MatLibre:style:Icon', ['''Icon'' must be a predefined icon, an image ' ...
                      'file name, or an m-by-n or m-by-n-by-3 image array.']);
            end
            s.Icon = v;
        end
        function s = set.IconAlignment(s, v)
            s.IconAlignment = matlab.ui.style.Style.mot('IconAlignment', v, ...
                {'left', 'right', 'center', 'leftmargin', 'rightmargin'});
        end
    end
    methods (Static, Hidden)
        function v = texte(nom, v)
            if isstring(v) && isscalar(v)
                v = char(v);
            end
            if isempty(v)
                v = '';
            elseif ~(ischar(v) && isrow(v))
                error('MatLibre:style:Text', ...
                      '''%s'' must be a character vector or a string scalar.', nom);
            end
        end
        function v = mot(nom, v, permis)
            v = lower(matlab.ui.style.Style.texte(nom, v));
            if ~isempty(v) && ~any(strcmp(v, permis))
                error('MatLibre:style:Value', '''%s'' must be one of these values: ''%s''.', ...
                      nom, strjoin(permis, ''', '''));
            end
        end
        function v = couleur(nom, v)
            if isempty(v)
                v = [];
            else
                v = matlibre_couleur(v, nom);
            end
        end
    end
end
