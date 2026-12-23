function h = uicheckbox(varargin)
%UICHECKBOX Case à cocher.
%   H = UICHECKBOX(PARENT) pose une case dans PARENT (une fenêtre
%   UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
%   UICHECKBOX crée une fenêtre UIFIGURE.
%   H = UICHECKBOX(...,Nom,Valeur,...) la règle : 'Text', 'Value' (1
%   quand elle est cochée), 'Enable', 'FontSize'...
%
%   ValueChangedFcn est appelé quand l'utilisateur la coche ou la
%   décoche, avec Value et PreviousValue.
%
%   Exemple :
%      f = uifigure;
%      c = uicheckbox(f, 'Text', 'Grille', 'Value', true);
%      c.Value                         % 1
%      close(f)
%
%   Voir aussi UIFIGURE, UIBUTTON, UISWITCH, UIRADIOBUTTON, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uicheckbox', varargin{:});
end
