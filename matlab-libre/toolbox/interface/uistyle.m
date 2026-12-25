function s = uistyle(varargin)
%UISTYLE Style pour une partie d'un tableau, d'un arbre ou d'une liste.
%   S = UISTYLE crée un style vide.
%   S = UISTYLE(Nom,Valeur,...) règle ses propriétés : 'BackgroundColor',
%   'FontColor', 'FontName', 'FontWeight' ('bold'), 'FontAngle' ('italic'),
%   'HorizontalAlignment', 'HorizontalClipping', 'Interpreter' ('tex',
%   'latex', 'html'), 'Icon' et 'IconAlignment'. ADDSTYLE pose ensuite S sur
%   un UITABLE, un UITREE, un UILISTBOX ou un UIDROPDOWN.
%
%   Un style posé passe devant les couleurs et la police du composant.
%
%   Exemple :
%      f = uifigure;
%      t = uitable(f, 'Data', magic(4));
%      s = uistyle('BackgroundColor', 'yellow', 'FontWeight', 'bold');
%      addStyle(t, s, 'column', 2)
%      close(f)
%
%   Voir aussi ADDSTYLE, REMOVESTYLE, UITABLE, UITREE, UILISTBOX.
    s = matlab.ui.style.Style;
    if mod(nargin, 2) ~= 0
        error('MatLibre:style:Pairs', 'The name-value arguments of uistyle must come in pairs.');
    end
    noms = properties(s);
    for k = 1:2:nargin
        nom = varargin{k};
        if ~(ischar(nom) || (isstring(nom) && isscalar(nom)))
            error('MatLibre:style:Pairs', 'Property names must be text.');
        end
        rang = find(strcmpi(char(nom), noms), 1);
        if isempty(rang)
            error('MatLibre:style:Name', '''%s'' is not a property of a Style object.', ...
                  char(nom));
        end
        s.(noms{rang}) = varargin{k + 1};
    end
end
