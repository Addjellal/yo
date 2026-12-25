function h = uitoolbar(varargin)
%UITOOLBAR Barre d'outils en haut d'une figure.
%   H = UITOOLBAR(F) ajoute une barre d'outils à la figure F, ordinaire
%   (FIGURE) ou d'application (UIFIGURE), sous celles qu'elle a déjà. Sans F,
%   la barre va dans la figure courante.
%   H = UITOOLBAR(...,Nom,Valeur,...) la règle : 'BackgroundColor',
%   'Visible', 'ContextMenu'...
%
%   UIPUSHTOOL et UITOGGLETOOL y posent des outils, de gauche à droite.
%   H.Children les rend du plus à droite au plus à gauche ; y ranger les
%   mêmes dans un autre ordre les déplace.
%
%   Exemple :
%      f = uifigure;
%      h = uitoolbar(f);
%      a = uipushtool(h, 'Tooltip', 'Ouvrir');
%      b = uitoggletool(h, 'Tooltip', 'Grille');
%      h.Children = flipud(h.Children);   % b passe à gauche de a
%      close(f)
%
%   Voir aussi UIPUSHTOOL, UITOGGLETOOL, UIMENU, UIFIGURE, FIGURE.
    h = matlibre_uicomposant('uitoolbar', varargin{:});
end
