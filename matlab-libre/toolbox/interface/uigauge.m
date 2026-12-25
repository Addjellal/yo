function h = uigauge(varargin)
%UIGAUGE Cadran qui montre une valeur.
%   H = UIGAUGE(PARENT) pose un cadran rond dans PARENT (une fenêtre
%   UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans parent,
%   UIGAUGE crée une fenêtre UIFIGURE.
%   H = UIGAUGE(PARENT,STYLE) en choisit le dessin : 'circular',
%   'linear', 'ninetydegree' ou 'semicircular'.
%   H = UIGAUGE(...,Nom,Valeur,...) le règle : 'Value', 'Limits' ([0 100]
%   par défaut), 'MajorTicks', 'ScaleColors' et 'ScaleColorLimits' (les
%   zones de couleur)...
%
%   L'utilisateur ne peut pas changer sa valeur.
%
%   Exemple :
%      f = uifigure;
%      j = uigauge(f, 'linear', 'Limits', [0 10], 'Value', 7);
%      j.ScaleColors = {'green', 'red'};
%      j.ScaleColorLimits = [0 6; 6 10];
%      j.Value                         % 7
%      close(f)
%
%   Voir aussi UIFIGURE, UILAMP, UISLIDER, UIGRIDLAYOUT.
    h = matlibre_uicomposant('uigauge', varargin{:});
end
