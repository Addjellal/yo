function h = uiswitch(varargin)
%UISWITCH Interrupteur à deux positions.
%   H = UISWITCH(PARENT) pose un interrupteur à glissière dans PARENT
%   (une fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT).
%   Sans parent, UISWITCH crée une fenêtre UIFIGURE.
%   H = UISWITCH(PARENT,STYLE) en choisit le dessin : 'slider', 'rocker'
%   ou 'toggle'.
%   H = UISWITCH(...,Nom,Valeur,...) le règle : 'Items' (les deux
%   textes, {'Off','On'} par défaut), 'Value', 'ItemsData',
%   'Orientation'...
%
%   ValueChangedFcn est appelé quand l'utilisateur le bascule, avec Value
%   et PreviousValue.
%
%   Exemple :
%      f = uifigure;
%      s = uiswitch(f, 'Items', {'Arrêt', 'Marche'});
%      s.Value                         % 'Arrêt'
%      s.Value = 'Marche';
%      s.ValueIndex                    % 2
%      close(f)
%
%   Voir aussi UIFIGURE, UICHECKBOX, UIBUTTON, UILAMP, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uiswitch', varargin{:});
end
