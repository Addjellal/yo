function h = uibutton(varargin)
%UIBUTTON Bouton à presser, ou bouton à deux états.
%   H = UIBUTTON(PARENT) pose un bouton dans PARENT : une fenêtre
%   UIFIGURE, un UIPANEL, un UITAB ou une UIGRIDLAYOUT. Sans parent,
%   UIBUTTON crée une fenêtre UIFIGURE.
%   H = UIBUTTON(PARENT,'state') pose un bouton à deux états, qui reste
%   enfoncé : Value vaut alors 1.
%   H = UIBUTTON(...,Nom,Valeur,...) le règle : 'Text', 'Icon' (un
%   fichier d'image), 'Position', 'BackgroundColor', 'FontSize',
%   'Enable', 'Tooltip'...
%
%   ButtonPushedFcn est appelé quand l'utilisateur presse le bouton. Il
%   reçoit le bouton et l'événement. Un bouton à deux états appelle
%   ValueChangedFcn, dont l'événement porte Value et PreviousValue.
%
%   Exemple :
%      f = uifigure;
%      b = uibutton(f, 'Text', 'Tracer', 'Position', [20 20 90 22]);
%      b.ButtonPushedFcn = @(source, evenement) disp(source.Text);
%      b.Text                          % 'Tracer'
%      s = uibutton(f, 'state', 'Text', 'Grille', 'Value', true);
%      s.Value                         % 1
%      close(f)
%
%   Voir aussi UIFIGURE, UIGRIDLAYOUT, UICHECKBOX, UITOGGLEBUTTON,
%   UILABEL.
    h = matlibre_uicomposant('uibutton', varargin{:});
end
