function h = findobj(varargin)
%FINDOBJ Cherche des objets graphiques par leurs propriétés.
%   H = FINDOBJ rend la racine graphique et tous ses descendants : les
%   figures (la courante en tête), puis leurs axes, courbes, contrôles,
%   panneaux, du plus récent au plus ancien.
%
%   H = FINDOBJ('Nom',VALEUR) ne garde que les objets dont la propriété
%   nommée vaut VALEUR — FINDOBJ('Type','line'), FINDOBJ('Tag','ok').
%   Un texte se compare sans égard à la casse. Une couleur se cherche sous
%   toutes ses formes : 'r', 'red', '#FF0000' et [1 0 0] trouvent la même
%   courbe.
%   H = FINDOBJ('-property','Nom') garde les objets qui ont la propriété.
%   H = FINDOBJ('-regexp','Nom',MOTIF) compare un texte à une expression
%   régulière.
%   '-not' nie le critère qui suit ; '-and' (défaut), '-or' et '-xor'
%   les relient ; une cellule groupe des critères.
%
%   H = FINDOBJ(OBJETS,...) cherche dans OBJETS et leurs descendants ;
%   FINDOBJ(OBJETS,'-depth',D,...) jusqu'à D niveaux sous eux ;
%   FINDOBJ(OBJETS,'flat',...) dans OBJETS seulement.
%
%   H = FINDOBJ(OBJETS,...), pour des objets d'une classe « handle », rend
%   dans une colonne ceux qui remplissent les critères : 'Nom',VALEUR
%   (ISEQUAL, casse comprise), '-regexp', '-function',F ou
%   '-function','Nom',F, '-class', '-isa', '-property', '-method',
%   '-event', et les mêmes opérateurs. Seuls les membres publics comptent.
%
%   Un objet dont HandleVisibility vaut 'off' n'est pas rendu, ni ses
%   descendants ; FINDALL les rend.
%
%   Exemples :
%      f = figure('Visible', 'off');
%      plot(1:10, 'r'); hold on; plot((1:10).^2, 'b'); hold off
%      numel(findobj(f, 'Type', 'line'))       % 2
%      b = uicontrol(f, 'Style', 'pushbutton', 'Tag', 'ok');
%      isequal(findobj(f, 'Tag', 'ok'), b)     % true
%      close(f)
%
%   Voir aussi FINDALL, GCA, GCF, GET, SET, ANCESTOR.
    if ~isempty(varargin) && isobject(varargin{1}) && isa(varargin{1}, 'handle') && ...
            ~any(isgraphics(varargin{1}), 'all')
        h = matlibre_filtrer_poignees(varargin{:});
    else
        h = matlibre_chercher_objets(false, varargin{:});
    end
end
