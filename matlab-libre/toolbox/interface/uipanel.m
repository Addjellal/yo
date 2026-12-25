function h = uipanel(varargin)
%UIPANEL Panneau qui groupe des composants.
%   H = UIPANEL crée un panneau dans la figure courante.
%   H = UIPANEL(PARENT,'Title',TITRE,'Position',P,...) le pose dans
%   PARENT (une figure, un autre panneau, un UIBUTTONGROUP...) et le
%   règle. Dans une figure, Units vaut 'normalized' et Position
%   [0 0 1 1] par défaut : le panneau occupe son parent. Les UICONTROL
%   et les axes posés dedans (AXES(P), SUBPLOT(...,'Parent',P)) se
%   placent par rapport à lui ; le cacher les cache, le supprimer les
%   supprime.
%
%   Dans une fenêtre UIFIGURE, il se mesure en pixels : Position vaut
%   [20 20 260 221] par défaut. On peut y poser une UIGRIDLAYOUT.
%
%   Exemples :
%      f = figure('Visible', 'off');
%      p = uipanel(f, 'Title', 'Options', 'Position', [0.05 0.05 0.5 0.9]);
%      c = uicontrol(p, 'Style', 'checkbox', 'String', 'Journaliser');
%      isequal(c.Parent, p)            % true
%      a = axes(p, 'Position', [0.2 0.3 0.7 0.6]);
%      plot(a, 1:5);
%      numel(p.Children)               % 2
%      close(f)
%
%      f = uifigure;
%      p = uipanel(f, 'Title', 'Options', 'Position', [20 20 200 150]);
%      uicheckbox(p, 'Text', 'Journaliser');
%      numel(p.Children)               % 1
%      close(f)
%
%   Voir aussi UICONTROL, UIBUTTONGROUP, UIFIGURE, UITABLE, UIAXES, AXES.
    h = matlibre_uiconteneur('uipanel', varargin{:});
end
