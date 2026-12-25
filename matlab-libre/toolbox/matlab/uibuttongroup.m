function h = uibuttongroup(varargin)
%UIBUTTONGROUP Groupe de boutons exclusifs.
%   H = UIBUTTONGROUP crée un groupe dans la figure courante.
%   H = UIBUTTONGROUP(PARENT,Nom,Valeur,...) le pose dans PARENT (une
%   figure ou un UIPANEL) et le règle.
%
%   Les boutons radio et les boutons bascule (UICONTROL de style
%   'radiobutton' ou 'togglebutton') posés dans le groupe s'excluent :
%   choisir l'un relâche les autres. Le premier posé est choisi.
%   SelectedObject rend le bouton choisi, et le choisit quand on l'écrit.
%   SelectionChangedFcn est appelé quand l'utilisateur change de bouton
%   (non quand le programme le fait), avec des données d'événement qui
%   portent OldValue et NewValue.
%
%   Units vaut 'normalized' et Position [0 0 1 1] par défaut : le groupe
%   occupe son parent. Title est le titre du cadre.
%
%   Dans une fenêtre UIFIGURE, on y pose des UIRADIOBUTTON ou des
%   UITOGGLEBUTTON, et il se mesure en pixels : [20 20 260 221] par
%   défaut. Buttons rend ses boutons.
%
%   Exemple :
%      f = figure('Visible', 'off');
%      g = uibuttongroup(f, 'Title', 'Couleur', 'Position', [0 0 0.5 1]);
%      r1 = uicontrol(g, 'Style', 'radiobutton', 'String', 'Rouge', ...
%                     'Position', [10 60 80 20]);
%      r2 = uicontrol(g, 'Style', 'radiobutton', 'String', 'Vert', ...
%                     'Position', [10 30 80 20]);
%      g.SelectedObject = r2;
%      r1.Value                        % 0
%      close(f)
%
%   Voir aussi UICONTROL, UIPANEL, UIRADIOBUTTON, UITOGGLEBUTTON.
    h = matlibre_uiconteneur('uibuttongroup', varargin{:});
end
