function h = uispinner(varargin)
%UISPINNER Champ de nombre à deux flèches.
%   H = UISPINNER(PARENT) pose un champ de nombre et ses flèches dans
%   PARENT (une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une
%   UIGRIDLAYOUT). Sans parent, UISPINNER crée une fenêtre UIFIGURE.
%   H = UISPINNER(...,Nom,Valeur,...) le règle : 'Value', 'Limits',
%   'Step' (ce qu'ajoute une flèche, 1 par défaut),
%   'RoundFractionalValues', 'ValueDisplayFormat', 'Editable'...
%
%   ValueChangedFcn est appelé quand l'utilisateur donne une valeur
%   neuve, avec Value et PreviousValue ; ValueChangingFcn, pendant qu'il
%   presse une flèche.
%
%   Exemple :
%      f = uifigure;
%      s = uispinner(f, 'Limits', [0 10], 'Step', 0.5, 'Value', 2.5);
%      s.Value                         % 2.5
%      close(f)
%
%   Voir aussi UIFIGURE, UIEDITFIELD, UISLIDER, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uispinner', varargin{:});
end
