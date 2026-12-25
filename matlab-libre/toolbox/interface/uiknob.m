function h = uiknob(varargin)
%UIKNOB Bouton rotatif.
%   H = UIKNOB(PARENT) pose un bouton rotatif gradué dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UIKNOB crée une fenêtre UIFIGURE.
%   H = UIKNOB(PARENT,STYLE) en choisit la sorte : 'continuous' (par
%   défaut), ou 'discrete' pour un bouton à positions.
%   H = UIKNOB(...,Nom,Valeur,...) le règle :
%      gradué        'Value', 'Limits' ([0 100] par défaut), 'MajorTicks',
%                    'MajorTickLabels', 'MinorTicks'...
%      à positions   'Items' ({'Off','Low','Medium','High'} par défaut, deux
%                    au moins), 'ItemsData', 'Value', 'ValueIndex'
%
%   ValueChangedFcn est appelé quand l'utilisateur lâche le bouton, avec
%   Value et PreviousValue. ValueChangingFcn, du seul bouton gradué, l'est
%   pendant qu'il le tourne : event.Value porte la valeur de passage.
%
%   Exemple :
%      f = uifigure;
%      b = uiknob(f, 'Limits', [-10 10], 'Value', 5);
%      p = uiknob(f, 'discrete', 'Items', {'Froid', 'Tiède', 'Chaud'}, ...
%                 'ItemsData', [32 80 212]);
%      p.Value                         % 32
%      close(f)
%
%   Voir aussi UIFIGURE, UISLIDER, UISWITCH, UIGAUGE, UISPINNER.
    h = matlibre_uicomposant('uiknob', varargin{:});
end
