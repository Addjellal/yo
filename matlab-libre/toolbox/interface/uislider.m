function h = uislider(varargin)
%UISLIDER Curseur.
%   H = UISLIDER(PARENT) pose un curseur dans PARENT (une fenêtre
%   UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
%   UISLIDER crée une fenêtre UIFIGURE.
%   H = UISLIDER(PARENT,'range') pose un curseur à deux pouces : Value est
%   alors un vecteur de deux nombres.
%   H = UISLIDER(...,Nom,Valeur,...) le règle : 'Limits' ([0 100] par
%   défaut), 'Value', 'Orientation' ('horizontal' ou 'vertical'), 'Step'
%   (le pas), 'MajorTicks', 'MajorTickLabels', 'MinorTicks'...
%
%   Changer Limits ramène Value entre les nouvelles bornes. Une Value
%   donnée hors des bornes est refusée.
%
%   ValueChangingFcn est appelé pendant que l'utilisateur tire le
%   curseur : event.Value porte la valeur de passage, Value ne bouge pas
%   encore. ValueChangedFcn l'est quand il le lâche, avec Value et
%   PreviousValue.
%
%   Exemple :
%      f = uifigure;
%      s = uislider(f, 'Limits', [0 10], 'Value', 8);
%      s.Limits = [0 5];
%      s.Value                         % 5
%      r = uislider(f, 'range', 'Value', [20 70]);
%      r.Limits = [50 100];
%      r.Value                         % [50 70]
%      close(f)
%
%   Voir aussi UIFIGURE, UISPINNER, UIEDITFIELD, UIKNOB, UIGAUGE.
    h = matlibre_uicomposant('uislider', varargin{:});
end
