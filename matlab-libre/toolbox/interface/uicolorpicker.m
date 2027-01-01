function h = uicolorpicker(varargin)
%UICOLORPICKER Choix de couleur : un bouton, et le nuancier qu'il déplie.
%   H = UICOLORPICKER(PARENT) pose un choix de couleur dans PARENT (une
%   fenêtre UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT). Sans
%   parent, UICOLORPICKER crée une fenêtre UIFIGURE.
%   H = UICOLORPICKER(...,Nom,Valeur,...) le règle :
%      'Value'  la couleur, [1 0 0] par défaut : un triplet de 0 à 1, un nom
%               ('blue', 'b') ou un code ('#FF8800'). Elle se relit toujours
%               en triplet.
%      'Icon'   'fill', 'line' ou 'text', un fichier d'image ou un tableau de
%               pixels : il se dessine au-dessus de la couleur
%
%   L'utilisateur prend une couleur toute faite, ou en compose une dans le
%   dégradé. ValueChangedFcn est alors appelé : event.Value et
%   event.PreviousValue. Reprendre la même couleur ne l'appelle pas.
%
%   Exemple :
%      f = uifigure;
%      c = uicolorpicker(f, 'Value', 'blue', 'Icon', 'line');
%      c.Value                         % [0 0 1]
%      c.Value = '#FF8000';
%      round(255 * c.Value)            % [255 128 0]
%      close(f)
%
%   Voir aussi UIFIGURE, UIGRIDLAYOUT, UIBUTTON, FOCUS, RGB2HEX.
    h = matlibre_uicomposant('uicolorpicker', varargin{:});
end
