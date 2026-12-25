function h = uidropdown(varargin)
%UIDROPDOWN Liste déroulante.
%   H = UIDROPDOWN(PARENT) pose une liste déroulante dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UIDROPDOWN crée une fenêtre UIFIGURE.
%   H = UIDROPDOWN(...,Nom,Valeur,...) la règle : 'Items' (les textes),
%   'Value' (celui qui est choisi, le premier par défaut), 'Editable',
%   'Placeholder'...
%
%   ItemsData associe une donnée à chaque texte : Value est alors cette
%   donnée. ValueIndex est le rang de l'élément choisi. Une liste
%   Editable accepte un texte qui n'est pas dans Items ; ValueIndex vaut
%   alors [].
%
%   ValueChangedFcn est appelé quand l'utilisateur choisit un autre
%   élément. L'événement porte Value, PreviousValue, ValueIndex,
%   PreviousValueIndex et Edited.
%
%   Exemple :
%      f = uifigure;
%      d = uidropdown(f, 'Items', {'Rouge', 'Vert', 'Bleu'}, 'Value', 'Vert');
%      d.ValueIndex                    % 2
%      d.ItemsData = [10 20 30];
%      d.Value                         % 20
%      close(f)
%
%   Voir aussi UIFIGURE, UILISTBOX, UISWITCH, UIEDITFIELD, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uidropdown', varargin{:});
end
