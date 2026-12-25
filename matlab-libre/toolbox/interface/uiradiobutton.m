function h = uiradiobutton(varargin)
%UIRADIOBUTTON Bouton radio d'un groupe.
%   H = UIRADIOBUTTON(GROUPE) pose un bouton radio dans GROUPE, un UIBUTTONGROUP
%   d'une fenêtre UIFIGURE. Un seul bouton du groupe est choisi ; le
%   premier posé l'est d'abord.
%   H = UIRADIOBUTTON(...,Nom,Valeur,...) le règle : 'Text', 'Value',
%   'Position'...
%
%   Mettre Value à 1 choisit le bouton et relâche les autres. C'est le
%   groupe qui répond quand l'utilisateur change de bouton, par son
%   SelectionChangedFcn.
%
%   Dans une figure ordinaire, employer UICONTROL.
%
%   Exemple :
%      f = uifigure;
%      g = uibuttongroup(f, 'Position', [20 20 150 90]);
%      a = uiradiobutton(g, 'Text', 'Rouge', 'Position', [10 50 100 22]);
%      b = uiradiobutton(g, 'Text', 'Vert', 'Position', [10 20 100 22]);
%      b.Value = 1;
%      a.Value                         % 0
%      g.SelectedObject.Text           % 'Vert'
%      close(f)
%
%   Voir aussi UIBUTTONGROUP, UITOGGLEBUTTON, UICHECKBOX, UIFIGURE,
%   UICONTROL.
    h = matlibre_uicomposant('uiradiobutton', varargin{:});
end
