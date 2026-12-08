function h = uicontrol(varargin)
%UICONTROL Commande d'interface dans une figure.
%   H = UICONTROL crée un bouton poussoir dans la figure courante (une
%   figure est créée s'il n'y en a pas) et rend son objet UIControl.
%   H = UICONTROL(Nom,Valeur,...) le règle par couples nom-valeur.
%   H = UICONTROL(PARENT,...) le pose dans PARENT : une figure, un
%   UIPANEL ou un UIBUTTONGROUP.
%   UICONTROL(H) donne le regard à un contrôle existant.
%
%   Style : 'pushbutton' (défaut), 'togglebutton', 'radiobutton',
%   'checkbox', 'edit', 'text', 'slider', 'listbox', 'popupmenu',
%   'frame'.
%
%   Propriétés principales : String, Value, Min, Max, Position
%   ([gauche bas largeur hauteur], défaut [20 20 60 20]), Units
%   ('pixels' par défaut, 'normalized', 'points', 'inches',
%   'centimeters', 'characters'), Callback, Enable ('on', 'off',
%   'inactive'), Visible, Tag, UserData, BackgroundColor,
%   ForegroundColor, FontSize, FontWeight, HorizontalAlignment, Tooltip,
%   SliderStep. Elles se lisent et s'écrivent par GET, SET ou la
%   notation pointée (h.Value = 3).
%
%   Callback est une poignée de fonction, appelée avec la source et les
%   données de l'événement (f(src,evt)) ; une cellule {@f,a,b}, appelée
%   f(src,evt,a,b) ; ou un texte, évalué dans l'espace de travail de base.
%   Dans un rappel, GCBO rend le contrôle et GCBF sa figure.
%
%   Dans le bureau, le contrôle est un vrai widget de la fenêtre de
%   figure, et ses rappels s'exécutent quand on clique. Dans la console
%   seule, il existe et se règle par programme, sans fenêtre.
%
%   Exemples :
%      f = figure('Visible', 'off');
%      b = uicontrol(f, 'Style', 'pushbutton', 'String', 'Calculer', ...
%                    'Position', [20 20 100 30]);
%      b.String                        % 'Calculer'
%      s = uicontrol(f, 'Style', 'slider', 'Min', 0, 'Max', 10, 'Value', 3);
%      get(s, 'Value')                 % 3
%      close(f)
%
%   Voir aussi UIPANEL, UIBUTTONGROUP, GCBO, GCBF, GUIDATA, UIWAIT, FINDOBJ.
    h = matlibre_uicontrol(varargin{:});
end
