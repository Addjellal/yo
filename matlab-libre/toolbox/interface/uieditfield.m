function h = uieditfield(varargin)
%UIEDITFIELD Champ où taper un texte ou un nombre.
%   H = UIEDITFIELD(PARENT) pose un champ de texte dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UIEDITFIELD crée une fenêtre UIFIGURE.
%   H = UIEDITFIELD(PARENT,'numeric') pose un champ de nombre.
%   H = UIEDITFIELD(...,Nom,Valeur,...) le règle : 'Value', 'Editable',
%   'Placeholder', 'HorizontalAlignment'...
%
%   Un champ de texte a CharacterLimits, les longueurs permises. Un champ
%   de nombre a Limits, les valeurs permises ; ValueDisplayFormat, le
%   format d'affichage ('%11.4g' par défaut) ; RoundFractionalValues, qui
%   arrondit à l'entier ; AllowEmpty, qui permet Value = []. Un nombre
%   refusé (hors de Limits, ou qui n'en est pas un) laisse la valeur
%   d'avant.
%
%   ValueChangedFcn est appelé quand l'utilisateur valide une valeur
%   neuve, avec Value et PreviousValue ; ValueChangingFcn, pour un champ
%   de texte, à chaque frappe.
%
%   Exemple :
%      f = uifigure;
%      n = uieditfield(f, 'numeric', 'Limits', [0 10], 'Value', 1.5);
%      n.Value                         % 1.5
%      n.Limits = [2 10];
%      n.Value                         % 2
%      e = uieditfield(f, 'Value', 'Marie', 'Position', [20 60 120 22]);
%      e.Value                         % 'Marie'
%      close(f)
%
%   Voir aussi UIFIGURE, UITEXTAREA, UISPINNER, UILABEL, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uieditfield', varargin{:});
end
