function h = uitextarea(varargin)
%UITEXTAREA Zone de texte à plusieurs lignes.
%   H = UITEXTAREA(PARENT) pose une zone de texte dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UITEXTAREA crée une fenêtre UIFIGURE.
%   H = UITEXTAREA(...,Nom,Valeur,...) la règle : 'Value', 'Editable',
%   'WordWrap' ('on' par défaut), 'Placeholder',
%   'HorizontalAlignment'...
%
%   Value est une cellule en colonne, une ligne par case.
%
%   ValueChangedFcn est appelé quand l'utilisateur quitte la zone après
%   l'avoir changée ; ValueChangingFcn, à chaque frappe.
%
%   Exemple :
%      f = uifigure;
%      t = uitextarea(f, 'Value', {'Premier essai'; 'Second essai'});
%      numel(t.Value)                  % 2
%      close(f)
%
%   Voir aussi UIFIGURE, UIEDITFIELD, UILABEL, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uitextarea', varargin{:});
end
