function h = uilistbox(varargin)
%UILISTBOX Zone de liste.
%   H = UILISTBOX(PARENT) pose une liste dans PARENT (une fenêtre
%   UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
%   UILISTBOX crée une fenêtre UIFIGURE.
%   H = UILISTBOX(...,Nom,Valeur,...) la règle : 'Items' (les textes),
%   'Value' (celui qui est choisi, le premier par défaut)...
%
%   Avec Multiselect à 'on', on peut en choisir plusieurs : Value est une
%   cellule. Value = {} n'en choisit aucun. ItemsData associe une donnée à
%   chaque texte : Value est alors faite de ces données. ValueIndex est le
%   rang des éléments choisis.
%
%   ValueChangedFcn est appelé quand l'utilisateur change son choix, avec
%   Value, PreviousValue, ValueIndex et PreviousValueIndex.
%
%   Exemple :
%      f = uifigure;
%      l = uilistbox(f, 'Items', {'Pomme', 'Poire', 'Prune'}, ...
%                    'Multiselect', 'on', 'Value', {'Pomme', 'Prune'});
%      l.ValueIndex                    % [1 3]
%      close(f)
%
%   Voir aussi UIFIGURE, UIDROPDOWN, UITABLE, ADDSTYLE, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uilistbox', varargin{:});
end
